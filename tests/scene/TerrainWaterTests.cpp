// Tests for the water of the maps (scene/TerrainWater.h): which terrain
// textures are water, the flat water surface and the tiles left out.
//
// The PC original marks water with the PlayStation "semi-transparent" bit
// in the textures' palettes. Getting this wrong either covers dry ground
// with water, or draws rivers as stepped ground tiles again instead of
// the flat surface the original shows.

#include "openhogs/scene/TerrainMesh.h"
#include "openhogs/scene/TerrainWater.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace openhogs;
using Catch::Approx;

namespace {

formats::MapTerrain oneBlock(std::int16_t height = 100) {
    formats::MapTerrain terrain;
    terrain.blocks.resize(1);
    terrain.blocks[0].xOffset = -1024;
    terrain.blocks[0].zOffset = -1024;
    terrain.blocks[0].heights.fill(height);
    return terrain;
}

} // namespace

// afAddToGroundTextures2's rule: unused colours (0x0000) do not count;
// a palette with only water colours is open water, a mixed one a shore.
TEST_CASE("Terrain textures are sorted into dry, shore and open water by their palettes", "[scene][water]") {
    const std::vector<std::uint16_t> dry{0x0000, 0x1234, 0x7FFF};
    const std::vector<std::uint16_t> shore{0x0000, 0x1234, 0x9234};
    const std::vector<std::uint16_t> open{0x0000, 0x8001, 0xFFFF};
    CHECK(scene::classifyTerrainTexture(dry) == scene::TextureWater::Dry);
    CHECK(scene::classifyTerrainTexture(shore) == scene::TextureWater::Shore);
    CHECK(scene::classifyTerrainTexture(open) == scene::TextureWater::Open);
    CHECK(scene::classifyTerrainTexture(std::vector<std::uint16_t>{0x0000}) == scene::TextureWater::Dry);
}

// The surface lies at the map's lowest height and covers the whole map;
// a map without water textures has none, and lava turns it to poison.
TEST_CASE("The water surface lies at the lowest terrain height across the map", "[scene][water]") {
    auto terrain = oneBlock();
    terrain.blocks[0].heights[7] = 40;
    terrain.blocks[0].tiles[3].textureIndex = 1;
    const std::vector<scene::TextureWater> kinds{scene::TextureWater::Dry, scene::TextureWater::Shore};

    const auto surface = scene::findWaterSurface(terrain, kinds);
    REQUIRE(surface);
    CHECK(surface->level == Approx(40.0f));
    CHECK(surface->min == glm::vec2(-1024.0f, -1024.0f));
    CHECK(surface->max == glm::vec2(1024.0f, 1024.0f));
    CHECK_FALSE(surface->poison);

    CHECK_FALSE(scene::findWaterSurface(terrain, {scene::TextureWater::Dry, scene::TextureWater::Dry}));

    terrain.blocks[0].tiles[0].surface = formats::SurfaceType::Lava;
    CHECK(scene::findWaterSurface(terrain, kinds)->poison);

    // Two cells across a 2048-wide block, each showing the picture once.
    const auto mesh = scene::buildWaterMesh(*surface);
    REQUIRE(mesh.size() == 1);
    CHECK(mesh[0].vertices.size() == 2 * 2 * 6);
    CHECK(mesh[0].vertices[0].position.y == Approx(40.0f));
}

// Open-water tiles are not drawn (the surface shows through); shores are.
TEST_CASE("Open-water tiles are left out of the terrain mesh", "[scene][water]") {
    auto terrain = oneBlock();
    terrain.blocks[0].tiles[0].textureIndex = 1;  // open water
    terrain.blocks[0].tiles[1].textureIndex = 2;  // shore
    const std::vector<scene::TextureWater> kinds{scene::TextureWater::Dry, scene::TextureWater::Open,
                                                 scene::TextureWater::Shore};
    std::size_t triangles = 0;
    for (const auto& part : scene::buildTerrainMesh(terrain, kinds)) {
        CHECK(part.textureIndex != 1);
        triangles += part.vertices.size() / 3;
    }
    CHECK(triangles == 15 * 2);
}
