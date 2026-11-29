// MapAudit.cpp - see MapAudit.h for an overview.

#include "openhogs/mapaudit/MapAudit.h"

#include "openhogs/core/PathUtils.h"
#include "openhogs/formats/MapObjects.h"
#include "openhogs/formats/MapTerrain.h"
#include "openhogs/game/TerrainHeightField.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>

namespace openhogs::mapaudit {

namespace {

// How far a bottom may be from another object's top and still rest on it.
constexpr float kRestingGap = 64.0f;
// Two boxes this close on the ground count as touching (joined parts).
constexpr float kTouchDistance = 32.0f;
// A triangle smaller than this (in model units squared) has no surface.
constexpr float kDegenerateArea = 1e-3f;
// Texture coordinates may stray this far outside 0..1 (rounding).
constexpr float kTextureSlack = 0.01f;

struct WorldBox {
    glm::vec3 min{std::numeric_limits<float>::max()};
    glm::vec3 max{std::numeric_limits<float>::lowest()};
    std::size_t object = 0;
    bool containsXZ(float x, float z) const { return x >= min.x && x <= max.x && z >= min.z && z <= max.z; }
};

WorldBox worldBox(const scene::Mesh& mesh, const glm::mat4& transform, std::size_t object) {
    WorldBox box;
    box.object = object;
    for (const auto& part : mesh) {
        for (const auto& vertex : part.vertices) {
            const glm::vec3 p = glm::vec3(transform * glm::vec4(vertex.position, 1.0f));
            box.min = glm::min(box.min, p);
            box.max = glm::max(box.max, p);
        }
    }
    return box;
}

ModelFinding checkModel(const std::string& name, const scene::Mesh& mesh) {
    ModelFinding finding;
    finding.model = name;
    for (const auto& part : mesh) {
        for (std::size_t i = 0; i + 2 < part.vertices.size(); i += 3) {
            const glm::vec3 a = part.vertices[i].position;
            const glm::vec3 b = part.vertices[i + 1].position;
            const glm::vec3 c = part.vertices[i + 2].position;
            if (glm::length(glm::cross(b - a, c - a)) / 2.0f < kDegenerateArea) ++finding.degenerateTriangles;
        }
        for (const auto& vertex : part.vertices) {
            const glm::vec2 uv = vertex.uv;
            if (uv.x < -kTextureSlack || uv.y < -kTextureSlack || uv.x > 1.0f + kTextureSlack ||
                uv.y > 1.0f + kTextureSlack) {
                ++finding.texturesOutside;
            }
        }
    }
    return finding;
}

bool endsWith(std::string_view text, std::string_view end) {
    return text.size() >= end.size() && text.substr(text.size() - end.size()) == end;
}

ObjectFinding findingFor(const formats::MapObject& object, std::size_t index, float amount = 0.0f) {
    return {index, core::toUpper(object.modelName), glm::vec3(object.x, object.y, object.z), amount};
}

std::string formatPoint(const glm::vec3& p) {
    std::ostringstream out;
    out << static_cast<int>(std::lround(p.x)) << ", " << static_cast<int>(std::lround(p.y)) << ", "
        << static_cast<int>(std::lround(p.z));
    return out.str();
}

void listFindings(std::ostringstream& out, const std::string& title, const std::string& explanation,
                  const std::vector<ObjectFinding>& findings, bool withAmount) {
    out << "## " << title << " (" << findings.size() << ")\n\n";
    if (findings.empty()) {
        out << "None.\n\n";
        return;
    }
    out << explanation << "\n\n| Object | Model | Position |" << (withAmount ? " Gap |" : "") << "\n|---|---|---|"
        << (withAmount ? "---|" : "") << "\n";
    for (const auto& finding : findings) {
        out << "| " << finding.object << " | " << finding.model << " | " << formatPoint(finding.position) << " |";
        if (withAmount) out << " " << static_cast<int>(std::lround(finding.amount)) << " |";
        out << "\n";
    }
    out << "\n";
}

} // namespace

std::size_t MapAudit::problemCount() const {
    std::size_t count = 0;
    for (const auto& [name, number] : missingModels) count += static_cast<std::size_t>(number);
    count += warnings.size() + floating.size() + sunk.size() + outside.size();
    for (const auto& model : models) {
        if (model.degenerateTriangles > 0 || model.texturesOutside > 0) ++count;
    }
    count += static_cast<std::size_t>(badTextureTiles);
    return count;
}

MapAudit auditScene(const scene::MapScene& scene, const std::vector<formats::MapObject>& objects,
                    const formats::MapTerrain& terrain) {
    MapAudit audit;
    audit.map = scene.name;
    audit.objects = objects.size();
    audit.drawnObjects = scene.objects.size();
    audit.warnings = scene.warnings;

    // --- Terrain ---
    audit.lowest = std::numeric_limits<float>::max();
    audit.highest = std::numeric_limits<float>::lowest();
    for (const auto& block : terrain.blocks) {
        for (const auto height : block.heights) {
            audit.lowest = std::min(audit.lowest, static_cast<float>(height));
            audit.highest = std::max(audit.highest, static_cast<float>(height));
        }
        for (const auto& tile : block.tiles) {
            ++audit.orientations[tile.orientation & 7];
            if (tile.isWall) ++audit.wallTiles;
            if (!scene.terrainTextures.empty() && tile.textureIndex >= scene.terrainTextures.size()) {
                ++audit.badTextureTiles;
            }
            if (tile.textureIndex < scene.terrainWater.size() &&
                scene.terrainWater[tile.textureIndex] == scene::TextureWater::Open) {
                ++audit.openWaterTiles;
            }
        }
    }
    for (const auto kind : scene.terrainWater) {
        if (kind == scene::TextureWater::Shore) ++audit.shoreTextures;
        if (kind == scene::TextureWater::Open) ++audit.openWaterTextures;
    }
    if (terrain.blocks.empty()) audit.lowest = audit.highest = 0.0f;

    // --- Objects without a model, tilted, outside ---
    const std::optional<game::TerrainHeightField> ground =
        terrain.blocks.empty() ? std::nullopt : std::optional<game::TerrainHeightField>(terrain);
    std::vector<bool> drawn(objects.size(), false);
    for (const auto& instance : scene.objects) {
        if (instance.object < drawn.size()) drawn[instance.object] = true;
    }
    for (std::size_t i = 0; i < objects.size(); ++i) {
        const auto& object = objects[i];
        const std::string name = core::toUpper(object.modelName);
        if (!drawn[i]) {
            ++(endsWith(name, "_ME") ? audit.hogStarts : audit.missingModels)[name];
        }
        if (object.angleX != 0 || object.angleZ != 0) audit.tilted.push_back(findingFor(object, i));
        if (ground && !ground->contains(object.x, object.z)) audit.outside.push_back(findingFor(object, i));
    }

    // --- Floating and sunk: each drawn object's box against the ground ---
    std::vector<WorldBox> boxes;
    for (const auto& instance : scene.objects) {
        const auto mesh = scene.models.find(instance.modelName);
        if (mesh == scene.models.end()) continue;
        boxes.push_back(worldBox(mesh->second, instance.transform, instance.object));
    }
    // An object is held up when it stands on the ground, or touches an
    // object that is held up at a height it could hang from (a crate on a
    // roof, a bridge's middle joined to the parts on the banks, a
    // windmill's sails, a chimney). Floating are the objects nothing
    // holds up; the search spreads from the ground until nothing changes.
    std::vector<float> gaps(boxes.size(), 0.0f);
    std::vector<bool> held(boxes.size(), false);
    std::vector<bool> checked(boxes.size(), false);
    for (std::size_t i = 0; i < boxes.size(); ++i) {
        const auto& box = boxes[i];
        if (!ground || box.object >= objects.size()) continue;
        const float x = (box.min.x + box.max.x) / 2.0f;
        const float z = (box.min.z + box.max.z) / 2.0f;
        if (!ground->contains(x, z)) continue;  // already listed as outside
        checked[i] = true;
        const float floor = ground->heightAt(x, z);
        const float height = box.max.y - box.min.y;
        gaps[i] = box.min.y - floor;
        held[i] = gaps[i] <= kFloatingGap;
        if (box.max.y < floor || floor - box.min.y > height / 2.0f + kFloatingGap / 2.0f) {
            audit.sunk.push_back(findingFor(objects[box.object], box.object, floor - box.min.y));
        }
    }
    const auto touches = [](const WorldBox& a, const WorldBox& b) {
        return a.min.x <= b.max.x + kTouchDistance && b.min.x <= a.max.x + kTouchDistance &&
               a.min.z <= b.max.z + kTouchDistance && b.min.z <= a.max.z + kTouchDistance;
    };
    for (bool changed = true; changed;) {
        changed = false;
        for (std::size_t i = 0; i < boxes.size(); ++i) {
            if (!checked[i] || held[i]) continue;
            for (std::size_t j = 0; j < boxes.size() && !held[i]; ++j) {
                if (j == i || !held[j] || !touches(boxes[i], boxes[j])) continue;
                const bool hangs = boxes[i].min.y >= boxes[j].min.y - kRestingGap &&
                                   boxes[i].min.y <= boxes[j].max.y + kRestingGap;
                if (hangs) held[i] = changed = true;
            }
        }
    }
    for (std::size_t i = 0; i < boxes.size(); ++i) {
        if (checked[i] && !held[i]) {
            audit.floating.push_back(findingFor(objects[boxes[i].object], boxes[i].object, gaps[i]));
        }
    }

    // --- Models ---
    for (const auto& [name, mesh] : scene.models) {
        const auto finding = checkModel(name, mesh);
        if (finding.degenerateTriangles > 0 || finding.texturesOutside > 0) audit.models.push_back(finding);
    }
    return audit;
}

MapAudit auditMap(const core::VirtualFileSystem& vfs, std::string_view map) {
    const std::string base = "maps/" + core::toLower(map);
    const auto scene = scene::loadMapScene(vfs, map);
    const auto terrain = formats::MapTerrain::parse(vfs.readFile(base + ".pmg"));
    std::vector<formats::MapObject> objects;
    if (vfs.exists(base + ".pog")) objects = formats::parseMapObjects(vfs.readFile(base + ".pog"));
    return auditScene(scene, objects, terrain);
}

std::string formatAudit(const MapAudit& audit) {
    std::ostringstream out;
    out << "# Map audit: " << audit.map << "\n\n";
    out << audit.objects << " objects, " << audit.drawnObjects << " drawn with a model; " << audit.problemCount()
        << " problems.\n\n";

    out << "## Objects without a model\n\n";
    if (audit.missingModels.empty()) out << "None";
    for (const auto& [name, count] : audit.missingModels) out << name << " x" << count << "  ";
    out << "\n\nHog starts (not drawn, as they should be): ";
    for (const auto& [name, count] : audit.hogStarts) out << name << " x" << count << "  ";
    out << "\n\n";

    out << "## Loading warnings (" << audit.warnings.size() << ")\n\n";
    for (const auto& warning : audit.warnings) out << "- " << warning << "\n";
    out << "\n";

    listFindings(out, "Floating objects",
                 "The bottom of the object's model is more than 64 units above the ground under its middle, "
                 "and it does not rest on another object.",
                 audit.floating, true);
    listFindings(out, "Sunk objects",
                 "The model is under the ground, or more than half of it is: the gap is how far its bottom is "
                 "below the ground.",
                 audit.sunk, true);
    listFindings(out, "Objects outside the map", "Their position is past the terrain's edge.", audit.outside, false);
    listFindings(out, "Tilted objects", "They turn on X or Z as well as Y (rare: check that they look right).",
                 audit.tilted, false);

    out << "## Models (" << audit.models.size() << " with problems)\n\n";
    if (audit.models.empty()) out << "None.\n";
    for (const auto& model : audit.models) {
        out << "- " << model.model << ": " << model.degenerateTriangles << " degenerate triangles, "
            << model.texturesOutside << " texture corners outside the texture\n";
    }
    out << "\n## Terrain\n\n";
    out << "Heights " << static_cast<int>(audit.lowest) << " to " << static_cast<int>(audit.highest) << ". "
        << audit.wallTiles << " wall tiles, " << audit.badTextureTiles << " tiles with a texture past the end of "
        << "the .PTG. Water: " << audit.shoreTextures << " shore textures, " << audit.openWaterTextures
        << " open-water textures on " << audit.openWaterTiles << " tiles.\n\n";
    out << "Tiles per orientation (0 plain, 1 flip, 2 rot90, 3 flip+rot90, 4 rot180, 5 flip+rot180, 6 rot270, "
           "7 flip+rot270):";
    for (std::size_t i = 0; i < audit.orientations.size(); ++i) out << " " << i << ": " << audit.orientations[i];
    out << "\n";
    return out.str();
}

std::string formatSummary(const std::vector<MapAudit>& audits) {
    std::ostringstream out;
    out << "# Map audit: summary\n\n";
    out << "| Map | Objects | Problems | Missing models | Floating | Sunk | Outside | Tilted | Models | Water tiles |\n";
    out << "|---|---|---|---|---|---|---|---|---|---|\n";
    for (const auto& audit : audits) {
        int missing = 0;
        for (const auto& [name, count] : audit.missingModels) missing += count;
        out << "| " << audit.map << " | " << audit.objects << " | " << audit.problemCount() << " | " << missing << " | "
            << audit.floating.size() << " | " << audit.sunk.size() << " | " << audit.outside.size() << " | "
            << audit.tilted.size() << " | " << audit.models.size() << " | " << audit.openWaterTiles << " |\n";
    }
    return out.str();
}

} // namespace openhogs::mapaudit
