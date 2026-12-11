# OpenHogs

[![Build and test](https://github.com/GianlucaLutero/OpenHogs/actions/workflows/build.yml/badge.svg?event=pull_request)](https://github.com/GianlucaLutero/OpenHogs/actions/workflows/build.yml)

**OpenHogs** is an open-source reimplementation of *Hogs of War*
(Infogrames / Gremlin, 2000), the turn-based artillery game with pigs in the
trenches of a World War I parody.

The goal is to play the original game natively on modern systems
(Windows 10/11 first, Linux later) with:

- **no compatibility hacks**: a new engine instead of the 2000 executable;
- **your own game files**: OpenHogs ships no original assets, it reads them
  from your Steam or GOG installation;
- **replaceable content**: language packs (e.g. Italian text and speech),
  music, sounds, textures and maps that you can **switch on and off** from a
  single config file, without ever modifying the original installation;
- **improvements** over the original, added as optional features.

> OpenHogs is a fan project, not affiliated with the rights holders of
> *Hogs of War*. You need a legal copy of the game to use it.

## Project status

OpenHogs is in early development. The game starts, loads a map and puts
the hogs on it; teams take turns, and the active hog runs, jumps, swims,
picks one of its weapons, aims and fires: fists and blades, pistols,
rifles and machine guns, grenades, mortars and bazookas, TNT and mines.
Hogs get hurt, thrown about and killed, and the last team standing wins.
A main menu, the original's brass machine with its dial and lamps, leads
to the level choice and the volume options, and the
match has the original's HUD and a pause menu, all in the game's own fonts and words
(so in Italian with the Italian pack). Any team can be played by the
computer, which picks its target and weapon, gets closer when it has to,
aims and fires like a player would. The one-player campaign takes a
squad of eight hogs through the 25 missions of Saustralasia, with the
game's briefings, promotions along four careers and automatic saving.
Besides that, the original data can be
extracted, every map explored in 3D, an Italian (or French, German,
Spanish) language pack built from your PlayStation disc, every sound,
voice and music track played, and the hogs watched in all their
animations.

| Block | Status | What it delivers |
|-------|--------|------------------|
| `project-foundation` | ✅ done | Build system, core library, content-pack system, unit tests |
| `asset-extractor`    | ✅ done | Reads archives, textures and text; `openhogs-extract` tool |
| `ci-build`           | ✅ done | Automatic build and tests on Windows and Linux |
| `map-viewer`         | ✅ done | Reads terrain, models and objects; `openhogs-mapviewer` 3D viewer |
| `italian-pack`       | ✅ done | Italian text, menus and briefings from the PlayStation disc; `openhogs-langpack`, `openhogs-text` |
| `audio`              | ✅ done | Plays effects, speech and music with separate volumes; `openhogs-soundtest` |
| `characters`         | ✅ done | Hog skeleton, 93 animations, models of every class and team; `openhogs-characterviewer` |
| `character-expressions` | ✅ done | Faces that follow what the hog is doing, blinking |
| `game-framework`     | ✅ done | The `openhogs` game: fixed-rate game loop, hogs placed on the map, chase camera, ambient sound |
| `hog-movement`       | ✅ done | Turns (time limit; the hog may move for the whole turn, as in the original), running, jumping, falling, swimming, collisions with the scenery, footsteps |
| `weapons`            | ✅ done | 20 weapons (melee, bullets, grenades, shells, TNT, mines), health, explosions, knockback, fall damage, death, victory |
| `menus-and-hud`      | ✅ done | Main menu, level choice, volume options, pause menu, HUD (team, class, health, weapon icon, time, movement, power), match messages; the game's bitmap fonts with accented letters |
| `ai`                 | ✅ done | Computer opponents: shot planning with the real flight rules, approach, aiming errors; ONE PLAYER skirmish against the computer, PLAYER/CPU choice per team in multiplayer |
| `campaign`           | ✅ done | The 25 missions in the original order with their maps, names and turn times; squad of eight, ranks and careers, promotion points, losses; briefings; mission results; saving |
| `local-multiplayer`  | ✅ done | Nation and PLAYER/CPU/OFF for every team, field conditions (hogs per team, turn time, health, sudden death), gamepads in menus and matches |
| `exe-analysis`       | ✅ done | The original executable studied with Ghidra: the exact level table (KEEP was missing, mission 1 is ESTU), skies and night sounds, the video schedule; `tools/ghidra` |
| `original-hud`       | ✅ done | The original's brass instruments: angle gauge with the weapon icon and aim arrow, power gauge sliding up when charging, clock with rolling digits and warning lamp; turn messages in team colours; damage numbers above hurt hogs |
| `original-audio`     | ✅ done | Sounds where the original plays them: hog voices (ready lines by health, battle cries, cries of pain) in each nation's accent, the sergeant's comments, the music of the CD tracks (menus, battle, the computer's nation tunes, victory), occasional distant battle noise instead of a loop |
| `cutscenes`          | ✅ done | The original's Bink videos with their sound, decoded by OpenHogs' own player: the start-up films and the films between the campaign's islands; any key skips |
| `mgl-pictures`       | ✅ done | The original's compressed `.mgl` pictures decoded: the menus over the game's own background; translated title screens, newspapers and headlines in the language pack |
| `original-menus`     | ✅ done | The original's brass list menu (main menu, ONE PLAYER, ARE YOU SURE?) read from the executable: panel, bars, lamps, dial, racks, its spring animations and its font |
| `hog-handling`       | ✅ done | Weapons held as in the original (in the hand, aiming pose following the angle, taken out standing and put away moving, the right model for each weapon); the play area's limits, higher steps, no jumping off walls; swimming that hurts all but Commandos and Heroes, drowning, swimming back to the shore |
| `original-screens`   | ✅ done | The original's yes/no question (REALLY QUIT APP?): the plate, the box that unfolds with its YES and NO windows and dial; the list of the original's screens read from the executable |
| `original-screens-2` | ✅ done | OPTIONS as the original (AUDIO, CONTROLS, CREDITS) and its VOLUME CONTROL: the list rises, the volume panel comes up with its MASTER and SFX knobs, MODE (mono mixes both channels) and VOICES on/off |
| `original-screens-3` | ✅ done | The original's longer list for SELECT TEAM: the monitor showing the teams, the selector bar with its turning knob and lamp, the name plate with the title |
| `original-screens-4` | ✅ done | The rest of the original front end: the level panel (SELECT LEVEL) with FIELD CONDITIONS on its monitor, MULTI-PLAYER with the team holders (joypad or chip), CONTROLS on the turning board, the original's CREDITS rolling up |
| `original-campaign-screens` | ✅ done | The campaign's squad page as the original (two boards of portraits, selectors, START MISSION / BACK panels, monitor), a hog's page rising over it, SWAP POSITION on the squad, the results written over the background |
| `original-campaign-screens-2` | ✅ done | PROMOTE and CAREER PATH on the original's information board, with its hanging bar and the careers' blinking icons |
| `mission-scripts`    | ✅ done (part 1) | Crates: health, weapons for the team's stock and promotion points, read from the maps' script parameters through the executable's item table; picked up by walking into them |
| `mission-objectives` | ✅ done | Mission objectives from the maps' script types: reaching a target cell or killing a marked enemy drops a reward crate or a promotion point (or costs points), group objectives pay for the last of the group, with the sergeant's comment |
| `destructible-objects` | ✅ done | Buildings, vehicles and scenery (houses, walls, bridges, trees...) have the executable's health and are destroyed by explosions and bullets; their box goes, hogs on top fall, and objectives on them pay their reward |
| `medals`             | ✅ done | The campaign's medals as the executable counts them (survival, special medals per mission, island bonus after every fifth mission) and the BATTLE RESULTS page after a skirmish, with the special awards (THE ANNIHLATOR!!! ... PIG OF THE BATTLE) |
| `boot-camp`          | ✅ done | The Boot Camp opens the campaign: training mode on CAMP (weapons only from crates, never running out), the chain of hidden crates and dummies revealed group by group, and the instructor's tips with his voice |
| `weapons-complete`   | ✅ done (parts 1–3) | Part 1 (done): cattle prod, super shotgun, roller and shrapnel grenades, airburst and super airburst, anti-personnel mine, super TNT, suicide, healing hands, self heal, skip turn and surrender. Part 2: flame thrower (sweeping burst), medicine dart and ball, tranquiliser, poison, freeze and madness gas with lasting effects, pick pocket, hide, shockwave; healing cures; the campaign ranks' loadouts with a number of uses per mission, as on the Hogs of War Wiki. Part 3: guided missile (steered in flight) and homing missile, the six shells (long range, mine, gas, fire rain, 1000 lbs, shock), confusion gas, jetpack, special ops, airstrike and fire-rain airstrike on a spot chosen with the power |
| `rifle-sight`        | ✅ done | The original's rifle sight: hold `V` (or the right mouse button) with a gun to aim in first person along the barrel, inside the black mask with the round hole and the crosshair (from the executable's `hole` model and `croshair.tim`); no movement allowance any more: as in the original, the hog may move until its turn ends |
| `weapons-complete`   | ✅ done (part 4) | Buildings and vehicles: get into artillery guns, pillboxes, shelters and tents (medic and mash tents heal), tanks and troop carriers with VEHICLE/BUILDING INOUT; the object takes the harm and throws the hog out hurt when destroyed; inside, its own weapons (shells, heavy machine gun and flame thrower, bazooka and airburst) whose shots stay with it; tanks and carriers drive. SKIP TURN always last in the list; MAP VIEW and BINOCULARS |
| `version-variants`   | ✅ done | The PC's or the PlayStation's rules (`[Game] Version`, `--rules`): computer hogs that walk, looping turn tunes and the PlayStation's hard mode (the campaign again with every enemy one rank higher, ending with FMV 09); the campaign's enemies now have the ranks their maps give them, with the Legend as the rank after Hero |
| fidelity blocks      | ✅ done | the PC and PlayStation differences OpenHogs knows are in `version-variants`; what is left is in `docs/open-decisions.md` |
| `release`            | ✅ done | Packaged builds for Windows and Linux: install rules and CPack archives, a release workflow on version tags, `config/openhogs.ini` found next to the programs and created from the default on the first run, `--version`, `CHANGELOG.md` |
| refinement: `controls` | ✅ done | Keys changed on the CONTROLS screen as in the original (the row blinks until a key is pressed) and saved in `[Controls]`; the camera stays behind the hog; through the rifle sight the mouse turns the hog and aims; volumes changed in VOLUME CONTROL are saved |
| refinement: `match-rules` | ✅ done | The PlayStation's label over the hog in play (name or rank, heart and health) instead of health bars; DEATHMATCH LIMIT and SELECT PIG in FIELD CONDITIONS; one nation per team; the PlayStation rules by default; the executable's slip in the battle awards; swimming and the jetpack as the Hogs of War Wiki describes them (drowned hogs explode; the jetpack is dropped with fire and explodes where it lands) |
| refinement: `original-hud-2` | ✅ done | The original's weapon menu (brass panel with four tabs, icons, uses left, selection frame); the angle gauge's limit mark for the mortar and the guided missile; TNT and mines as the wiki describes them, used by the computer too. The radar in the bottom-left corner (the map tilted and turned with the camera, hogs and crates marked) and the text box that brings crate messages, Boot Camp instructions and the teams' strength down from the top |
| refinement: `effects` | ✅ done | Deaths as the original (17 dying animations, the hog blows up and leaves its boots); crates come down by parachute; crates, explosive drums and animals can be destroyed, drums blow up two seconds after catching fire; scenery holds out longer below two thirds; a hog on a destroyed object takes the rest of the blow. Part 2: the original's effect pictures for fire, smoke, earth, foam, scorch marks and hog shadows |
| refinement: `screens` | ✅ done | Part 1 (done): level names from the game text; the sergeant's extra comments and objective reminders; the newspaper after every won campaign mission and the debriefing page with the squad's faces, badges and medals. Part 2 (done): the original's eight save slots on its loading and saving board (LOAD GAME, SAVE TEAM), naming the team and renaming hogs on the letter grid, the sergeant's hint to promote. Part 3 (done): the list menu's leaving animation, the machines' steam and sounds (dial, cog), the hog in 3D on CAREER PATH's pedestal and the debriefing's medals in 3D |
| video analysis: `video-index` | ✅ done | Phase 5 starts: an index of a full playthrough of the original (the Italian PlayStation release, 20 videos), mission by mission with its briefing, title card, end, newspaper and films, and two browser scripts to skim YouTube videos and read their frames (`tools/video`); see `docs/video/index.md` |
| video analysis: `video-campaign` | ✅ done | Part 1 (done): the campaign map before every mission, as the original: the territories in the colours of the nations holding them, the island growing out of its territory, flags on its missions and arrows on the next; each mission is fought against the nation holding its territory, shared out at random when a campaign starts (Team Lard holds the last), and won territories turn to the player's colour. Part 2 (done): every campaign mission but the Boot Camp opens as the original, the squads coming down by parachute under the mission's title, the camera looking up at the first hog, the first turn once all have landed (Enter skips it). Part 3 (done): every mission compared with the footage (enemies, crates and objectives agree with the maps' data); each level now has the PC original's look: its sky dome, its fog and its textures recoloured as the level's record says (sunsets redder, the night map blue) |
| video analysis: `video-ui` | ✅ done | Part 1 (done): the labels over the hogs as the PC executable draws them and the footage shows: every hog on the screen, name and rank in turn, heart and health, in its nation's colour and the original's narrow letters, fading in while the camera stands still, moved beside its hog with an arrow when labels would overlap; match messages in the original's tall letters. Part 2 (done): the pause menu on the original's framed panel with the volume bars and the speech switch, the instruments sliding along the executable's curve, the loading bar under the briefing |
| video analysis: `video-physics` | ✅ done | What the footage and the executable say about movement (docs/video/physics.md): the executable moves hogs by the control's amount and only steps the animations from it; hurt hogs run with the wounded cycles (25 health or less, 10 or less); jump recovery and the rigid-body landing noted; running, turning and jumping could not be measured frame by frame from the footage |
| video analysis: `video-weapons` | ✅ done | What the footage, the manual and the executable say about weapons (docs/video/weapons.md): airstrikes and special ops choose their spot with a crosshair on a view high over the map, the airship (AIRSHIP1) comes in along a way the player turns and drops its bombs along its course; hogs inside buildings and vehicles are labelled with the object's name and health; a hurt hog's label runs its health down |
| `pal-dubbing` | ✅ done | The PlayStation's XA speech decoded (`formats::XaAudio`) and mapped line by line onto the PC's speech files; `openhogs-langpack` puts the dubbed voices of a localised PAL disc (SLES-02766 to 02769) in the language pack (found and checked on the European disc; not yet tried on a localised one). A localised PC CD (`.bin`, `.iso`, `.mdf`) gives its text, pictures, films and dubbed speech directly: tried on the Italian PC release |
| phase 7: `debug-environment` | ✅ done | The debug environment (`openhogs --debug`, [docs/debug-environment.md](docs/debug-environment.md)): every map in one list with quick choices (free match or its campaign mission, who the computer plays, PC/PS1 rules, hogs per team); in the match a free camera, overlays (collision boxes, object numbers, the object or tile at the middle of the screen, crates and objectives, hogs' state), pause, slow motion and single steps, cheats (infinite health and ammo, all weapons, health, teleport, crates, win or lose now, the computer taking over a team), an animation player for the 93 animations, and defect notes written in the game with F9 (category, severity, text, screenshot and the game's context) in `debug/notes/`, with an in-game list and a report (`--debug-report`) |
| phase 7: `map-audit` | ✅ done | How the maps are built, checked against the PC renderer (`_d3d.dll`): terrain tiles turned the way the original turns them (the jagged borders between textures are gone), water as the original draws it (water colours in the textures' palettes, open water left as holes over one flat, see-through water surface at the map's lowest height), map models with their X and Z axes swapped (bridge ramps join their bridges, windmill sails sit on their walls, models no longer mirrored); `openhogs-mapaudit` reports every map's floating, sunk, missing and tilted objects, broken models and terrain, with a gallery of fixed views |
| phase 7: `ps1-reference` | ✅ done | The PlayStation version as a reference ([docs/formats/executable-ps1.md](docs/formats/executable-ps1.md)): its packed code unpacked for Ghidra, 119 functions paired with the PC's, the data tables compared (same damage, radii, missions and turn times; shorter fuses; other skies on five levels; shared weapon models), both clocks in hundredths of a second, and a probe that drives PCSX-Redux from text files (pad, RAM dumps, screenshots, save states, memory logs); `tools/ps1` |
| phase 7: `ps1-graphics` | ✅ done | Matches drawn as the PlayStation draws them, with the PlayStation rules: no distance fog (its code never sets the far colour), its snow and rain over the screen (128 particles with the speeds read from the running game; the PC draws none), its skies on the five toy and space levels, its deep blue water; the level table's lights turned out to be read by neither version ([docs/formats/executable-ps1.md](docs/formats/executable-ps1.md)) |
| phase 7: `ps1-hud-screens` | ✅ done | The PlayStation's HUD compared in the emulator: the same instruments as the PC, but no team strength tube at the start of a round and a greyed VIBRATION line in the pause menu, both followed with the PlayStation rules; its weapon menu, pause camera and pad layout recorded ([docs/formats/executable-ps1.md](docs/formats/executable-ps1.md)). The front end: the original title screen after the start-up films (the PC's pictures, `FUN_0045cfd0`) and PLAY TRAINING MISSION? before the Boot Camp, whose NO goes straight to mission 1, as both versions do; the PlayStation's other front-end differences recorded and the PC's menus kept (decisions 195–197) |
| phase 7: `ps1-animations` | 🔍 in review (part 2: idle and camera) | How hogs move, read in the PlayStation's code and logged in the emulator (the PC's code is the same): running at 64 × the rank's speed / 16 units a tick (1,300 units/s for a grunt, slower when hurt), walking back at half that, swimming at 16 a tick, turning that speeds up to 70°/s, the movement cycles stepped by the distance covered, and the original's jumps (a crouch before a standing jump, the measured heights and lengths). Part 2: waiting hogs pick their idle animation by the executable's rule (panting when tired or badly hurt, sneezing under gas, officers posing, shivering on cold levels), and with the PlayStation rules the camera stands where the emulator shows it (farther back and higher, trailing a running hog) |

## Requirements

- A copy of **Hogs of War** from Steam or GOG (or a retail CD installation).
- Optional, for the Italian language: your own **European PlayStation disc**
  (SLES-01041) as a disc image (`.bin` or `.iso`).
- To build from source:
  - CMake 3.24 or newer
  - A C++20 compiler: Visual Studio 2022 or newer (Windows), GCC 12+ or Clang 15+
  - Git and an internet connection on first configure (CMake downloads
    SDL3, GLM and the test framework)
  - Linux only: the X11/Wayland development packages needed by SDL3, e.g. on
    Ubuntu/Debian:
    `sudo apt install libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxtst-dev libxfixes-dev libxkbcommon-dev libwayland-dev libegl-dev libgl-dev`
- To run the map viewer: a graphics card with OpenGL 3.3 (any GPU from the
  last 15 years).

## Installation

### From a release (Windows or Linux)

1. Download the archive for your system from the
   [Releases page](https://github.com/GianlucaLutero/OpenHogs/releases):
   `OpenHogs-<version>-windows-x64.zip` or
   `OpenHogs-<version>-linux-x86_64.tar.gz`.
2. Unpack it anywhere (not inside the game's folder). It contains the
   game `openhogs`, the viewers and tools, `config/`, `content/`, the
   documentation and the licences; nothing of the original game.
3. Start `openhogs` (double-click `openhogs.exe` on Windows). The first
   time it creates `config/openhogs.ini` from `openhogs.default.ini`,
   which points at the usual Steam folder. If your game is elsewhere (GOG,
   another drive), edit `Directory` in `config/openhogs.ini` (see
   *Configure* below) and start it again.

Your settings (`config/openhogs.ini`) and campaign (`saves/`) stay in that
folder; a newer release can be unpacked over it without losing them.

### From source

#### 1. Get the source

```sh
git clone https://github.com/GianlucaLutero/OpenHogs.git
cd OpenHogs
```

#### 2. Build

**Windows (Visual Studio 2022 or newer)**: open the folder with *File → Open → Folder*
and Visual Studio configures CMake automatically. Or, from a command
prompt (the Visual Studio generator finds the compiler by itself):

```sh
cmake -S . -B build
cmake --build build --config Release
```

If CMake answers *"CMake 3.24 or higher is required"*, an older CMake
installed by some other program comes first in your `PATH`. Visual Studio
ships a recent CMake: open the **Developer PowerShell for VS 2022** from the
Start menu and run the commands there, or call Visual Studio's CMake
directly from any PowerShell:

```powershell
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
$cmake = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
& $cmake -S . -B build
& $cmake --build build --config Release
```

**Linux**

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The first build takes a few minutes because SDL3 is compiled from source.
To build only the command-line tools, without SDL3 and the viewer, add
`-DOPENHOGS_BUILD_VIEWER=OFF` to the first command.

#### 3. Run the tests (optional)

```sh
ctest --test-dir build --output-on-failure -C Release
```

Every pull request is also built and tested automatically on
Windows (Visual Studio), with warnings in OpenHogs code treated as errors
(the Linux jobs with GCC and Clang are temporarily switched off). See `.github/workflows/build.yml`.

#### 4. Package (optional)

```sh
cmake --install build --config Release --prefix OpenHogs   # the release folder
cd build && cpack -C Release                               # the .zip / .tar.gz
```

Pushing a version tag (`git tag v0.1.0 && git push origin v0.1.0`) makes
GitHub build, test and package OpenHogs for Windows and Linux and publish
the archives as a release (`.github/workflows/release.yml`); the version
is the one in `CMakeLists.txt`, the notes are `CHANGELOG.md`.

### Configure

`config/openhogs.ini` holds your settings. The programs look for it in
`config/` under the current folder and, failing that, next to
themselves; the first time, they create it from
`config/openhogs.default.ini` (or copy that file yourself). Set the folder
of your installation:

```ini
[Game]
Directory = C:\Program Files (x86)\Steam\steamapps\common\HogsofWar
; ps1 (default) or pc: whose rules to follow where the releases differ
Version = ps1
```

With `Version = ps1` (the default) the computer's hogs walk to better
places before they shoot, the computer's turn tune loops, and winning
the campaign starts the PlayStation's hard mode: the campaign again from
mission 1 with the same squad and every enemy one rank higher. The match
is drawn as on the PlayStation too: no distance fog, snow or rain falling
over the screen on cold and stormy maps, the PlayStation's skies and its
deep blue water, and without the PC's team strength tube; its pause menu has
the PlayStation's (greyed) VIBRATION line. With `Version = pc` the computer's hogs never walk and
the match has the PC's fog, skies and water, as in the PC release.

## Usage

### Starting the game

`openhogs` is the game itself. Like the original it first plays the
start-up films (the Infogrames and Sheffield House logos, then the
introduction); any key, button or click skips them, and `--no-intro`
leaves them out. Then comes the original's **title screen**, the helmet
with "press any key" rippling under it, until a key, button or click. In
the campaign, the films between the islands play after the mission that
conquers one. Then the **main menu**:

- **ONE PLAYER** → **NEW GAME** → **SELECT TEAM**: start the campaign for
  one of the six nations and name your team (see below); **LOAD GAME**
  opens the board with the eight saves;
  **DEATH MATCH** → pick a map: you play the team that starts, the
  computer plays all the others;
- **MULTI-PLAYER** → pick a map → **PLAYERS**: two rows per team of the
  map: its nation (each team a different one), and who plays it,
  *PLAYER* (a person at this PC), *CPU* (the computer) or *OFF* (left
  out), changed with left/right; at least two teams must play.
  **FIELD CONDITIONS** sets, in the original's order, the number of hogs
  per team, the turn time (10–99 s), the deathmatch limit (killed hogs
  come back and the first team to that many points wins: 2 for a kill,
  -1 for a loss), starting health (normal, half, double), sudden death
  (every hog left with one point of health when round 10, 20 or 30
  begins) and SELECT PIG (each turn starts with up to 10 seconds to
  choose the hog, the clock waiting). Then **START GAME**;
- **OPTIONS** → **AUDIO**: the original's VOLUME CONTROL (mode, master,
  effects, voices on or off), saved in `config/openhogs.ini`;
- **OPTIONS** → **CONTROLS**: the keys of a match. Pick a row, then press
  the key it should have (the row blinks meanwhile; `Esc` leaves it as it
  was). A key taken from another control swaps with it. The choice is
  saved in `config/openhogs.ini`;
- **QUIT APPLICATION** asks for confirmation.

In the menus the arrow keys (or `W` `A` `S` `D`) move and change the
sliders and choices, `Enter` picks and `Esc` goes back.

In a match the hogs stand where the map places them, each in its team's
uniform, and the teams take turns: each turn one hog moves, then fires one
of its weapons. The turn ends when the shot is over (or when time runs
out, or when you press Enter); the match ends when only one team has hogs
left, and `Enter` then goes back to the menu, through the **BATTLE
RESULTS** page with the scores and the special award.

**The campaign.** It opens with the **Boot Camp**: one hog without
weapons follows the coloured paths, picks up crates and destroys the
dummies, as the instructor says; each group of dummies reveals the next
crates, and the training is over when every crate is taken. Your squad
has eight hogs; the five marked `*` on the
squad page go on the next mission (three in mission 1), the others wait
in reserve. Pick a hog to **PROMOTE** it (a grunt first chooses one of
four careers: heavy weapons, medic, espionage, engineer; every career
leads to Commando and Hero), to **SWAP POSITION** with another or to
**RENAME** it. Names are typed on the keyboard (or picked on the letter
grid; Backspace removes a letter, Enter or END finishes). A
mission earns one promotion point, one more if nobody died, one for each
promotion point picked up, five more after missions 5, 10, 15, 20 and 25; a promotion costs its rank's level (1 to 5). Losing
three hogs in a mission costs the first to die for good (four cost two),
losing all of them fails the mission. **START MISSION** shows the game's
briefing (Enter to go, Esc to go back), then the battle: defeat the enemy
to complete it. After a victory the nation's newspaper reports it (any
key puts it down); the debriefing page shows the squad's faces and the
mission's medals: **Space** continues, or retries after a defeat, when
**Esc** goes back to the squad. **SAVE TEAM** on the squad page saves the
campaign in one of eight slots (`saves/army1.ini` ... `army8.ini`); a new
campaign takes the first free slot once its team is named, and is saved
to its slot after every change.

Teams played by people share the keyboard (hot seat). During a computer
team's turn ("THE ENEMY RETALIATES...") the hog keys do nothing; watch it
think, turn, pick a weapon, aim and fire. The HUD is the original's: the
angle gauge (top right) shows the selected weapon and, with its arrow, how
high the hog aims; the power gauge rises at the bottom while a grenade,
shell or rocket is charged; the clock (bottom right) counts the seconds
left and its lamp turns amber, then red, as time runs out. "GET READY
..." announces each turn in the team's colour and "VICTORY TO ...!!" the
winner. Over the hog in play, as on the PlayStation, its name (or rank,
in turn with its name) and its health after a heart; damage numbers rise
above hurt hogs. As in the original, each hog speaks in its nation's accent when its
turn starts, when it attacks and when it is hurt, the sergeant comments
on the players' shots, and the computer's turns come with its nation's
tune. All
texts come from the game's own tables, so with the Italian pack they are
in Italian.

`--map` skips the menus and starts a match on that map directly:

```sh
# Windows
build\bin\Release\openhogs.exe --map ESTU

# Linux
./build/bin/openhogs --map ESTU
```

| Option | Effect |
|--------|--------|
| `--map <name>` | skip the menus and play this map; `--list-maps` prints the maps |
| `--hog <n>` | hog to start on (1 = the first hog of the map) |
| `--arrival <title>` | with `--map`: open the match as a campaign mission does, the squads coming down by parachute under `<title>` (Enter skips) |
| `--computer others` / `--computer all` / `--computer none` | with `--map`: the computer plays every team but the first, every team (to watch a match) or none |
| `--debug` | the debug environment: a list of every map instead of the menus and the debug tools in the match; with `--map` or `--mission <n>` straight to a map or campaign mission; `--debug-report` gathers the notes (see *Testing every map* below) |
| `--no-sound` | play without sound |
| `--rules pc` / `--rules ps1` | the PC's or the PlayStation's rules for this run (instead of `[Game] Version`) |
| `--screenshot <file>` | save the match (or, without `--map`, the menu) as an image and exit; `--seconds <s>` lets it run for a while first, `--auto-walk` makes the active hog run meanwhile, `--weapon <n>` and `--fire-at <s>` make it pick its n-th weapon and fire, `--pause` shows the pause menu, `--title` the title screen, `--menu-keys down,enter` presses menu keys first, `--debug-keys F3,F1` presses keys in a debug match first |
| `--game <folder>` / `--config <file>` / `--size <W>x<H>` | as for the other programs |

The keys below are the defaults; OPTIONS → CONTROLS changes them.

| Key | Action |
|-----|--------|
| `W` / `↑` | run forward |
| `S` / `↓` | walk backwards |
| `A` / `←`, `D` / `→` | turn left / right |
| `Space` | jump: a hop forward after a crouch; with `W` a running jump, with `S` a jump backwards |
| `C` | the weapon menu: arrows or `W`/`S`/`A`/`D` choose, fire, `Enter` or `Space` pick, `C` or `Esc` close |
| `Q` / `E` | previous / next weapon |
| `R` / `F` | aim up / down (the white dots show where the shot goes) |
| `V` or right mouse button (held) | look through the rifle sight, with a gun: first-person view along the barrel, crosshair in the middle; turn and aim (the mouse does both too), then fire |
| `Left Ctrl` or `X` | fire; for grenades, mortars and bazookas hold it to throw further and release to fire; for special ops and airstrikes it opens a view high over the map: `W`/`S`/`A`/`D` move the crosshair, `R`/`F` turn the way the airship comes in (the trail of dots), fire again to confirm |
| while a guided missile flies | `A`/`D` steer it left/right, `R`/`F` up/down |
| with the jetpack on | it flies along the aim it took off with; `A`/`D` steer; fire again to let go of it (it falls away and explodes where it lands) and come down by parachute; the turn goes on |
| next to a building or vehicle | VEHICLE INOUT / BUILDING INOUT appear at the end of the weapon list: fire to get in (and again to get out); inside a tank or carrier, `W`/`S`/`A`/`D` drive |
| `Tab` / `Shift+Tab` | another hog of the same team (only before moving) |
| `Enter` | end the turn (after the match: back to the menu) |
| mouse wheel | camera nearer or farther (it always stays behind the hog) |
| `P`, and always `Esc` | pause menu: CONTINUE, the volumes (left/right), SPEECH ON/OFF, or ABORT SKIRMISH (ABORT MISSION in the campaign; asks for confirmation) |
| `F12` | save a screenshot (`openhogs-<MAP>.png`) |

**Gamepads** (any controller SDL knows, with Xbox button names) work in
the menus and in matches alongside the keyboard. The players share the
PC: whoever's turn it is plays with the keyboard or any pad.

| Pad | Menus | Match |
|-----|-------|-------|
| D-pad / left stick | move, change | run, walk back, turn |
| A | pick | jump |
| B | back | – |
| X or right trigger | – | fire (hold to throw further) |
| right stick | – | up/down aim |
| left trigger | – | look through the rifle sight (held) |
| LB / RB | – | previous / next weapon |
| Y | – | end the turn |
| Back | – | another hog (before moving) |
| Start | pick | pause menu |

Without the menus' choices, teams wear the nations' uniforms in a fixed
order (team 1 British, team 2 American, team 3 French...).
A turn lasts 60 seconds and allows about 7 seconds of running. These values,
and the other choices still to be compared with the original game, are
listed in [`docs/open-decisions.md`](docs/open-decisions.md).
The weapons, their names, models and sounds are described in
[`docs/formats/weapons.md`](docs/formats/weapons.md), the fonts and menu
pictures in [`docs/formats/fonts.md`](docs/formats/fonts.md) and
[`docs/formats/mgl.md`](docs/formats/mgl.md), the menus' layout and animation in
[`docs/formats/front-end.md`](docs/formats/front-end.md), the campaign
in [`docs/formats/campaign.md`](docs/formats/campaign.md), the effects (particles,
explosions, shadows) in [`docs/formats/effects.md`](docs/formats/effects.md).

### Extracting the game data

`openhogs-extract` unpacks the original data into ordinary files you can
open with any image viewer or text editor. Your installation is only read,
never modified.

```sh
# Windows (the executable is in build\bin\Release or build\bin)
openhogs-extract "C:\Program Files (x86)\Steam\steamapps\common\HogsofWar" extracted

# Linux
./build/bin/openhogs-extract ~/Games/HogsofWar extracted
```

Result (all names lower case):

| Original | Extracted |
|----------|-----------|
| `Maps/CAMP.MAD` (archive) | folder `maps/camp.mad/` with every file inside |
| `.TIM` textures | `.png` images next to the original |
| `Language/Text/gtext.ofs` + `.bin` | `language/text/gtext.txt`, one `[index] TEXT` line per string |

On the Steam release this produces about 17,800 files and 9,300 PNG
textures (around 130 MB). A summary is printed at the end; the only
expected warning is `chars/mcap.mad: not a package archive` (that file
holds animation data, not an archive).

To look inside a single archive without extracting:

```sh
openhogs-extract --list "C:\...\HogsofWar\Chars\WEAPONS.MTD"
```

Do not share the extracted files: they are copyrighted game data.

### Italian language (from your PlayStation disc)

The PC release is English only. The European PlayStation release
(SLES-01041) has the game in English, French, German, **Italian** and
Spanish text, with English voices. `openhogs-langpack` takes the
translated text, mission briefings, title screens, newspapers and
headlines from **your own** disc image and
builds a content pack in the PC layout. The disc and the PC installation
are only read.

The localised PAL releases (SLES-02766 French, 02767 German, 02768
Spanish, 02769 Italian) are **dubbed**: from such a disc the builder also takes every spoken line and
writes it under the PC's own file name, so the hogs, the sergeant and the
Boot Camp's instructor speak the dub. Speech needs the raw `.bin` image (an
`.iso` cannot hold the PlayStation's XA audio). `--speech yes` takes the
voices from any disc (the European one has the PC's English voices),
`--speech no` none.

A **localised PC CD** works too, and is the simplest source: the Italian PC
release has the whole game in Italian, voices and films included, in the
PC's own layout. Give its image (`.bin`, `.iso` or Alcohol 120% `.mdf`) to
`--disc`: every file of `Language/` and `Speech/` that differs from your
installation goes into the pack, and the report reads
`From the PC CD: 4 text files, 77 pictures, 9 films, 1823 speech lines`.

1. **Make an image of your disc** with any CD dumping tool. Only the first
   track (the data track, the largest `.bin` file) is needed; a plain
   `.iso` works too. Keep it outside the repository or in a folder named
   `HogsOfWar/`, which git ignores.

2. **Build the pack** from the OpenHogs folder:

   ```sh
   # Windows
   build\bin\Release\openhogs-langpack.exe --disc "D:\HogsOfWar\Hogs of War (Europe) (Track 1).bin" --game "C:\Program Files (x86)\Steam\steamapps\common\HogsofWar"

   # Linux
   ./build/bin/openhogs-langpack --disc ~/HogsOfWar/track1.bin --game ~/Games/HogsofWar
   ```

   This creates `content/packs/lang-it/` and prints a report:

   ```
   Game text: 258 of 272 strings from the disc, 14 from the overrides, 0 left in English
   Menu text: 751 of 786 strings from the disc, 13 from the overrides, 22 left in English
   Speech lines: 0
   Briefings: 31
   Title screens, newspapers and headlines: 35
   ```

   (from a dubbed disc, up to `Speech lines: 1823`)

   Strings the PlayStation version does not have (e.g. tutorial hints that
   name PC keys instead of pad buttons) come from
   [`content/translations/it.ini`](content/translations/it.ini), written for
   OpenHogs. What stays in English is mostly people's names in the credits.
   Use `--language fr`, `de` or `es` for the other languages (they have no
   hand-written overrides yet).

3. **Select it** in `config/openhogs.ini`:

   ```ini
   [Content]
   Language = it
   ```

   Set `Language = en` to go back to English at any time.

The pack is used by every OpenHogs program that reads game files; the
menus and briefing screens that show it are part of the next blocks. To
read or edit the text, convert a table with `openhogs-text`:

```sh
openhogs-text export content/packs/lang-it/data/Language/Text/gtext gtext-it.txt
openhogs-text import gtext-it.txt content/packs/lang-it/data/Language/Text/gtext
```

The listing has one `[index] TEXT` line per string, in UTF-8 with accented
capitals (À, È, Ì…). **Do not share the generated pack**: it contains data
from your disc. Improvements to `content/translations/it.ini` are welcome,
since that file is original text.

Not converted yet: newspapers, cards and title screens (their `.MGL`
picture format is still unknown, see
[`docs/formats/psx-disc.md`](docs/formats/psx-disc.md)).

### Testing every map (debug environment)

`openhogs --debug` opens a list of every map instead of the menus; pick one,
choose a free match or its campaign mission, who the computer plays and the
rules, and START. In the match the F keys add the debug tools:

| Key | |
|-----|--|
| F1 | debug menu (overlays one by one, cheats, animation player, notes, report) |
| F2 | free camera (WASD, Q/E, Shift, arrows or right mouse) |
| F3 | overlays: collision boxes, object numbers, what is at the middle of the screen, crates and objectives, hogs' state |
| F5 / F6 / F7 | pause / one step / speed x1, x1/2, x1/4 |
| F8 | teleport the hog to the point looked at |
| F9 | **write a defect note**: category, severity and a line of text; the screenshot, the map, the camera, the hog and the object or tile looked at are saved with it |
| F10 | notes list: Enter flies there, R marks resolved |
| F11 | next animation on the hog in play |

The notes go to `debug/notes/` next to the `config/` folder (never committed:
the screenshots show the game's graphics), one Markdown file per day and map;
`openhogs --debug-report` gathers them into `debug/notes/report.md`. Also
`openhogs --debug --map KEEP` or `--debug --mission 7` to go straight to a
map. Everything is described in
[docs/debug-environment.md](docs/debug-environment.md).

### Exploring the maps in 3D

`openhogs-mapviewer` shows any map of the game: terrain, textures, water,
trees, buildings and the other objects, plus yellow markers on the hogs'
start positions. Run it from the OpenHogs folder after the configuration step:

```sh
# Windows
build\bin\Release\openhogs-mapviewer.exe CAMP

# Linux
./build/bin/openhogs-mapviewer CAMP
```

Without a map name the first map is opened. Useful options:

| Option | Effect |
|--------|--------|
| `--list` | print the names of all maps (about 70) |
| `--game <folder>` | read this game folder directly, ignoring `config/openhogs.ini` and content packs |
| `--config <file>` | use another configuration file |
| `--size 1920x1080` | window size |
| `--screenshot camp.png` | save the map as an image and exit, without opening a window |
| `--camera x,y,z,yaw,pitch` | start from a given view (the viewer prints the current one when a map loads) |

Controls:

| Key | Action |
|-----|--------|
| `W` `A` `S` `D` | move forward, left, back, right |
| `Q` / `E` | move down / up |
| `Shift` | move faster |
| right mouse button + drag, or arrow keys | look around |
| `Page Up` / `Page Down` | previous / next map |
| `O` | show / hide objects |
| `M` | show / hide the start-position markers |
| `F` | view the whole map again |
| `F12` | save a screenshot (`openhogs-<MAP>.png`) |
| `Esc` | quit |

Because the viewer reads files through the content system, a texture or
map pack enabled in `config/openhogs.ini` shows up in the viewer too.

### Checking how the maps are built

`openhogs-mapaudit` checks every map (or the ones named) and writes a report
per map in `debug/mapaudit/` (outside git) plus a `summary.md`: objects whose
model is missing, objects floating with nothing holding them up or sunk into
the ground, objects outside the map or tilted, models with broken triangles
or texture coordinates, and the terrain's orientations, water and walls.
`--gallery` also saves five views of each map (from above and from the four
sides, with the level's sky and no fog), the same every time, to compare before
and after a change.

```sh
./build/bin/openhogs-mapaudit                  # every map
./build/bin/openhogs-mapaudit --gallery KEEP   # one map, with its pictures
```

### Studying the PlayStation version

To compare OpenHogs with the PlayStation release, `tools/ps1` unpacks the
code of **your own** European disc for Ghidra, pairs it with the PC's,
compares their data tables and drives the PCSX-Redux emulator from text
files (pad presses, RAM dumps, screenshots, save states). Steps in
[`tools/ps1/README.md`](tools/ps1/README.md), findings in
[`docs/formats/executable-ps1.md`](docs/formats/executable-ps1.md).

```sh
python3 tools/ps1/extract_modules.py "Hogs of War (Europe) (Track 1).bin" /tmp/ps1
python3 tools/ps1/compare_tables.py warhogs_.exe /tmp/ps1/game_image.bin
```

### Watching the hogs

`openhogs-characterviewer` shows one hog, animated, on a ground grid: any
class, team uniform, level of detail and any of the 93 animations. The
hog's face changes with what it is doing (happy when celebrating, angry
when aiming, shocked when falling...) and it blinks.

```sh
# Windows
build\bin\Release\openhogs-characterviewer.exe --class ace --team american

# Linux
./build/bin/openhogs-characterviewer --class sniper --animation 44
```

| Option | Effect |
|--------|--------|
| `--list` | print the classes, teams and animations (with their names from the game) |
| `--class <id>` | `ace`, `grunt`, `heavy`, `legend`, `medic`, `sapper`, `saboteur`, `sniper`, `spy` |
| `--team <name>` | `british`, `american`, `french`, `german`, `japanese`, `russian`, `teamlard` |
| `--detail <level>` | `high`, `medium` or `low` |
| `--animation <n>` / `--frame <n>` | animation and frame to start from |
| `--weapon <model>` | a weapon of `Chars/WEAPONS.MAD` in the hog's hand, as in the game (e.g. `WE_RIF` with animation 24, the rifle's aiming pose; frame 0 aims straight up, 32 level, 64 straight down) |
| `--fps <n>` | playback speed (default 25 frames per second) |
| `--expression <name>` | force a face: `neutral`, `happy`, `sad`, `shocked`, `angry`, `eyes-closed`, `dying`, `gormless` (default `auto`: follows the animation) |
| `--no-blink` | do not blink |
| `--view <yaw,pitch>` | camera angles around the hog (-90 = from the front) |
| `--distance <units>` | camera distance (default 650) |
| `--screenshot <file>` | save the chosen frame as an image and exit |
| `--game <folder>` / `--config <file>` / `--size <W>x<H>` | as for the map viewer |

Controls:

| Key | Action |
|-----|--------|
| `←` / `→` | previous / next animation |
| `↑` / `↓` | previous / next class |
| `T` | next team |
| `L` | next level of detail |
| `E` | next face (automatic, then each expression by hand) |
| `B` | blinking on / off |
| `Space` | pause / play |
| `,` / `.` | one frame back / forward |
| `-` / `+` | slower / faster |
| left mouse button + drag | orbit around the hog |
| mouse wheel | zoom |
| `F12` | save a screenshot |
| `Esc` | quit |

How the skeleton, animations and expressions work is described in
[`docs/formats/characters.md`](docs/formats/characters.md); content packs
can change which face goes with which animation (see
[`content/README.md`](content/README.md)).

### Listening to the game's sounds

`openhogs-soundtest` plays any sound of the game, alone or several at
once, like the sound test of old console games. It is also the quickest
way to check a pack that replaces sounds or music.

```sh
# Windows
build\bin\Release\openhogs-soundtest.exe --music 2
build\bin\Release\openhogs-soundtest.exe --list-banks

# Linux
./build/bin/openhogs-soundtest --play Speech/Sku1/Sarge/SGEN0101.wav
./build/bin/openhogs-soundtest --bank Audio/sfxday.srl --sound 2
```

| Option | Effect |
|--------|--------|
| `--play <file>` | play a sound file (`.wav` or `.ogg`), path relative to the game folder; repeat to play several at once |
| `--bank <file.srl> --sound <n>` | play sound number `n` of a sound bank (see `--list-banks`) |
| `--music <n>` | play music track `n` (2 to 32) |
| `--list-banks` | list the sound banks and their numbered sounds |
| `--list-music` | list the music tracks |
| `--seconds <s>` | stop after `s` seconds (default: when every sound has ended) |
| `--render <out.wav>` | write the mix to a WAV file instead of playing it |
| `--game <folder>` / `--config <file>` | as for the map viewer |

Volumes come from the `[Audio]` section of the configuration (see below).
The audio files are described in
[`docs/formats/audio.md`](docs/formats/audio.md).

### Game settings

The engine will use the configuration described below; the content-pack
system and the audio settings are already in place.

### Choosing the language

```ini
[Content]
Language = it
```

`en` uses the original English files. Any other language needs a language
pack in `content/packs/` with the same `Language` code.

### Volume

```ini
[Audio]
MasterVolume = 100
EffectsVolume = 100
SpeechVolume = 80
MusicVolume = 60
SoundMode = stereo
```

Each value goes from 0 (silent) to 100 (as recorded). A sound's final
volume is its category volume multiplied by the master volume.
`SoundMode` is the original's MODE: `mono` mixes both channels together,
`stereo` and `surround` keep them (the PC version plays surround as
stereo). In the game, OPTIONS → AUDIO opens the original's VOLUME CONTROL
(MODE, MASTER, SFX, VOICES on or off) and saves its changes here; the
music volume is only set here, as the original had no music control.
CREDITS rolls the original's credits.

### Keys

OPTIONS → CONTROLS changes the keys of a match and saves them in the
`[Controls]` section, one line per control with its keys separated by
commas. The names are the physical keys' names (as on a US keyboard, so
the layout stays in place on AZERTY or QWERTZ): `W`, `Up`, `Left Ctrl`,
`Space`, `Return`, `Keypad Enter`, `Tab`...

```ini
[Controls]
Forward = W, Up
Backward = S, Down
TurnLeft = A, Left
TurnRight = D, Right
Fire = Left Ctrl, X
Jump = Space
WeaponMenu = C
PreviousWeapon = Q
NextWeapon = E
Sight = V
AimDown = F
AimUp = R
NextHog = Tab
EndTurn = Return
Pause = P
```

A control left out (or left empty) keeps its default keys. `Esc` always
opens the pause menu and cannot be given to another control.

### Switching content packs on and off

```ini
[Content]
EnabledPacks = hd-music, ps1-difficulty
```

List the Ids of the packs you want; remove an Id to switch that pack off.
The original game files come back automatically. See
[`content/README.md`](content/README.md) to create your own pack.

## Project layout

```
OpenHogs/
├── CMakeLists.txt        top-level build script
├── CHANGELOG.md          what each release brought
├── cmake/                CMake helpers (dependencies, warnings, packaging)
├── config/               user configuration (openhogs.default.ini)
├── content/              replaceable content: packs, languages (see content/README.md)
│   ├── packs/_template/  starting point for a new pack
│   └── translations/     hand-written translations used by openhogs-langpack
├── docs/                 architecture notes, the debug environment (debug-environment.md)
│   ├── formats/          one page per original file format
│   └── video/            what footage of the original shows
├── src/
│   ├── core/             binary reading, INI files, virtual file system
│   ├── content/          config, content packs, pack selection
│   ├── formats/          parsers: archives, text, fonts, textures, models, maps, sounds, skeleton,
│   │                     animations, PlayStation disc
│   ├── audio/            sound effects, speech, music: decoding, mixing, sound card
│   ├── video/            the cutscenes: Bink video and sound decoding
│   ├── scene/            maps and posed hogs turned into triangles (no GPU code)
│   ├── game/             match state and rules: world, hogs, camera, fixed timestep
│   ├── ui/               menus, HUD and text layout logic (no drawing code)
│   ├── debug/            the debug environment's logic: defect notes, free camera, map list
│   ├── render/           OpenGL 3.3 renderer and camera
│   ├── tools/extractor/  openhogs-extract command-line tool
│   ├── tools/text/       openhogs-text: text tables <-> editable text
│   ├── tools/langpack/   openhogs-langpack: language packs from the PlayStation disc
│   ├── tools/mapaudit/   the map audit's checks
│   ├── apps/mapaudit/    openhogs-mapaudit: map reports and gallery
│   ├── apps/game/        openhogs: the game
│   ├── apps/mapviewer/   openhogs-mapviewer application
│   ├── apps/common/      window, screenshots and game-file opening shared by the apps
│   ├── apps/characterviewer/ openhogs-characterviewer application
│   └── apps/soundtest/   openhogs-soundtest application
├── tests/                unit tests (see tests/README.md)
├── tools/ghidra/         how to study the original executable with Ghidra (outputs never committed)
├── tools/ps1/            the PlayStation version: unpack its code, pair functions, compare tables, drive PCSX-Redux
└── third_party/          code not written for OpenHogs (glad, stb_vorbis)
```

More details in [`docs/architecture.md`](docs/architecture.md).

## Contributing

Development happens in blocks: each block has its own branch, named after
the block, and is merged into `main` after review. Code is C++20, written
to be readable and commented in English. See [`CLAUDE.md`](CLAUDE.md) for
the full rules and [`tests/README.md`](tests/README.md) for the testing
guidelines.

## Credits

OpenHogs builds on the work of others. Thank you!

| Project | Authors | License | Used for |
|---------|---------|---------|----------|
| [OpenHoW](https://github.com/TalonBraveInfo/OpenHoW) | Mark Sowden (hogsy) and contributors | GPL-3.0-or-later | Its [file-format documentation](https://github.com/TalonBraveInfo/OpenHoW/tree/master/doc/file-formats) was the reference for the model (VTX, NO2, FAC) and map (PMG, POG, PTG) formats and confirmed the MAD/MTD layout. No code was copied; every layout was re-checked on the game data and some POG offsets were corrected (see `docs/formats/maps.md`). |
| [SDL3](https://github.com/libsdl-org/SDL) | Sam Lantinga and SDL contributors | zlib | Window, input and OpenGL context of the viewers, sound output of the sound test (downloaded at build time). |
| [GLM](https://github.com/g-truc/glm) | G-Truc Creation (Christophe Riccio) and contributors | MIT | Vector and matrix maths (downloaded at build time). |
| [glad](https://github.com/Dav1dde/glad) | David Herberth | generated code: WTFPL or CC0-1.0; `khrplatform.h`: Apache-2.0 (Khronos Group) | OpenGL 3.3 function loader, generated into `third_party/glad`. |
| [stb_vorbis](https://github.com/nothings/stb) | Sean Barrett and contributors | public domain (Unlicense) or MIT, at your choice | Decodes the Ogg Vorbis music. Copied unmodified into `third_party/stb_vorbis` (v1.22). |
| [Hogs of War: Nati per Soffritto, PlayStation playthrough](https://www.youtube.com/playlist?list=PLRFgeGC1204mAKinYUCl110cnltBQNQn7) | RedFlameFox | all rights reserved (watched, not copied) | Footage of the original game studied in phase 5: the mission index in `docs/video/` and the comparisons made from it. No frames are kept. |
| [Hogs of War Wiki](https://hogsofwar.fandom.com/wiki/HOGS_OF_WAR_Wiki) | its Fandom contributors | CC BY-SA 3.0 (consulted, not copied) | Reference for weapon behaviour (damage, healing, gases' lasting effects, what keeps the turn), each rank's weapons and number of uses, the buildings and vehicles (weapons, health, harm when destroyed), the Legend rank, the hard mode and how the PC and PlayStation versions differ. |
| [Hogs of War walkthrough (SuperCheats)](https://www.supercheats.com/playstation/walkthroughs/hogsofwar-walkthrough02.txt) | its anonymous author | all rights reserved (consulted, not copied) | Reference for the ranks' health and weapons and the order and names of the 25 missions, checked against the tables in the game's executable. |
| [Hogs of War (Wikipedia)](https://en.wikipedia.org/wiki/Hogs_of_War) | Wikipedia contributors | CC BY-SA 4.0 (consulted, not copied) | The islands and the medals for conquering a region. |
| [Ghidra](https://github.com/NationalSecurityAgency/ghidra) | National Security Agency and contributors | Apache-2.0 | Used as a tool to study the original executable (`tools/ghidra`); nothing it produces is part of OpenHogs. |
| [PCSX-Redux](https://github.com/grumpycoders/pcsx-redux) | Nicolas "Pixel" Noble and contributors | MIT | Emulator used to watch the PlayStation version; `tools/ps1/emulator/openhogs_probe.lua` is written against its Lua API (`PCSX.getMemPtr`, `PCSX.SIO0` pad overrides, `PCSX.GPU.takeScreenShot`, save states, `GPU::Vsync` events), read in its source. No code of it is copied. |
| [FFmpeg](https://ffmpeg.org) Bink decoders (`libavcodec/bink.c`, `binkdsp.c`, `binkaudio.c`, `binkdata.h`, `libavformat/bink.c`) | Konstantin Shishkov, Peter Ross, Daniel Verkamp and the FFmpeg developers | LGPL-2.1-or-later | The specification of the Bink video and audio formats: OpenHogs' decoder in `src/video` is written from them, and the codec's constant tables (`src/video/src/BinkTables.cpp`) are copied with their notice. |
| [Nocash PSX Specifications](https://problemkaputt.de/psx-spx.htm) | Martin Korth | freely available documentation (consulted, not copied) | Reference for the CD-ROM XA ADPCM audio of the PlayStation's speech files (`src/formats/src/XaAudio.cpp`, `docs/formats/psx-speech.md`). |
| [Catch2](https://github.com/catchorg/Catch2) | Catch2 authors (Martin Hořeňovský, Phil Nash and contributors) | BSL-1.0 | Unit test framework (downloaded at build time). |

*Hogs of War* was developed by Infogrames Sheffield House (formerly Gremlin
Interactive) and published by Infogrames in 2000. The PlayStation TIM image
format, the CD sector layout and the ISO 9660 file system (ECMA-119) are
publicly documented; OpenHogs' readers were written from that
documentation. The Italian overrides in `content/translations/it.ini` were
written for OpenHogs and follow the wording of the original Italian
translation. The campaign rules follow the game's own manual (`manual.pdf`
in the game folder).

## License

OpenHogs is released under the [GNU GPL v3](LICENSE).
*Hogs of War* and its assets belong to their respective owners and are not
part of this project.
