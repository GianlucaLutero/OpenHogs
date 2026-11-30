# The original executable

What OpenHogs has learned by reading the code of the PC game
(`warhogs_.exe`, Steam release v1.2b) with Ghidra (`tools/ghidra/README.md`).
Nothing from the executable is copied into OpenHogs: the findings below
are facts (which file, which number, which order) that the new engine
reproduces with its own code.

Addresses are given as file offset / virtual address. Function names are
Ghidra's automatic names (`FUN_<address>`), so they can be found again in
a fresh analysis.

## The files

| File | What it is |
|------|------------|
| `warhogs_.exe` | The game: menus, rules, campaign, AI, sound and video choices. Sections: `.text` from VA 0x401000 (file 0x400), `.rdata` 0x4BC000 (0xBB400), `.data` 0x4C0000 (0xBEE00). |
| `Data/_d3d.dll` | The renderer. Exports `af...` functions (`afLoadTims`, `afDrawText`, ...) that the game calls for textures, models and text. It only draws: no game data is chosen there. |
| `wh32LIB.DLL` | A LaserLok copy-protection loader that starts the game. Nothing for OpenHogs. |

## Levels

### Names: 0xD0790 / VA 0x4D1990

59 pointers to map names; index *n* is level *n*:

| # | Map | # | Map | # | Map | # | Map |
|---|-----|---|-----|---|-----|---|-----|
| 0 | ROAD | 15 | BRIDGE | 30 | DVAL | 45 | PLAY2 |
| 1 | TRENCH | 16 | BAY | 31 | ICE | 46 | ICEFLOW |
| 2 | RUMBLE | 17 | DESVAL | 32 | BUTE | 47 | RIDGE |
| 3 | DEVI | 18 | SNAKE | 33 | MAZE | 48 | ARCHI |
| 4 | TWIN | 19 | EMPLACE | 34 | SEPIA1 | 49 | DEMO2 |
| 5 | ZULUS | 20 | KEEP | 35 | DBOWL | 50 | ISLAND |
| 6 | SNIPER | 21 | SUPLINE | 36 | MLAKE | 51 | LAKE |
| 7 | GUNS | 22 | TESTER | 37 | CMASS | 52 | ONEWAY |
| 8 | OASIS | 23 | FOOT | 38 | ARTGUN | 53 | GENSNOW |
| 9 | MASHED | 24 | FINAL | 39 | DVAL2 | 54 | GENDESRT |
| 10 | CAMP | 25 | ESTU | 40 | HELL3 | 55 | GENBRACK |
| 11 | LIBERATE | 26 | DEMO | 41 | HELL2 | 56 | GENMUD |
| 12 | MEDIX | 27 | BOOM | 42 | LUNAR1 | 57 | GENCHALK |
| 13 | FJORDS | 28 | BHILL | 43 | CREEPY2 | 58 | GENLAVA |
| 14 | EYRIE | 29 | LECPROD | 44 | PLAY1 | | |

The displayed name of level *n* is entry 11 + *n* of `gtext`. Levels
53–58 are the types of generated map. OpenHogs: `game::allLevels()` in
`src/game/src/Levels.cpp`.

### Properties: 0xD4010 / VA 0x4D5210

53 records of 15 int32 (60 bytes), one per fixed level, copied to VA
0x520708 when a level is loaded.

| Field | Content | Used by |
|-------|---------|---------|
| 0 | **sky** (table below) | the dome, the fog, the weather, the sound bank |
| 1 | desaturation of the textures: steps (of 31) towards grey, 5 = all grey | `_d3d.dll` |
| 2 | brightness added to every channel (signed), besides the renderer's own +3 | `_d3d.dll` |
| 3 | tint strength, per cent | `_d3d.dll` |
| 4 | tint colour, bytes red, green, blue (each channel becomes (tint + 8) × grey / 16) | `_d3d.dll` |
| 5–14 | an ambient colour (5), three light directions (6, 8, 10) and their colours (12, 13, 14): the PlayStation's lighting | not read by the PC executable |

