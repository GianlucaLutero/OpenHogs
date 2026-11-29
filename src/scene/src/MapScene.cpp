// MapScene.cpp - see MapScene.h for an overview.

#include "openhogs/scene/MapScene.h"

#include "openhogs/core/BinaryReader.h"  // FormatError
#include "openhogs/core/PathUtils.h"
#include "openhogs/formats/MapTerrain.h"
#include "openhogs/formats/Model.h"
#include "openhogs/formats/PackageArchive.h"
#include "openhogs/formats/TextureTable.h"
#include "openhogs/scene/ModelMesh.h"
#include "openhogs/scene/TerrainMesh.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <exception>
#include <limits>
#include <optional>
#include <set>

namespace openhogs::scene {

namespace {

// Shown instead of a texture that cannot be decoded: a single magenta
// pixel, the usual "missing texture" colour, easy to spot on screen.
// The models of the crates objectives drop; every map's archive has them.
constexpr const char* kRewardCrateModels[] = {"CRATE1", "CRATE2", "PROPOINT"};
// Left by a hog that blows up, opened over falling crates, and the
// airstrike's airship (every map's archive has AIRSHIP1).
constexpr const char* kEffectModels[] = {"BOOTS", "WE_CHUT2", "AIRSHIP1"};

formats::RgbaImage makeMissingTexture() {
    return {1, 1, {255, 0, 255, 255}};
}

std::string toUpper(std::string_view text) {
    std::string result(text);
    for (char& c : result) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    }
    return result;
}

float angleToRadians(std::int16_t angle) {
    return static_cast<float>(angle) * glm::two_pi<float>() / formats::kAngleUnitsPerTurn;
}

formats::RgbaImage decodeOrPlaceholder(std::span<const std::byte> tim, const std::string& what,
                                       std::vector<std::string>& warnings,
                                       const formats::PaletteFilter& filter = {}) {
    try {
        return formats::decodeTim(tim, filter);
    } catch (const std::exception& error) {
        warnings.push_back(what + ": " + error.what());
        return makeMissingTexture();
    }
}

// The water's picture: the PC loads wat01 and wat02 first of all ground
// textures; the water surface's texture coordinates point at the second.
constexpr const char* kWaterPictures[] = {"language/tims/wat02.tim", "language/tims/wat01.tim"};

void loadWaterPicture(const core::VirtualFileSystem& vfs, MapScene& scene) {
    for (const char* path : kWaterPictures) {
        if (!vfs.exists(path)) continue;
        // A greyscale picture whose black (colour 0x0000) is opaque for the
        // PC's loader (no water colours: afAddToGroundTextures2 type 0), not
        // the PlayStation's usual "transparent": 0x8000 is opaque black here.
        const auto opaqueBlack = [](std::uint16_t colour, std::size_t) -> std::uint16_t {
            return colour == 0 ? std::uint16_t{0x8000} : colour;
        };
        scene.waterTexture = decodeOrPlaceholder(vfs.readFile(path), path, scene.warnings, opaqueBlack);
        return;
    }
    scene.warnings.push_back("no water picture (language/tims/wat02.tim): water drawn plain");
    scene.waterTexture = formats::RgbaImage{1, 1, {255, 255, 255, 255}};
}

void loadTerrain(const core::VirtualFileSystem& vfs, const std::string& base, const PaletteGrading& grading,
                 MapScene& scene) {
    const auto terrain = formats::MapTerrain::parse(vfs.readFile(base + ".pmg"));

    // The textures first: their palettes say which are water.
    if (!vfs.exists(base + ".ptg")) {
        scene.warnings.push_back(base + ".ptg missing: terrain drawn without textures");
    } else {
        const auto data = vfs.readFile(base + ".ptg");
        const auto images = formats::splitTextureTable(data);
        for (std::size_t i = 0; i < images.size(); ++i) {
            const std::string what = base + ".ptg texture " + std::to_string(i);
            TextureWater kind = TextureWater::Dry;
            try {
                kind = classifyTerrainTexture(formats::timPalette(images[i]));
            } catch (const std::exception& error) {
                scene.warnings.push_back(what + ": " + error.what());
            }
            // The terrain has its whole palettes graded; a shore's water
            // colours become transparent, so the water surface shows there.
            const bool shore = kind == TextureWater::Shore;
            const auto filter = [&grading, shore](std::uint16_t colour, std::size_t) -> std::uint16_t {
                if (shore && isWaterColour(colour)) return 0;
                return gradeColour(colour, grading);
            };
            scene.terrainTextures.push_back(decodeOrPlaceholder(images[i], what, scene.warnings, filter));
            scene.terrainWater.push_back(kind);
        }
    }

    scene.terrain = buildTerrainMesh(terrain, scene.terrainWater);
    scene.water = findWaterSurface(terrain, scene.terrainWater);
    if (scene.water) {
        scene.waterMesh = buildWaterMesh(*scene.water);
        loadWaterPicture(vfs, scene);
    }

    // Bounds of every vertex, for the camera.
    glm::vec3 low(std::numeric_limits<float>::max());
    glm::vec3 high(std::numeric_limits<float>::lowest());
    for (const auto& part : scene.terrain) {
        for (const auto& vertex : part.vertices) {
            low = glm::min(low, vertex.position);
            high = glm::max(high, vertex.position);
        }
    }
    scene.boundsMin = low;
    scene.boundsMax = high;
}

void loadModelTextures(const core::VirtualFileSystem& vfs, const std::string& base, const PaletteGrading& grading,
                       MapScene& scene) {
    if (!vfs.exists(base + ".mtd")) {
        scene.warnings.push_back(base + ".mtd missing: objects drawn without textures");
        return;
    }
    // FAC texture indices count the archive entries in order, so every
    // entry is kept, even repeated names.
    const auto archive = formats::PackageArchive::parse(vfs.readFile(base + ".mtd"));
    // Only the first colours of the objects' palettes are graded (see
    // MapColours.h): an 8-bit texture keeps the rest of its colours.
    const auto filter = [&grading](std::uint16_t colour, std::size_t index) {
        return index < kGradedObjectColours ? gradeColour(colour, grading) : colour;
    };
    for (const auto& entry : archive.entries()) {
        scene.modelTextures.push_back(
            decodeOrPlaceholder(archive.entryData(entry), base + ".mtd/" + entry.name, scene.warnings, filter));
    }
}

void loadObjects(const core::VirtualFileSystem& vfs, const std::string& base, MapScene& scene) {
    if (!vfs.exists(base + ".pog") || !vfs.exists(base + ".mad")) {
        scene.warnings.push_back(base + ": no objects (.pog or .mad missing)");
        return;
    }

    const auto archive = formats::PackageArchive::parse(vfs.readFile(base + ".mad"));
    const auto objects = formats::parseMapObjects(vfs.readFile(base + ".pog"));

    std::vector<glm::uvec2> textureSizes;
    for (const auto& image : scene.modelTextures) {
        textureSizes.emplace_back(image.width, image.height);
    }

    std::set<std::string> failedModels;
    // Loads model `name` into the scene once; false if it cannot be drawn.
    const auto loadModel = [&](const std::string& name) {
        if (scene.models.contains(name)) return true;
        if (failedModels.contains(name)) return false;
        const auto* vtx = archive.find(name + ".VTX");
        const auto* fac = archive.find(name + ".FAC");
        if (vtx == nullptr || fac == nullptr) return false;
        try {
            const auto* no2 = archive.find(name + ".NO2");
            const auto normals = no2 ? std::optional(archive.entryData(*no2)) : std::nullopt;
            const auto model = formats::Model::parse(archive.entryData(*vtx), archive.entryData(*fac), normals);
            scene.models[name] = buildModelMesh(model, textureSizes);
            return true;
        } catch (const std::exception& error) {
            scene.warnings.push_back(base + ".mad/" + name + ": " + error.what());
            failedModels.insert(name);
            return false;
        }
    };

    for (std::size_t index = 0; index < objects.size(); ++index) {
        const auto& object = objects[index];
        const std::string name = toUpper(object.modelName);
        if (archive.find(name + ".VTX") == nullptr || archive.find(name + ".FAC") == nullptr) {
            // No model: a logical object such as a hog start position.
            scene.markers.emplace_back(object.x, object.y, object.z);
            continue;
        }
        if (loadModel(name)) {
            scene.objects.push_back({name, objectTransform(object), index});
        }
    }

    // Objectives drop reward crates during the match (game/Objectives.h):
    // their models are loaded even when the map places none.
    for (const char* crate : kRewardCrateModels) {
        loadModel(crate);
    }
    for (const char* model : kEffectModels) {
        loadModel(model);
    }
}

} // namespace

