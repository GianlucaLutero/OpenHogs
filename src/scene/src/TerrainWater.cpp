// TerrainWater.cpp - see TerrainWater.h for an overview.

#include "openhogs/scene/TerrainWater.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace openhogs::scene {

TextureWater classifyTerrainTexture(std::span<const std::uint16_t> palette) {
    // As afAddToGroundTextures2: unused (0x0000) colours do not count.
    bool anyWater = false;
    bool anyDry = false;
    for (const std::uint16_t colour : palette) {
        if (colour == 0) continue;
        (isWaterColour(colour) ? anyWater : anyDry) = true;
    }
    if (anyWater && !anyDry) return TextureWater::Open;
    return anyWater ? TextureWater::Shore : TextureWater::Dry;
}

std::optional<WaterSurface> findWaterSurface(const formats::MapTerrain& terrain,
                                             const std::vector<TextureWater>& kinds) {
    if (terrain.blocks.empty()) return std::nullopt;
    bool water = false;
    WaterSurface surface;
    surface.level = std::numeric_limits<float>::max();
    surface.min = glm::vec2(std::numeric_limits<float>::max());
    surface.max = glm::vec2(std::numeric_limits<float>::lowest());
    for (const auto& block : terrain.blocks) {
        for (const auto height : block.heights) surface.level = std::min(surface.level, static_cast<float>(height));
        for (const auto& tile : block.tiles) {
            if (tile.textureIndex < kinds.size() && kinds[tile.textureIndex] != TextureWater::Dry) water = true;
            if (tile.surface == formats::SurfaceType::Lava) surface.poison = true;
        }
        const glm::vec2 corner{block.xOffset, block.zOffset};
        surface.min = glm::min(surface.min, corner);
        surface.max = glm::max(surface.max, corner + glm::vec2(formats::kBlockSize));
    }
    if (!water) return std::nullopt;
    return surface;
}

Mesh buildWaterMesh(const WaterSurface& surface) {
    MeshPart part;
    part.textureIndex = 0;
    const int columns = std::max(1, static_cast<int>(std::ceil((surface.max.x - surface.min.x) / kWaterCellSize)));
    const int rows = std::max(1, static_cast<int>(std::ceil((surface.max.y - surface.min.y) / kWaterCellSize)));
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const float x0 = surface.min.x + static_cast<float>(column) * kWaterCellSize;
            const float z0 = surface.min.y + static_cast<float>(row) * kWaterCellSize;
            const float x1 = x0 + kWaterCellSize;
            const float z1 = z0 + kWaterCellSize;
            const Vertex a{{x0, surface.level, z0}, {0.0f, 0.0f}, 1.0f};
            const Vertex b{{x1, surface.level, z0}, {1.0f, 0.0f}, 1.0f};
            const Vertex c{{x0, surface.level, z1}, {0.0f, 1.0f}, 1.0f};
            const Vertex d{{x1, surface.level, z1}, {1.0f, 1.0f}, 1.0f};
            part.vertices.insert(part.vertices.end(), {a, b, c, b, d, c});
        }
    }
    return {part};
}

} // namespace openhogs::scene
