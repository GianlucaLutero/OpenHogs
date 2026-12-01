# Architecture

OpenHogs is split into small modules. Each module is a static library with
a public interface in `src/<module>/include/openhogs/<module>/` and a private
implementation in `src/<module>/src/`. A module may only depend on modules
listed before it below.

| Module | Status | Responsibility |
|--------|--------|----------------|
| `core`    | done    | Shared building blocks: `BinaryReader`, `IniFile` (with `setIniValue`/`updateIniFile`, which save a changed setting into the user's file without losing its comments), path helpers, `VirtualFileSystem`. No dependencies. |
| `content` | done    | Replaceable content: user config, content packs, language selection. Builds the virtual file system the rest of the game reads from. |
| `formats` | done | Parsers for the original file formats: MAD/MTD archives, text tables and encoding (with accents), TIM textures, models (VTX/NO2/FAC), maps (PMG/POG/PTG), sounds (WAV, `.srl` banks), the hogs' skeleton (HIR) and animations (mcap), PlayStation disc images (with their XA speech) and raw pictures, BMP pictures and the bitmap fonts, `.mgl` compressed pictures (`MglPicture`). See [formats/](formats/). |
| `tools/text` | done | `openhogs-text`: converts text tables to editable UTF-8 listings and back. |
| `tools/langpack` | done | `openhogs-langpack`: builds a language pack from the PlayStation disc (text alignment, overrides, briefing conversion, the dubbed speech of the localised releases). |
| `tools/video` | done | Browser scripts to study footage of the original on YouTube: preview sheets of a whole video, grids of chosen frames (see `docs/video/`). |
| `tools/ps1` | done | Python and Ghidra scripts to study the PlayStation version (unpack its packed code, pair its functions with the PC's, compare the data tables) and a Lua probe that drives PCSX-Redux from text files (see `docs/formats/executable-ps1.md`). Not built with CMake. |
| `tools/extractor` | done | `openhogs-extract`: unpacks archives, converts textures to PNG and text tables to text. |
| `tools/mapaudit` | done | The map audit (`MapAudit`): every map's objects floating or sunk, missing models, objects outside or tilted, broken model triangles, the terrain's orientations and water, as Markdown reports. `apps/mapaudit` is the `openhogs-mapaudit` program, which also renders a gallery of fixed views. |
| `scene`   | done | Turns map data into triangles grouped by texture, places objects. Poses the hogs (`CharacterPose`: bone transforms, blending between frames) and loads them (`CharacterLibrary`: classes, teams, animation names); carries weapons rigidly on the hand bone (`buildCarriedModelMesh`); facial expressions and blinking (`CharacterExpressions`). The effects' particles (`Particles`: fire, smoke, earth, foam, scorch marks). Each level's recolouring of its textures (`MapColours`), the sky dome (`SkyDome`) and the water: which textures are water and the flat water surface under the map (`TerrainWater`). Pure CPU code, unit tested. |
| `ui`      | in progress | What the player sees and does around a match, with no drawing code: text layout in the bitmap fonts and `>S`/`>N` placeholders (`TextLayout`), menu and HUD texts from the text tables (`UiStrings`), the labels over the hogs and their health running down (`HogLabels`), menu screens (`Menu`), the menus before a match (`FrontEnd`), the player's keys (`KeyBindings`, chosen on CONTROLS and saved in `[Controls]`), the original weapon menu (`WeaponMenu`), the pause menu (`PauseMenu`), timed messages (`MessageBanner`), what the HUD shows (`Hud`), the original HUD's layout and moving parts read from the executable (`HudLayout`), the rifle sight's mask and crosshair (`RifleSight`), the radar's map picture, marks and tilted view (`Radar`), the text box that brings messages down (`TextBox`), the original list menu's, yes/no question's and volume panel's layout and animation (`OriginalMenu`, `OriginalDialog`, `OriginalVolume`) of the longer list (`OriginalSelectList`), of the level panel and team holders (`OriginalLevelPanel`) of CONTROLS and CREDITS (`OriginalOptionPages`) of the campaign's squad page (`OriginalSquad`) and of its career board (`OriginalCareer`), the loading and saving board (`OriginalSaveBoard`), typing names on the letter grid (`NameEntry`), the damage numbers (`FloatingNumbers`), the campaign pages (`CampaignMenu`, with PLAY TRAINING MISSION? before the Boot Camp), the campaign map before a mission (`CampaignMap`) and where the title screen's words ripple (`TitleScreen`). Unit tested. |
| `debug`   | done | The debug environment's logic (`openhogs --debug`), with no drawing code: defect notes and their Markdown files (`DefectNote`), the notes folder, the in-game list's data and the report (`NoteStore`), the F9 form (`NoteForm`), pause, slow motion and single steps (`TimeControl`), the free camera (`FreeCamera`), what is at the middle of the screen (`LookProbe`: the first collision box or ground on the line of sight, the tile's data) and the map list with its choices (`DebugLauncher`). See [debug-environment.md](debug-environment.md). Unit tested. |
| `render`  | done | OpenGL 3.3 renderers for maps, characters (and any textured model), effects and the 2D interface (`UiRenderer`: font text, panels, icons) (glad), the map's sky dome and distance fog (`Fog`), RAII GPU objects, free camera. No window code: the application creates the context. |
| `apps/common` | done | Shared by the applications: opening the game files (`--game` or configuration + packs), the SDL3/OpenGL window, PNG screenshots. |
| `apps/mapviewer` | done | `openhogs-mapviewer`: input, map switching, screenshots. |
| `apps/characterviewer` | done | `openhogs-characterviewer`: one animated hog, class/team/detail/animation switching, orbit camera. |
| `audio`   | done | Sound effects, speech and music: `SoundLibrary` loads and caches WAV/Ogg files and `.srl` banks through the VFS, `Mixer` mixes any number of sounds at any rate with per-category volumes (and the original's mono mode), `AudioDevice` (SDL3, built with the applications) feeds the mixer to the sound card. |
| `video`   | in progress | The game's cutscenes, Bink 1 videos: the container (`BinkFile`), pictures (`BinkVideoDecoder`, YUV planes to RGBA) and sound (`BinkAudioDecoder`, the RDFT variant), written from FFmpeg's decoder. No window or sound device. Unit tested. |
| `apps/soundtest` | done | `openhogs-soundtest`: plays or renders any sound of the game. |
| `game`    | in progress | Match state and rules, with no drawing, sound or window code. Done: `FixedTimestep` (simulation at 50 steps per second whatever the display rate), `TerrainHeightField`, `MapCollision` (terrain rules and the objects' collision boxes), `Pickups` (the maps' crates and what they hold), `Objectives` (the missions' jobs and the reward crates they drop), `Newspaper` (which front page follows a campaign victory), `Debrief` (the debriefing page's faces and badges), `Destructibles` (the health of buildings, vehicles and scenery), `Mounts` (the buildings and vehicles hogs get into: their weapons and rules), `GameVersion` (where the PC and PlayStation rules differ, also in how a match is drawn: fog, weather, skies, water), `ScreenWeather` (the PlayStation's snow and rain over the screen), `BattleAwards` (the battle results and special awards), `Training` (the Boot Camp's rules and tips), `Hog` and `spawnHogs`, `AnimationPlayer` and `IdleAnimator`, `HogMovement`, `TurnSystem`, `Weapons` (the weapon table and loadouts), `Combat` (damage, death, explosions, bullets), `Projectiles`, `World` (turn phases: playing, resolving the shot, match over; the airstrike's crosshair and airship), `ChaseCamera`, `FieldConditions` (multiplayer settings applied to the map's hogs), `ComputerPlayer` (the computer opponent: `ShotPlanner` weighs every weapon against every enemy with the real flight rules, then the turn is played through the same `PlayerInput` as a person's). `Ranks` and `Campaign` (missions, squad, points, losses, saving, putting the squad on a map). `Levels` (the numbered levels of the executable with their PC and PlayStation skies), `Cutscenes` (which videos play at start-up and between missions) and `MatchSounds` (which voice, music and background sound plays when). |
| `apps/game` | in progress | `openhogs`, the game: `Application` owns the window, the sound and the interface and switches between the menus and a match; `MenuModels` draws the 3D models over the menus (CAREER PATH's hog, the debriefing's medals); `CampaignSession` runs a campaign (pages, briefings, newspapers, the debriefing page, missions, the eight save slots); `Gamepads` reads game controllers; `KeyboardControls` turns the key bindings into SDL key codes; `Game` is one match; `OriginalHud` draws its HUD with the original instruments; `MatchAudio` plays its voices, music and background; `CutscenePlayer` plays the original's videos and `TitleScreen` shows the title screen after them; `FrontEndPictures` loads the front end's `.mgl` pictures, `MenuBackground` draws the original menu background and `OriginalMenuView` the original list menu; `DebugTools` adds the debug environment's tools to a match (free camera, overlays, cheats, animation player, defect notes) and `Application` shows its map list instead of the menus. Connects the `game`, `ui` and `debug` modules to the input, the renderers and the sound. |

## How files are found

No module opens game files directly. They ask the `VirtualFileSystem`
built by the `content` module:

The configuration itself is found by `content::locateConfig`: under the
current folder or next to the program, created from
`openhogs.default.ini` the first time (a released package ships only the
default, so unpacking a new release keeps the user's settings).

```
config/openhogs.ini ──► ContentConfig
content/packs/*     ──► discoverPacks ──► selectActivePacks ──► buildFileSystem ──► VirtualFileSystem
original game folder ───────────────────────────────────────────┘
```

This gives three guarantees:

1. The original installation is read-only for OpenHogs.
2. Any file can be replaced by a pack, and the replacement can be switched
   off from the config.
3. File names are case-insensitive and accept `\` or `/`, as in the original
   Windows game.

## Open decisions

Values and behaviours still to be compared with the original game are
collected in [open-decisions.md](open-decisions.md), to be settled in the
final refinement phase.

## The game loop

Outside a match, `openhogs` shows the menus (`ui::FrontEnd`) over the
original background picture, the short ones as the original's brass list
menu (`OriginalMenuView`); picking a level creates a `Game`, and leaving
the match destroys it. During a match it runs three things each frame, in
this order:

1. **Input**: the keys held down become a `game::MovementInput` for the
   active hog; other events change the camera, end the turn or open the
   pause menu (which stops the simulation). During a computer team's turn
   the input comes from `game::ComputerPlayer` instead, one decision per
   simulation step.
2. **Simulation**: `game::FixedTimestep` turns the real time since the
   last frame into a whole number of steps of 1/50 s; `World::update` runs
   once per step. The match therefore behaves the same at any frame rate,
   and a stall never makes it jump ahead.
   Each step returns its events (footsteps, shots, explosions, hogs hurt
   or killed, a new turn...), which the application turns into sounds.
3. **Drawing**: the map, each hog posed by its animation player (the
   active one with its weapon), the projectiles, then the effects
   (aiming line, tracers, shadows, explosion particles), and finally the HUD
   (`ui::describeTurn` drawn by `OriginalHud`: damage numbers, angle and
   power gauges, clock, the radar in the bottom-left corner, the text box
   at the top, the weapon menu) and the current message. While the player holds
   the rifle sight (`World::sightView`), the scene is seen from the gun's
   muzzle with a narrow view, the active hog is not drawn, and the HUD
   adds the sight's black mask and crosshair (`ui/RifleSight.h`). Drawing
   only reads the world.

In the debug environment (`--debug`) `DebugTools` sees each input event
first (its F keys, the note form's typing), turns the real time of a frame
into the match's time (pause, slow motion, single steps) before the fixed
steps, may replace the camera with its free camera and a hog's animation
with the animation player's, and draws its overlays and pages over the HUD.

The `game` module does not know about OpenGL, SDL or the sound card, which
is what makes its rules unit-testable.

## Original game layout (Steam / GOG release, v1.2b)

| Folder | Content | Language-dependent |
|--------|---------|--------------------|
| `Audio/`, `FESounds/` | sound effects (`.wav`, 16-bit mono 22 kHz) | no |
| `Chars/` | hogs, hats, weapons, sky models (`.mad`/`.mtd`) | no |
| `Language/Text/` | text tables (`.bin` + `.ofs`) | **yes** |
| `Language/Tims/` | briefing and debrief images | **yes** |
| `Language/Streams/` | FMV cut-scenes (`.bik`) | **yes** |
| `Maps/` | per map: `.pmg` terrain, `.pog` objects, `.ptg` textures, `.mad` models | no |
| `MUSIC/` | soundtrack (`.ogg`) | no |
| `Skys/` | sky domes | no |
| `Speech/Sku1/` | voice lines, one folder per character (`.wav`) | **yes** |

The language-dependent folders are exactly what a language pack replaces.