glm::mat4 modelAxesToWorld() {
    // Models are stored at twice the world scale, with Y pointing down
    // (the PlayStation's convention) and with X and Z the other way round
    // from the map: a model's X runs along the map's Z. Seen on the maps
    // (block 28): a bridge's end ramps only join its middle, and a
    // windmill's sails only sit on its wall, with X and Z swapped. Flipping
    // Y and swapping X and Z together turn the model without mirroring it.
    const float s = formats::kModelToWorldScale;
    glm::mat4 axes(0.0f);
    axes[0] = glm::vec4(0.0f, 0.0f, s, 0.0f);   // model X -> world Z
    axes[1] = glm::vec4(0.0f, -s, 0.0f, 0.0f);  // model Y (down) -> world Y (up)
    axes[2] = glm::vec4(s, 0.0f, 0.0f, 0.0f);   // model Z -> world X
    axes[3] = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    return axes;
}

glm::mat4 objectTransform(const formats::MapObject& object) {
    glm::mat4 transform(1.0f);
    transform = glm::translate(transform, glm::vec3(object.x, object.y, object.z));
    // Yaw first (turning on the ground), then the tilts. In the game data
    // almost every object only uses the Y angle.
    transform = glm::rotate(transform, angleToRadians(object.angleY), glm::vec3(0, 1, 0));
    transform = glm::rotate(transform, angleToRadians(object.angleX), glm::vec3(1, 0, 0));
    transform = glm::rotate(transform, angleToRadians(object.angleZ), glm::vec3(0, 0, 1));
    return transform * modelAxesToWorld();
}

MapScene loadMapScene(const core::VirtualFileSystem& vfs, std::string_view mapName, const PaletteGrading& grading) {
    MapScene scene;
    scene.name = toUpper(mapName);
    const std::string base = "maps/" + core::toLower(mapName);

    if (!vfs.exists(base + ".pmg")) {
        throw std::runtime_error("Map '" + scene.name + "' not found (no " + base + ".pmg)");
    }

    loadTerrain(vfs, base, grading, scene);
    loadModelTextures(vfs, base, grading, scene);
    loadObjects(vfs, base, scene);
    return scene;
}

std::vector<std::string> listMaps(const core::VirtualFileSystem& vfs) {
    std::set<std::string> names;
    for (const auto& key : vfs.listFiles("maps")) {
        if (key.ends_with(".pmg")) {
            const auto slash = key.rfind('/');
            names.insert(toUpper(key.substr(slash + 1, key.size() - slash - 1 - 4)));
        }
    }
    return {names.begin(), names.end()};
}

} // namespace openhogs::scene
