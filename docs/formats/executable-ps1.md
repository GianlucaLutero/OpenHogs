# The PlayStation executable

What OpenHogs has learned by reading the code of the European PlayStation
release (SLES-01041) with Ghidra and by watching it run in PCSX-Redux.
The disc gives OpenHogs no data: it is studied to know **how the
PlayStation behaves**, so that `[Game] Version = ps1` can follow it with
the PC's models, textures and sounds. As for the PC
([executable.md](executable.md)), nothing from the executable is copied:
the findings are facts that OpenHogs reproduces with its own code.

The tools are in `tools/ps1/` (see its README): `extract_modules.py`
unpacks the code from your own disc image, `SeedPs1.java` prepares the
Ghidra analysis, `map_functions.py` pairs PlayStation and PC functions,
`compare_tables.py` compares the data tables, and `emulator/` drives
PCSX-Redux from files.

Addresses are PlayStation RAM addresses (KSEG0, `0x80000000` + offset).
Function names are Ghidra's (`FUN_<address>`) in an analysis made as in
`tools/ps1/README.md`.

## How the code is stored

`SLES_010.41` (950,272 bytes, a PS-X EXE: text loaded at 0x80010000,
entry 0x800178CC, `gp` = 0x8002B500, stack 0x801FFFF0) is only a
**loader**. Its first 110 KB hold Sony's libraries (graphics, CD, sound,
memory cards), the file table of the disc, the outer loop and a
decompressor; the rest of the file is zeros. The game itself is in three
files with misleading names, packed with that decompressor:

| File on the disc | Packed | Unpacked | Loaded at | What it is |
|------------------|--------|----------|-----------|------------|
| `TIMS/GAMETIM2.MAD` | 79,336 | 137,648 | 0x8005B3A0 | code shared by the menus and the match (text, fonts, models, the menu engine) |
| `FE/ALLMOD.MAD` | 222,693 | 287,784 | 0x80080678 | the front end: menus, campaign map, briefings, newspapers |
| `AUDIO/E3SOUNDS.BIN` | 253,177 | 486,688 | 0x80080678 | the match: turns, hogs, weapons, physics, AI, camera, HUD |

The outer loop (`FUN_800117E8`, in the loader) unpacks `GAMETIM2.MAD` and
`ALLMOD.MAD`, runs the front end (`FUN_8005F798`); when a match is chosen
it unpacks `E3SOUNDS.BIN` over the front end and runs the match
(`FUN_800856B0`), then goes back to the front end.

**The decompressor** (`FUN_800190B4`, ported in `extract_modules.py`)
reads command bytes until a 0:

