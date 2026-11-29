// LookProbe.cpp - see LookProbe.h for an overview.

#include "openhogs/debug/LookProbe.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <sstream>

namespace openhogs::debug {

namespace {

// The ground is found by walking along the ray in steps this long, then
// narrowing down the step where the ray went under it. Shorter than a
// tile, so a ridge is not stepped over.
constexpr float kGroundStep = 32.0f;
constexpr int kGroundRefinements = 12;

std::string_view surfaceName(formats::SurfaceType surface) {
    using formats::SurfaceType;
    switch (surface) {
    case SurfaceType::Mud: return "mud";
    case SurfaceType::Grass: return "grass";
    case SurfaceType::Metal: return "metal";
    case SurfaceType::Wood: return "wood";
    case SurfaceType::Water: return "water";
    case SurfaceType::Stone: return "stone";
    case SurfaceType::Rock: return "rock";
    case SurfaceType::Sand: return "sand";
    case SurfaceType::Ice: return "ice";
    case SurfaceType::Snow: return "snow";
    case SurfaceType::Quagmire: return "quagmire";
    case SurfaceType::Lava: return "lava";
    }
    return "unknown";
}

// How far along the ray it first goes under the ground.
std::optional<float> rayHitsGround(const game::TerrainHeightField& terrain, const glm::vec3& eye,
                                   const glm::vec3& direction, float reach) {
    const auto under = [&](float along) {
        const glm::vec3 p = eye + direction * along;
        return terrain.contains(p.x, p.z) && p.y <= terrain.heightAt(p.x, p.z);
    };
    if (under(0.0f)) return 0.0f;
    for (float along = kGroundStep; along <= reach; along += kGroundStep) {
        if (!under(along)) continue;
        float above = along - kGroundStep;
        float below = along;
        for (int i = 0; i < kGroundRefinements; ++i) {
            const float middle = (above + below) / 2.0f;
            (under(middle) ? below : above) = middle;
        }
        return below;
    }
    return std::nullopt;
}

} // namespace

std::optional<float> rayHitsBox(const game::CollisionBox& box, const glm::vec3& eye, const glm::vec3& direction) {
    // Into the box's own axes, where it is an axis-aligned box: turn the
    // ray back by the box's yaw round its centre. (A turn by yaw maps the
    // box's X axis onto (cos, 0, -sin), as for map objects.)
    const float c = std::cos(box.yawRadians);
    const float s = std::sin(box.yawRadians);
    const auto toBox = [&](const glm::vec3& v) { return glm::vec3(c * v.x - s * v.z, v.y, s * v.x + c * v.z); };
    const glm::vec3 origin = toBox(eye - box.centre);
    const glm::vec3 way = toBox(direction);

    // The slab test: the ray is inside the box between the latest entry
    // and the earliest exit over the three pairs of faces.
    float enter = 0.0f;
    float leave = std::numeric_limits<float>::max();
    for (int axis = 0; axis < 3; ++axis) {
        const float half = box.halfSize[axis];
        if (std::abs(way[axis]) < 1e-8f) {
            if (std::abs(origin[axis]) > half) return std::nullopt;  // parallel and outside
            continue;
        }
        float t0 = (-half - origin[axis]) / way[axis];
        float t1 = (half - origin[axis]) / way[axis];
        if (t0 > t1) std::swap(t0, t1);
        enter = std::max(enter, t0);
        leave = std::min(leave, t1);
        if (enter > leave) return std::nullopt;
    }
    return enter;
}

std::optional<LookTarget> probeLook(const game::MapCollision& map, const glm::vec3& eye, const glm::vec3& direction,
                                    float reach) {
    const glm::vec3 way = glm::normalize(direction);
    std::optional<LookTarget> nearest;
    for (const auto& box : map.boxes()) {
        const auto along = rayHitsBox(box, eye, way);
        if (!along || *along > reach || (nearest && *along >= nearest->distance)) continue;
        nearest = LookTarget{LookTarget::Kind::Object, eye + way * *along, *along, box.object};
    }
    const float groundReach = nearest ? nearest->distance : reach;
    if (const auto along = rayHitsGround(map.terrain(), eye, way, groundReach)) {
        nearest = LookTarget{LookTarget::Kind::Ground, eye + way * *along, *along, 0};
    }
    return nearest;
}

std::string describeTile(const game::TerrainHeightField& terrain, const glm::vec3& point) {
    if (!terrain.contains(point.x, point.z)) return "off the map";
    const auto& tile = terrain.tileAt(point.x, point.z);
    const int column = static_cast<int>(std::floor((point.x - terrain.minX()) / formats::kTileSize));
    const int row = static_cast<int>(std::floor((point.z - terrain.minZ()) / formats::kTileSize));
    std::ostringstream out;
    out << "tile " << column << "," << row << " texture " << tile.textureIndex << " orientation "
        << static_cast<int>(tile.orientation);
    if (tile.orientation & formats::TileOrientation::FlipX) out << " flip-x";
    if (tile.orientation & formats::TileOrientation::Rotate90) out << " rot90";
    if (tile.orientation & formats::TileOrientation::Rotate180) out << " rot180";
    out << " height " << static_cast<int>(std::lround(terrain.heightAt(point.x, point.z))) << " surface "
        << surfaceName(tile.surface);
    if (tile.isWater) out << " water";
    if (tile.isWall) out << " wall slip " << static_cast<int>(tile.slip);
    if (tile.isMine) out << " mine";
    return out.str();
}

} // namespace openhogs::debug
