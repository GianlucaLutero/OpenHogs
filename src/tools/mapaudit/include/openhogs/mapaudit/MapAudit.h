// MapAudit.h
//
// The map audit (block 28): checks how every map is built and lists what
// looks wrong, so the defects can be found map by map instead of by
// chance while playing. `openhogs-mapaudit` writes one report per map
// and a summary; it can also render a gallery of fixed views of each map.
//
// What is checked:
//   - objects: models the map names but its archive does not have (logical
//     markers such as the hogs' "_ME" starts are counted apart), models
//     that fail to load, objects floating above or sunk into the ground
//     (floating: nothing holds them up, neither the ground nor an object
//     they touch that is itself held up), objects outside the map,
//     objects tilted on X or Z (almost every object only turns on Y);
//   - models: degenerate triangles, texture coordinates outside the
//     texture;
//   - terrain: how many tiles use each orientation, the water textures
//     (shore, open water), wall tiles, tiles whose texture index is past
//     the end of the .PTG, the lowest and highest heights.
//
// Everything here only reads the game files: no window, no OpenGL.

#pragma once

#include "openhogs/core/VirtualFileSystem.h"
#include "openhogs/scene/MapScene.h"

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace openhogs::mapaudit {

// An object that looks wrong, and by how much.
struct ObjectFinding {
    std::size_t object = 0;    // index in the .POG
    std::string model;
    glm::vec3 position{0.0f};  // as the .POG places it
    float amount = 0.0f;       // floating / sunk: the gap in world units
};

// Problems of one model's triangles.
struct ModelFinding {
    std::string model;
    std::size_t degenerateTriangles = 0;
    std::size_t texturesOutside = 0;  // corners whose texture coordinates are outside 0..1
};

struct MapAudit {
    std::string map;
    std::size_t objects = 0;         // in the .POG
    std::size_t drawnObjects = 0;    // with a model that loads
    std::map<std::string, int> hogStarts;      // "_ME" markers by name
    std::map<std::string, int> missingModels;  // other names without a model, with their count
    std::vector<std::string> warnings;         // from loading the scene
    std::vector<ObjectFinding> floating;
    std::vector<ObjectFinding> sunk;
    std::vector<ObjectFinding> outside;
    std::vector<ObjectFinding> tilted;
    std::vector<ModelFinding> models;

    // Terrain.
    std::array<int, 8> orientations{};  // tiles per orientation byte (0-7)
    int shoreTextures = 0;
    int openWaterTextures = 0;
    int openWaterTiles = 0;
    int wallTiles = 0;
    int badTextureTiles = 0;  // texture index past the end of the .PTG
    float lowest = 0.0f;
    float highest = 0.0f;

    // Problems found, for the summary.
    std::size_t problemCount() const;
};

// An object's bottom more than this far above the ground, with nothing
// holding it up, is floating; an object under the ground, or with its
// bottom more than half its height (and half this) under it, sunk.
inline constexpr float kFloatingGap = 64.0f;

// Checks one map. Throws std::runtime_error if its terrain is missing.
MapAudit auditMap(const core::VirtualFileSystem& vfs, std::string_view map);

// Checks an already loaded scene with its .POG objects and terrain (what
// auditMap does after loading them; used by the tests).
MapAudit auditScene(const scene::MapScene& scene, const std::vector<formats::MapObject>& objects,
                    const formats::MapTerrain& terrain);

// The report of one map, in Markdown.
std::string formatAudit(const MapAudit& audit);

// One table with a row per map.
std::string formatSummary(const std::vector<MapAudit>& audits);

} // namespace openhogs::mapaudit