| Command | Does |
|---------|------|
| 0x01–0x3F | copy the next *n* bytes |
| 0x4*n* | continue a byte ramp (step = last two bytes' difference), *n* + 3 bytes |
| 0x5*n* | continue a 16-bit ramp, *n* + 2 words |
| 0x6*n* | repeat the last byte *n* + 3 times |
| 0x7*n* | repeat the last 16-bit word *n* + 2 times |
| 0x80–0xBF | copy 3 bytes from (*b* & 0x3F) + 3 back |
| 0xC0–0xDF | copy ((*b* >> 2) & 7) + 4 bytes from ((*b* & 3) << 8 \| next) + 3 back |
| 0xE0–0xFF | copy *next2* + 5 bytes from ((*b* << 8 \| next1) & 0x1FFF) + 3 back |

The same code is a port of the PC's, or rather the PC's is a port of it:
the two keep the same debug messages, the same object layouts in a
different order, and the same constants. The PC computes positions in
floating point where the PlayStation uses integers.

## Function map

`map_functions.py` pairs 119 functions of the match module with the PC's:
41 by their shared debug messages, 78 more along the call graph. The ones
OpenHogs already relies on:

| PlayStation | PC | What it does |
|-------------|----|--------------|
| `FUN_800CDC14` | `FUN_0048FCA0` | the turn: new turn, start of turn messages, time, end of turn |
| `FUN_800CD1AC` | `FUN_0048F490` | which mode the turn goes into |
| `FUN_800D0D90` | `FUN_00491E60` | leaving the pause |
| `FUN_800D1A68` | `FUN_00492820` | weapon cameras (rifle cam, barrel cam, TR cam) |
| `FUN_800D2EC8` | `FUN_00493620` | the airstrike's target |
| `FUN_800D62A0` | `FUN_00495690` | the airstrike |
| `FUN_800D8270` | `FUN_00496E00` | crates appearing (health, skill) |
| `FUN_800D92C0` | `FUN_00497B40` | nearest hog or object to a target |
| `FUN_800DA074` | `FUN_00498620` | who is winning (health, frags) |
| `FUN_800A3A4C` | `FUN_00469090` | taking out and putting away the weapon |
| `FUN_800A5A90` | `FUN_0046AFC0` | can the hog jump (same rule: 15 ticks after landing, 20 under 25 health, 25 under 10) |
| `FUN_800A5C54` | `FUN_0046B1E0` | moving a hog |
| `FUN_800A7114` | `FUN_0046CB50` | landing after being blown away |
| `FUN_800AC664` | `FUN_00472320` | the hog's speech by event |
| `FUN_800AD3B8` | `FUN_00472DD0` | swimming back to the shore |
| `FUN_800B1320` | `FUN_00476D30` | hitting the ground while jumping or under the parachute |
| `FUN_800B3568` | `FUN_00478CA0` | step up, then sidestep, when blocked |
| `FUN_800B4A78` | `FUN_00479F60` | hand-to-hand skills (medic, pick pocket) |
| `FUN_800C9F1C` | `FUN_00465420` | picking up a crate |
| `FUN_8009BB98` | `FUN_004A7730` | reaching a mission objective |
| `FUN_8009A858` | `FUN_004156D0` | aiming a direct-fire weapon |

The front end was largely rewritten for the PC: only 9 of its functions
pair by their strings (the menu engine in `GAMETIM2.MAD`: text boxes,
"Null menu screen", "ACCESS DENIED").

## Data tables

`compare_tables.py` finds the PC tables of [executable.md](executable.md)
in the match image and compares them field by field:

| Table | PC | PlayStation | Differences |
|-------|----|-------------|-------------|
| Mission order | 0x4D17F0 | 0x80028154 | none |
| Turn times | 0x4D1860 | 0x800F34C4 | none |
| Level properties (15 words) | 0x4D5210 | 0x800284C0 | the sky of 5 levels (below) |
| Weapons | 0x4D7300, 80-byte rows | 0x800F57F8, 88-byte rows | models and the mines' animation (below) |
| Ammunition | 0x4C2030, 40-byte rows | 0x800F4B08, 56-byte rows | every timer × 0.8 (below) |

- **Rows are wider on the PlayStation** where the PC packs byte flags in
  a word: a weapon row stores the PC's +0x14/+0x15 and +0x1C/+0x1D bytes
  as four words, an ammunition row has four more words at the end (one of
  them 409, or 3276 for the grenades: not read yet).
- **Object numbers** are 22 lower on the PlayStation (the pistol's bullet
  is object 378, not 400): the PC added 22 objects before the ammunition.
- **Damage, explosion radius, launch speed and effect size are identical**
  for every ammunition: the PlayStation and the PC hurt the same.
- **Every timer of the ammunition table is 4/5 of the PC's**: the fuses
  125 → 100, 150 → 120 (grenades), 750 → 600, 250 → 200, 25 → 20,
  12 → 10, and the word at +0x14 likewise (25 → 20, 125 → 100,
  50 → 40). Both games keep time in hundredths of a second: the PC's
  clock (0x520878) is the milliseconds divided by 10, and the
  PlayStation's (0x80029180) was measured in the emulator to advance
  about 2 per 50 Hz video frame. If the fuses count that clock, the PC's
  grenades wait 1.5 s where the PlayStation's wait 1.2 s (decision 188:
  what the fuse counts is not confirmed yet).
- **Skies**: the PlayStation has no toy (9) or space (10) sky. BUTE and
  LUNAR1 have sky 2 (night), CMASS sky 4 (night), PLAY1 and PLAY2 sky 6
  (sunny). The fields 5–14 (the lights the PC ignores) are the same.
- **Weapons in the hand**: where the PC has a model of its own the
  PlayStation often shows a shared one: the rocket launcher, guided
  missile, homing missile, bazooka (+ PC 29) and the airburst use model 18;
  the four gas grenades 17 instead of 16; the mortar, grenade launcher and
  super grenade 18; the roller 21 instead of 27; super TNT 16 instead of
  26. The PlayStation's weapon models are not the PC's list, so this only
  says which weapons share a look.
