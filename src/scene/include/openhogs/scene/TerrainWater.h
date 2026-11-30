// TerrainWater.h
//
// Water, as the PC original draws it (_d3d.dll, read in block 28; see
// docs/formats/maps.md, "Water"):
//
//   - A map texture's palette colours with bit 15 set (the PlayStation's
//     "semi-transparent" flag) are water. afAddToGroundTextures2 sorts the
//     textures by them: no such colour = dry ground; some = a shore, whose
//     water pixels become transparent; all of them = open water.
//   - Tiles with an open-water texture are not drawn at all
//     (the terrain loop skips texture type 2).
//   - Under everything lies one flat, see-through water surface across the
//     whole map (FUN_1000b330 / FUN_1000b440): a grid of 1024-unit cells,
//     each showing the water picture once, at the height of the map's
//     lowest terrain sample (afSetMap keeps the smallest height), tinted
//     blue at half opacity, or green on maps with lava (poison). Its
//     picture (wat02.tim, dark greys) slides slowly along Z.
//
// So rivers and lakes are holes in the ground through which the flat
// water shows, instead of tiles that follow the ground's steps.

#pragma once

#include "openhogs/formats/MapTerrain.h"
#include "openhogs/scene/Geometry.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace openhogs::scene {

// What a terrain texture is, from its palette.
enum class TextureWater {
    Dry,    // no water colour: drawn as it is
    Shore,  // some water colours: those pixels are transparent
    Open,   // only water colours: its tiles are not drawn
};

// A palette colour that is water (bit 15 set; 0x0000 is "transparent", not water).
inline bool isWaterColour(std::uint16_t colour) {
    return colour != 0 && (colour & 0x8000) != 0;
}

TextureWater classifyTerrainTexture(std::span<const std::uint16_t> palette);

// The flat water surface of a map.
struct WaterSurface {
    float level = 0.0f;       // height of the surface
    glm::vec2 min{0.0f};      // the map's corners on the ground (x, z)
    glm::vec2 max{0.0f};
    bool poison = false;      // the map has lava: the water is green
};

// The surface, if any tile of the map shows water (a shore or open
// water); `kinds` has an entry per PTG texture.
std::optional<WaterSurface> findWaterSurface(const formats::MapTerrain& terrain,
                                             const std::vector<TextureWater>& kinds);

// One water cell is this wide; its picture is shown once per cell.
inline constexpr float kWaterCellSize = 1024.0f;

// The surface as triangles (texture index 0), each cell with texture
// coordinates 0..1 (u along X, v along Z), so a repeating texture can
// slide across it.
Mesh buildWaterMesh(const WaterSurface& surface);

// The original moves the water's vertices 4 units along Z every frame
// (wrapping every cell); at 25 frames a second that slides the picture by
// this much each second, in cells (decision 184).
inline constexpr float kWaterScrollCellsPerSecond = 4.0f * 25.0f / kWaterCellSize;

// Tint of the surface: the executable's colours 0x808484FF (blue) and,
// with lava, 0x8000FF00 (green), both at half opacity.
inline constexpr glm::vec4 kWaterTint{0x84 / 255.0f, 0x84 / 255.0f, 1.0f, 0.5f};
inline constexpr glm::vec4 kPoisonWaterTint{0.0f, 1.0f, 0.0f, 0.5f};

// The PlayStation's water is a deeper, nearly opaque blue: about
// (45, 120, 155) on RUMBLE in the emulator (block 30), where the PC's tint
// over wat02 gives a pale grey-blue. Tinting the dark wat02 picture that
// much would multiply its pattern into cyan stripes, so under the
// PlayStation rules the surface is drawn plain in this colour, at 90 %
// opacity (decision 185).
inline constexpr glm::vec4 kPlayStationWaterColour{45 / 255.0f, 120 / 255.0f, 155 / 255.0f, 0.9f};

} // namespace openhogs::scene
