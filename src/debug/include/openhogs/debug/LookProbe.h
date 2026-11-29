// LookProbe.h
//
// What is at the middle of the screen: the debug environment follows the
// camera's line of sight to the first collision box or piece of ground it
// meets, so its overlays can describe that object or tile, a note can say
// what the tester was looking at, and the hog can be teleported there.

#pragma once

#include "openhogs/game/MapCollision.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <optional>
#include <string>

namespace openhogs::debug {

struct LookTarget {
    enum class Kind { Ground, Object };
    Kind kind = Kind::Ground;
    glm::vec3 point{0.0f};      // where the line of sight meets it
    float distance = 0.0f;      // from the eye
    std::size_t object = 0;     // Kind::Object: its map object (.POG index)
};

// How far the probe looks: farther than any map is wide.
inline constexpr float kLookProbeReach = 40000.0f;

// The first box or ground the ray from `eye` along `direction` meets,
// within `reach`; std::nullopt if it meets nothing (the sky, off the map).
std::optional<LookTarget> probeLook(const game::MapCollision& map, const glm::vec3& eye, const glm::vec3& direction,
                                    float reach = kLookProbeReach);

// Where a ray first enters a collision box, as a distance along the ray
// (0 if it starts inside); std::nullopt if it misses. `direction` must be
// a unit vector.
std::optional<float> rayHitsBox(const game::CollisionBox& box, const glm::vec3& eye, const glm::vec3& direction);

// The tile under a point, as "column,row" counted from the map's corner
// (the same numbers as the map audit), and the tile's data in words:
// "tile 33,12 texture 41 rot 2 flip-x height 512 surface grass wall".
std::string describeTile(const game::TerrainHeightField& terrain, const glm::vec3& point);

} // namespace openhogs::debug