- **Mines and TNT** play animation 53 when put down, where the PC plays
  77: the PlayStation's animation numbers are not the PC's 93 (block 32
  must map them).

## How a match is drawn

Read from the match module and checked in the emulator (block 30):

- **No lighting from the level table.** Fields 5–14 of the level record
  (an ambient colour, three light directions and colours) are copied with
  the record to 0x8002C97C by the front end, but no code reads them, and
  the match module never loads the GTE's light matrix, colour matrix or
  background colour (control registers 8–20): it only sets the rotation
  matrix and translation. The models and terrain are coloured by their
  textures, recoloured with fields 1–4 as on the PC, and the terrain's
  baked shading.
- **No distance fog.** The GTE's far colour and depth-cueing registers
  (21–23, 27–28) are never set, and the emulator's pictures show the far
  hills as sharp as the near ones.
- **Weather over the screen.** Under the cold sky (0) snow falls and
  under the ominous one (5) rain: a list of 128 screen positions (for snow
  at 0x80103924 in the Boot Camp, for rain at 0x80102CCC in OVER THE TOP,
  after a 4-byte header) on the 512 × 256 picture. Each moves every logic
  tick by one of four speeds, in turn, and wraps around the screen's
  edges:

  | Weather | Speeds (pixels a tick, across and down) | Looks |
  |---------|------------------------------------------|-------|
  | Snow | (0, 3), (3, 7), (2, 7), (1, 3) | small white flakes, 3 pixels |
  | Rain | (−10, 22), (−21, 45), (−17, 37), (−14, 30) | short pale streaks, about 6 pixels, slanting left |

  The PC draws no weather: its weather routine (`FUN_004A9ED0`) is empty
  and has no pictures to draw.
- **Water.** RUMBLE's river is a deep blue, about (45, 120, 155), nearly
  opaque, with faint ripples; the PC's tinted wat02 is a pale grey-blue.
- **Skies.** The PlayStation's own sky models (`SKYS/*.PMM`) are cold,
  desert, three nights, ominous, sunny, sunrise and sunset; the five
  levels with a toy or space sky on the PC take a night or the sunny sky.

OpenHogs follows this under the PlayStation rules (`[Game] Version =
ps1`): `VersionRules` turns off the fog, turns on `game::ScreenWeather`,
picks `LevelInfo::playStationSky` and draws the water plain blue
(decisions 172, 174, 185, 189, 191).

## The HUD

Seen in the emulator (block 31, MORNING GLORY and the Boot Camp):

- **The same instruments in the same places as the PC:** the angle dial
  top right with the weapon's icon, the clock with its lamp bottom right,
  the radar bottom left (a tilted picture of the map that turns with the
  camera), the power gauge that slides up at the bottom centre while a
  throw is charged, and the text box that comes down from the top for the
  Boot Camp's instructions. The pictures are the PlayStation's own (the
  dial is green), so OpenHogs keeps the PC's.
- **No team strength tube.** At the start of a round the PC lowers the
  big tube with each team's strength; the PlayStation shows only GET
  READY in the middle of the screen.
- **The weapon menu** (CIRCLE) slides in from the right edge: one grid of
  4 × 4 slots holding every weapon the hog has (the knife or bayonet, the
  gun, the grenades with their count...) and SKIP TURN in the last slot,
  the selected weapon's name in a bar under the grid. There are no
  category tabs as on the PC; OpenHogs keeps the PC's panel (decision
  194).
- **The pause menu** (START): the PC's lines with the voices' line called
  PIG VOICES and a greyed-out VIBRATION ON before ABORT MISSION (the
  emulated pad cannot vibrate). The camera pulls back over the field and
  every hog shows its label, arrows pointing to those off screen.
- **Labels:** the hog in play's name and health over it in its nation's
  colour, others' when the camera shows them (SELECT looks at the enemy,
  with an arrow when the label had to move), as on the PC.
- **The pad** (its layout in RAM at 0x80130408, one button per control in
  the order of fetext 349–360): forward UP, back DOWN, left, right,
  action TRIANGLE (it also passes to the next hog before the first move),
  fire CROSS, jump SQUARE, weapons menu CIRCLE, aim/look L1, angle down
  L2, angle up R1, R2, pause START, SELECT.