The record is passed to `afLoadTims` when the map's objects' textures
(`Maps/<map>.MTD`) are loaded and to `afIfaceInit` for the terrain's
(`afAddToGroundTextures2`, `.PTG`); both recolour the textures' palettes
with fields 1–4, in that order, on the PlayStation's 5-bit channels. The
objects' textures only have their first 16 palette colours changed. The
renderer's +3 brightness and the tint's +8 are globals of `_d3d.dll`
(0x10022058, 0x1002205C). OpenHogs: `scene::gradeColour`; the eight sets
of values the levels share are named in `Levels.cpp` (sunny meadows green
15 %, deserts and sunsets red 10 % and −2, the night blue 60 %...).

| Sky | Dome texture (`Chars/<name>.mad` on `Chars/skydome.mad`) | Weather | Sound bank |
|-----|------|---------|------------|
| 0 | coldsky | snow (`Chars/snow.mtd`) | day |
| 1 | desert | – | day |
| 2, 3, 4 | night1 | – | night |
| 5 | ominous | rain (`Chars/rain.mtd`) | day |
| 6 | sunny | – | day |
| 7 | sunrise | – | day |
| 8 | sunset | – | night |
| 9 | toy | – | day |
| 10 | space | – | day |

- The dome: `FUN_004866b0` loads both halves of `Chars/skydome.mad`
  (`skydome`, the upper half, and `skydomeu`, the lower; a half-sphere of
  radius 15778 model units) with the sky's archive of four pictures and
  stretches them 16 times across and 8 times up.
- The fog (`FUN_00485550` → `afSetFog`, linear table fog): start 238 and
  end 4524 (sky 0), 3571 (1), 2749 (2, 3, 4, 10), 4048 (6–9), and start 425
  and end 2125 (5); colours F8F8F8, FCC074, black, 8FAFCD (5), D0D7E0 (6),
  E5BF80 (7), FFD09F (8), C0FFFF (9). Two more colours per sky at 0x4D5E80
  are copied around but their use was not found.
- The weather is drawn by `FUN_004a9ed0`, called only for skies 0 and 5.
- `FUN_00485550` loads `audio\sfxnight.srl` for skies 2, 3, 4 and 8 and
  `audio\sfxday.srl` otherwise. In the PC release the two banks are
  byte-for-byte identical, so the night ambience files `AMB_1N.wav` and
  `AMB_2N.wav` are never heard (OpenHogs plays them at night:
  `docs/open-decisions.md`).

## Campaign

| Table | Offset / VA | Content |
|-------|-------------|---------|
| Mission order | 0xD05F0 / 0x4D17F0 | 26 level numbers, mission 0 (Boot Camp) to 25 |
| Turn times | 0xD0660 / 0x4D1860 | 26 values in seconds (99 = no hurry) |

Details and the resulting mission list: `docs/formats/campaign.md`.

## Videos

The PC videos are Bink files (`BIKf`, 320 × 240, about 25 frames per
second) in `Language/Streams/`. `FUN_0043ee10` plays one; a key press
skips it (flag at VA 0x520848).

**Start-up** (`FUN_0047de90`): `infologo.bik`, `sheff.bik`, then
`fmv 01` and `fmv 02`.

**Between missions** (`FUN_004821c0`), with the number of the next
mission held at VA 0x51F17B:

| Next mission | Video |
|--------------|-------|
| 6, 11, 16, 21 (a new island) | `fmv 03`, `fmv 04`, `fmv 05`, `fmv 06` |
| 25 (Isle of Swill) | `fmv 07` |
| campaign complete (in hard mode: back to 1) | `fmv 08`, then `fmv 09` |

The names `fmv03`...`fmv08` are an array of pointers at VA 0x4D18D0.
On PC, `fmv 02` and `fmv 09` are 1-byte placeholders: the second intro
film and the hard-mode ending exist only on PlayStation. A key press
during the start-up videos skips the rest of them. OpenHogs:
`game::introCutscenes()`, `game::campaignCutscenes()`, played by
`gameapp::CutscenePlayer` (format: `docs/formats/bink.md`).

## Sound

