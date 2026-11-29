// TerrainMesh.cpp - see TerrainMesh.h for an overview.

#include "openhogs/scene/TerrainMesh.h"

#include <map>
#include <utility>

namespace openhogs::scene {

namespace {

using formats::kBlockSize;
using formats::kSamplesPerBlockSide;
using formats::kTileSize;
using formats::kTilesPerBlockSide;

// Baked shading is stored as 0-255; most samples are between 150 and 230.
// Dividing by 255 keeps the textures' colours close to the original game
// (dividing by 128, the PlayStation "neutral" value, over-exposes them).
constexpr float kNeutralShading = 255.0f;

float sampleBrightness(const formats::TerrainBlock& block, int column, int row) {
    const auto index = static_cast<std::size_t>(row * kSamplesPerBlockSide + column);
    return static_cast<float>(block.shading[index]) / kNeutralShading;
}

} // namespace

glm::vec3 terrainSamplePosition(const formats::TerrainBlock& block, int column, int row) {
    return {static_cast<float>(block.xOffset + column * kTileSize),
            static_cast<float>(block.height(column, row)),
            static_cast<float>(block.zOffset + kBlockSize - row * kTileSize)};
}

std::array<glm::vec2, 4> tileTextureCoordinates(std::uint8_t orientation) {
    // As the PC renderer does it (_d3d.dll: afAdjustMapTile stores the
    // flags, FUN_10001000 applies them): the four texture corners are kept
    // in order round the tile, top-left, top-right, bottom-right,
    // bottom-left, and the flags move them between the tile's corners.
    // First the flip swaps left and right; then each quarter turn moves
    // every corner's coordinate one place on round the tile.
    std::array<glm::vec2, 4> round{glm::vec2{0, 0}, glm::vec2{1, 0}, glm::vec2{1, 1}, glm::vec2{0, 1}};
    if (orientation & formats::TileOrientation::FlipX) {
        round = {round[1], round[0], round[3], round[2]};
    }
    // Rotate90 and Rotate180 add up to the number of quarter turns (3 = 270).
    const int quarterTurns = ((orientation & formats::TileOrientation::Rotate90) ? 1 : 0) +
                             ((orientation & formats::TileOrientation::Rotate180) ? 2 : 0);
    for (int i = 0; i < quarterTurns; ++i) {
        round = {round[3], round[0], round[1], round[2]};
    }
    // Back to this function's order: (column, row), (column+1, row),
    // (column, row+1), (column+1, row+1).
    return {round[0], round[1], round[3], round[2]};
}

Mesh buildTerrainMesh(const formats::MapTerrain& terrain, const std::vector<TextureWater>& waterKinds) {
    // Collect triangles per texture first, then turn the map into a list.
    std::map<std::uint32_t, std::vector<Vertex>> trianglesByTexture;

    for (const auto& block : terrain.blocks) {
        for (int row = 0; row < kTilesPerBlockSide; ++row) {
            for (int column = 0; column < kTilesPerBlockSide; ++column) {
                const auto& tile = block.tile(column, row);
                if (tile.textureIndex < waterKinds.size() && waterKinds[tile.textureIndex] == TextureWater::Open) {
                    continue;  // open water: the water surface shows here
                }
                const auto uv = tileTextureCoordinates(tile.orientation);

                // The four corners of the tile, in the same order as `uv`.
                const std::array<std::pair<int, int>, 4> corners{
                    std::pair{column, row}, std::pair{column + 1, row},
                    std::pair{column, row + 1}, std::pair{column + 1, row + 1}};
                std::array<Vertex, 4> v;
                for (std::size_t i = 0; i < 4; ++i) {
                    const auto [c, r] = corners[i];
                    v[i] = {terrainSamplePosition(block, c, r), uv[i], sampleBrightness(block, c, r)};
                }

                auto& out = trianglesByTexture[tile.textureIndex];
                out.insert(out.end(), {v[0], v[1], v[2]});
                out.insert(out.end(), {v[1], v[3], v[2]});
            }
        }
    }

    Mesh mesh;
    for (auto& [texture, vertices] : trianglesByTexture) {
        mesh.push_back({texture, std::move(vertices)});
    }
    return mesh;
}

} // namespace openhogs::scene