Under the PlayStation rules OpenHogs leaves out the strength tube and
adds the greyed VIBRATION line (`VersionRules::teamStrengthBox`,
`pauseVibration`; decision 193).

## The front end

Seen in the emulator (block 31):

- **Title:** its own picture with "press START button"; OpenHogs shows
  the PC's title (`title.bmp`, PRESS ANY KEY rippling, decision 195).
- **Main menu:** ONE PLAYER, MULTI-PLAYER, OPTIONS, CONTROLS (the PC has
  QUIT APPLICATION instead of CONTROLS, which it keeps under OPTIONS).
  ONE PLAYER holds NEW GAME, LOAD GAME and blank lines (the PC adds DEATH
  MATCH and BACK). An "R1 HELP" button bottom left opens help popups
  (fetext 750 and on). OpenHogs keeps the PC's menus (decision 197).
- **The squad page:** START MISSION, SAVE TEAM and NEXT MISSION = BOOT
  CAMP, as on the PC. START MISSION before the Boot Camp asks PLAY
  TRAINING MISSION? (fetext 141, the PC's screen 39) with YES under the
  cursor; YES starts the Boot Camp, NO goes straight to the campaign map
  and mission 1, with no points (decision 196).

## Movement

Read in the match module and logged in the emulator (block 32, the Boot
Camp's grunt; one tick is 1/25 s). The PC's code is the same port
(`FUN_0046a9b0`, `FUN_0046b1e0`, `FUN_0046afc0`) with the same rank table.

**The hog object** (European release): position record at +0x14, health
× 128 at +0x5C, the animation playing at +0x94 (and +0x2F8), its speed
factor at +0xAC (4096 / the animation's frame count), the cycle counter
at +0x2EC (4096 a cycle), the heading at +0xC8 (4096 a turn), the jump
counter at +0x100, the jump's pitch, heading and speed at +0x164, +0x168
and +0x16C, the controls of the tick at +0x2A4 (bits: 1 forward, 2 back,
4 turn, 8 jump, 0x10 scramble, 0x20 swim) with their amounts at +0x2C8,
+0x2CC, +0x2D0, +0x2D8 and +0x2DC, the speed at +0x354. The **rank table**
is at 0x800F37B8 (PC VA 0x4D02E0), 0x80 bytes a rank in gtext order from
GRUNT: health × 128 (6400 for the grunt's 50) and speed (13; 14 for the
sniper, the spy and two other classes; 15 for the commando, the hero, the
ace, the legend and two other classes).

**Moving** (`FUN_800A5528`): the control's amount (64 forwards, −32
backwards; the computer uses the same 64) times the speed / 16: 52 units
a tick running, 26 back. Running is slowed to two thirds at 25 health or
less and to a third at 10 or less (unless a timed effect runs); walking
back is not. In water the amount is limited to 16 either way; climbing a
step (scramble) to 4.

**Turning** (`FUN_800A5994`): the heading changes by the amount each
tick; the pad gives 4 the first tick, 4 more each tick up to 32 (70° a
second); the computer turns 32 at once.

**The cycles** (`FUN_800A5C54`): the counter steps by the speed factor ×
the amount / 64 for the run cycle, / 36 and / 15 for the wounded ones,
/ 16 walking back or swimming, / 32 turning (backwards when turning
left), / 4 scrambling; other animations step by the factor alone, one
frame a tick, 25 frames a second. The run cycle so plays 52/64 of a
frame a tick and covers 1,024 units a cycle.

**Jumping** (`FUN_800A5A90`, `FUN_800AAB64`): allowed 15 ticks after the
last press (20, 25 when hurt), not from water, lava or a wall tile. A
standing or backward jump plays animation 8 (14 ticks) first; a running
one starts at once with animation 9. The take-off speed is |amount| / 2 +
48 (48, 61, 74), handed to the engine's rigid body with pitch 0x400. In
the log the hog rises at that speed, slowed each tick to about 96.5 %
and by 9.7 units, and moves on about 48 units a tick (fading 2.3 % a
tick) from its fourth tick in the air, whatever the take-off speed: a
standing jump peaks 129 units up and lands 354 units ahead after 11
ticks, a running one peaks about 265 units up. Animation 10 follows,
cut short by any movement.

## Idle animations and the camera

**Idle** (`FUN_800AC2D8`; the PC's `FUN_00472040` is the same, with the
PC's animation numbers): when an idle animation ends, the next is standing
(27) with a weapon in hand; sneezing (37) 3 times in 16 or looking
gormless (32) under a gas (flags at +0x336); very wounded (29) at 10 health
or less or when the tiredness counter +0x114 (+1 a tick running, +2
swimming, −1 resting, 0 to 300, +60 for a hit of more than 70) is past
249; otherwise `rand % 45`: 0–2 the Lord Flash-Heart pose (30) for the
hero, the ace and the legend (rank table 14–16), standing around (28) or
looking around (31) for the others; 10 idle cold (PlayStation 51, PC 75)
if the match's +0x330 is set (skies coldsky, the nights, ominous:
`FUN_800850E4`) or idle hot (52, PC 76); 15 thinking (46, PC 56); the rest
standing. The PlayStation's animation numbers are the PC's up to 45; the
PC adds ten before its dying animations, which are 17 instead of 3.

**The camera** (17 named in the match module: track, fixed, auto-fixed,
death, trail...; the mode is at +0x9C of the camera object, 4 = trail
while a hog waits for orders). In the Boot Camp the camera object is at
0x80103BB0: target at +0x7C (the hog's position), position at +0xE0,
pitch at +0xA0 and heading at +0xA4 (4096 a turn). At rest it stands
1,250 units behind and 843 above the hog, pitched 216 (19°) down, so it
looks at a point about 415 units above the hog's feet, 1,322 units away;
running, it falls back to about 1,600 units behind and 745 above (pitch
113), and comes back in about a second; the heading follows the hog's
about 0.2 s late. OpenHogs uses these values with the PlayStation rules
(decision 201).

## The emulator

`tools/ps1/emulator/openhogs_probe.lua` runs inside PCSX-Redux
(`-dofile`) and obeys commands appended to `C:/PS1/out/cmd.txt`: hold pad
buttons for a number of frames, wait, write the 2 MiB of RAM, write the
screen, save and load states, and log chosen memory every frame. So a
measurement is a list of commands and a file of numbers, without anyone at
the pad. `probe.py` sends them and waits; `run-probe.bat` starts the
emulator. Checked on PCSX-Redux 33080 (November 2026) with the European
disc: commands, screenshots (15-bit, 508 × 256 at the publisher's logo,
640 × 256 in the menus, 512 × 256 in a match), RAM dumps, memory logs and
save states work; a new campaign was started and the Boot Camp reached
from the pad alone. `poke` writes into RAM and `reload` runs an edited
script again without restarting the emulator.

### Measured in the emulator

| What | Value | How |
|------|-------|-----|
| Packed code | the unpacked modules match the running game's RAM word for word | RAM dump in the Boot Camp against `extract_modules.py` |
| Game clock (0x80029180) | +2 every 50 Hz video frame: hundredths of a second | `watch` for 100 frames |
| Logic rate | 25 ticks a second: a running hog moves every second frame, twice after a dropped frame | position logged every frame |
| Running speed | 52 units a tick, **1,300 units a second** (OpenHogs: 480, decision 6) | Boot Camp, UP held for 100 frames |
| Hog position | the POG's position, in map units (the Boot Camp hog starts at −11392, 1504, −5952; POG −11392, 1510, −5952) | RAM against `CAMP.POG`, `ESTU.POG`, `ROAD.POG` |
| Arrival | the player's hogs start 4,100–4,300 units above their POG place (OpenHogs: 1,950), sink about 17 units a tick (425 units/s; OpenHogs: 300) after a slower start, and land on the POG height 8–9 s after the title card; the enemies already stand in place | ROUTINE PATROL, two hogs logged for 1,200 frames |
| Turn times | the clock on screen shows the campaign table's values (99, 99, 60, 60, 60, 45... 30) | the mission save states |

**Where things are in a match** (European release): the match object's
pointer is at 0x800F6F08; in it the turn mode at +0x4B0, the turn time in
hundredths at +0x42C (9900 in the Boot Camp: 99 s), the team in play at
+0x49C, whose hog is at +0xC. A hog object has its position record's
pointer at +0x14 (three int32: x, height, z), its health × 128 at +0x5C
(6400: the Boot Camp's 50), its state at +0x26C and its class table at
+0x64 (0x80082480). The campaign's mission number is the byte at
0x8002B5D1.

**Save states** (`C:\PS1\states`, not in the repository): `title`,
`mainmenu`, `squad-new` (a new campaign's squad page), `mission-00-turn`
(the Boot Camp's first turn) and `mission-NN` for 22 of the 26 missions,
each taken as the match starts (title card, hogs under their parachutes):
00–02, 04–07, 09–16, 18–23 and 25. They are made from `squad-new` by
writing the mission number at 0x8002B5D1 and pressing X until the match
object exists, then once more on the briefing (`tools/ps1/README.md`).
Missions 3, 8, 17 and 24 cannot be reached that way: the game jumps to
address 0x6C while loading them (the dynarec reports "Unknown
instruction", the interpreter freezes), probably for want of campaign data
that only playing the earlier missions sets; their states need a played
campaign or a memory card save. The emulator runs with `-interpreter`.

## Differences that feed the next blocks

| Topic | PC | PlayStation | Source | Block |
|-------|----|-------------|--------|-------|
| Code | the PlayStation's, ported to floating point | packed modules, integer maths | this page | – |
| Clock | hundredths of a second (ms / 10) | hundredths of a second (2 per 50 Hz frame, measured) | emulator, `0x520878` | – |
| Logic rate | – | 25 ticks a second (PAL) | emulator | 32, 33 |
| Running speed | the same code (OpenHogs used 480 units/s from the stride) | 1,300 units/s (52 a tick) | emulator, code | done in 32 (decisions 6, 198) |
| Turning, walking back, swimming, jumps | the same code | 70°/s, 650 and 400 units/s, measured jumps | emulator, code | done in 32 (decisions 6, 7, 199) |
| Arrival by parachute | OpenHogs: 1,950 units up, 300 units/s | 4,100–4,300 units up, 425 units/s, landing 8–9 s after the title | emulator | 33 (decision 171) |
| Ammunition timers | as the table | 4/5 of the PC's: shorter fuses | ammunition table | 33 (decision 188) |
| Damage and blast radius | as the table | identical | ammunition table | 33 |
| Mission order, turn times | as the tables | identical | campaign tables | 33 |
| Skies | toy (PLAY1, PLAY2) and space (BUTE, CMASS, LUNAR1) | sunny, night | level table | done in 30 (decision 189) |
| Level lights (fields 5–14) | not read | not read either | match module | 30: nothing to draw |
| Distance fog | per sky (afSetFog) | none | GTE registers never set | done in 30 (decision 172) |
| Weather | none (empty routine) | snow and rain over the screen | RAM in the emulator | done in 30 (decision 191) |
| Water | pale grey-blue, half transparent | deep blue, nearly opaque | emulator | done in 30 (decision 185) |
| Overall brightness | – | darker in the emulator's pictures | emulator | OpenHogs keeps its own (decision 192) |
| Weapons in the hand | a model per weapon | shared models | weapon table | 32 |
| Animation numbers | 93 animations | the same up to 45, then ten fewer (3 dying animations instead of 17) | idle code | 32 |
| Idle animations | the same rule | the same rule | `FUN_800AC2D8`, `FUN_00472040` | done in 32 (decision 4) |
| Jump rules | 15 / 20 / 25 ticks | the same ticks | `FUN_800A5A90` | done in 32 |
| Front end | rewritten for Windows | the PlayStation's menus in `ALLMOD.MAD` | function map | 31, 35 |
| Team strength tube | at the start of each round | none | emulator | done in 31 |
| Pause menu | five lines | a greyed VIBRATION line more | emulator | done in 31 (decision 193) |
| Weapon menu | tabs over a 3 × 4 grid | one 4 × 4 grid, sliding in from the right | emulator | PC panel kept (decision 194) |
| Cameras | – | 17 named cameras (track, fixed, death, trail, manual, circle, level view, first person, top-down, isometric, ammo, rifle, place object, barrel, "Tomb Raider", indirect fire) | strings of the match module | trail camera done in 32 (decision 201); the others later |
| Objects | 22 more before the ammunition | – | weapon table | – |

## Still to do

- Find what the ammunition's fuse counts (clock or match ticks) and
  settle decision 188.
- States for missions 3, 8, 17 and 24 (from a played campaign), and the
  same views in OpenHogs' debug environment (`openhogs --debug --mission
  N`).
- Read the PlayStation's AI (the walk before shooting), the turn music and
  the hard mode in the match module, now that the functions are paired.