- **Speech**: `FUN_0043af70` builds paths such as `speech\sku1\pig...`;
  other sections are `sku1\train` (Boot Camp) and `sku1\sarge\` (the
  sergeant). Which line goes with which event is still to be mapped
  (block `original-audio`).
- **Music**: `FUN_0043b4c0` plays clip *index* + 3, up to 0x1D.

## Resources loaded for a match (HUD and effects)

| File | Entries |
|------|---------|
| `Language/Tims/dashtims.mad` | 46: power bar (`newpow1`–`7`, `powg1`), clock (`clock01`–`04`, `timlit`, `timer0`–`9`), `sights`, `target`, `pcpie4`, `score1`–`2`, pause (`pause1`–`8`), angle (`ang1`–`4`)... |
| `Language/Tims/tboxtims.mad` | 4: text box frame (`npro1`–`4`) |
| `Language/Tims/mapicons.mtd` | 8: radar map (`map1`, `iconpig`, `iconhart`, `iconpkup`, `iconprop`, `bomb`, `rain`, `snow`) |
| `Language/Tims/facetims.mad` | 25: `aburst`, `croshair`, `point01`–`02`, `arrow000`, weapon icons `wepn01`–`20` |
| `Language/Tims/flagtims.mad` | 1: `cross` |
| `Language/Tims/expltims.mad` | 27: damage numbers (`num0`–`9`), `heart`, smoke and fire frames (`pcfx003`–`013`), `splodge`, `Shad_org` (shadow) |
| `Chars/sight.mtd`, `Chars/propoint.mtd` | aiming sight, promotion point marker |
| `Maps/<map>.MTD` | the map's own textures |

Their positions on screen and how they move: `docs/formats/hud.md`.

## Hogs: weapons, movement, water

- The weapon in a hog's hand, its aiming pose and its "getting out"
  animation come from the weapon table at 0x4D7300; the renderer carries
  the weapon rigidly on bone 5. See [weapons.md](weapons.md).
- `FUN_0046b1e0` moves a hog. The hog the player controls is kept within
  ±0x3000 (12288 units) of the map's centre, one block short of each edge
  ("Blocked by world limits"). `FUN_00478ca0` tries a blocked step again
  up to 128 units higher, in steps of 32 ("Trying step up"), then sideways
  ("Trying sidestep").
- `FUN_0046afc0`: no jump from wall triangles or from water ("Can't jump
  from this tile type").
- A point is water when its tile has surface 4 (water) or 11 (lava) and
  the renderer's `afIsPointWatery` says its texture is water there (the
  textures are analysed for water colours). The hog enters the swimming
  state (`FUN_00470190`, the `FT_WATER` splash) with animation 5 if it holds
  a weapon, 6 otherwise. A hog dying in water plays animation 74 with
  `P_DROWN`; elsewhere one of 57-73 at random.
- `FUN_00472dd0` finds the direction of the nearest shore for a hog in
  the water that swims back by itself.

## Front end

The menus are a table of 52 screens drawn by screen type, with springs and
frame sequences for their moving parts: see [front-end.md](front-end.md).

## Differences between versions

What the PlayStation's own code says is in
[executable-ps1.md](executable-ps1.md).

Collected from guides, reviews and fan sites (see the README's Credits);
they decide what block `version-variants` has to offer. OpenHogs follows
the PC by default and the PlayStation with `[Game] Version = ps1`
(`game::GameVersion`): the computer's hogs walk, the turn tunes loop and
the hard mode follows the first victory.

| Version | Notes |
|---------|-------|
| PlayStation PAL, SLES-01041 | Text in English, French, German, Spanish and Italian; English voices (Rik Mayall). |
| PlayStation PAL localised, SLES-02766/02767/02768/02769 | French, German, Spanish and Italian editions with local voice actors (Italian: Giovanni Battezzato, December 2001). |
| PlayStation NTSC-U, SLUS-01195 | English. |
| PC (1.2b, Steam/GOG) | Computer hogs do not walk between shots; no looping turn theme (team theme, then random tracks); no New Game+ "hard mode" (enemies one rank higher, extra ending `fmv 09`); more objects on the maps; generally harder; partial localisations. |
