# The debug environment

`openhogs --debug` is the game with tools for testing it: every map in one
list, a camera that flies anywhere, overlays that show how a map is built,
cheats to try things at once, and **defect notes** written in the game while
playing. It is the starting point of phase 7 (making OpenHogs behave like the
PlayStation version): the notes say what is wrong, where, and in which block
of work it gets fixed.

The debug environment is part of the normal `openhogs` program, so a release
build has it too: nothing has to be compiled to use it.

## Starting

```sh
openhogs --debug                         # the list of every map
openhogs --debug --map KEEP              # straight into a free match on KEEP
openhogs --debug --mission 7             # campaign mission 7 (its map, opening, objectives, a fresh squad)
openhogs --debug --map KEEP --computer none   # nobody plays for the computer
openhogs --debug-report                  # gather every note into debug/notes/report.md
```

`--rules pc|ps1` chooses the rules as usual (default: `[Game] Version`).

### The map list

Every map of the game, with the campaign mission played on it (`M07`), its
sky and how many objects it has. Up and down choose a map, left and right
jump ten at a time, Enter opens its choices:

| Choice | Values |
|--------|--------|
| MODE | FREE MATCH (the map's own hogs) or MISSION nn (the campaign mission, with its opening by parachute, turn time, objectives and a fresh squad) |
| COMPUTER | ALL BUT THE FIRST TEAM, NONE (you play every team), ALL TEAMS (a match to watch) |
| RULES | PS1 or PC |
| HOGS PER TEAM | AS THE MAP, 1–4 (free matches only) |

START plays it; when the match ends or is aborted (Esc, ABORT) the list comes
back on the same map, with the same choices, so going through the maps one by
one is quick. Esc on the list quits.

## In the match

The match keeps all its own keys. The debug tools use the F keys:

| Key | What it does |
|-----|--------------|
| F1 | the **debug menu**: every tool below, each overlay on its own, the cheats, the animation player, the notes list, the report, the keys |
| F2 | **free camera** on/off: WASD fly where it looks, Q/E down and up, Shift four times faster, arrows or the right mouse button look around |
| F3 | **overlays** on/off (all of them; the debug menu switches them one by one) |
| F5 | pause / go on |
| F6 | one simulation step (pauses first) |
| F7 | speed: x1, x1/2, x1/4 |
| F8 | teleport the hog in play to the point at the middle of the screen (on top of a roof, not inside it) |
| F9 | write a **defect note** |
| F10 | the **notes list**: Enter flies the free camera to where the note was taken, R marks it resolved (or open again) |
| F11 | play the next animation on the hog in play (Shift+F11 the previous one) |
| F12 | screenshot, as always |

While the free camera is on, or a debug page is open, the hog in play stands
still; Enter still ends the turn.

### Overlays

- **Collision boxes** of the objects near the camera, the one looked at in red.
- **Object numbers**: the index of each object in the map's `.POG` and its model.
- **Looked-at info** (top left): the camera's position and angles, the hog in
  play, and what is at the middle of the screen (the small red cross):
  - an object: number, model, position, angles, box, type, script, presence and flags, health;
  - the ground: the tile (column and row from the map's corner, as the map audit counts them),
    its texture, orientation (flip, rotation), height, surface, water, wall and slip.
- **Crates and objectives**: what each crate holds, each objective's type and group, and its target point.
- **Hogs' state**: number, team, class, health, motion, animation and frame, `INV` when it takes no harm.

### Debug menu

Besides the overlays, the free camera, the speed and the pause:

| Entry | What it does |
|-------|--------------|
| INFINITE HEALTH | the hogs of the teams people play take no harm (the computer's can still be beaten) |
| INFINITE AMMO | no weapon is used up |
| HEALTH | the hog in play's health, in steps of 10 (never below 1) |
| ALL WEAPONS | the hog in play gets every weapon OpenHogs has |
| TELEPORT HOG TO VIEW | as F8 |
| END TURN | the next team's turn |
| COMPUTER PLAYS THIS TEAM | the computer takes over the team in play, or gives it back |
| DROP A CRATE AT VIEW | a weapon crate comes down by parachute where the camera looks; each drop holds the next weapon |
| WIN NOW / LOSE NOW | ends the match as if played to the end (results, music, campaign) |
| PLAY ANIMATION | left and right choose one of the 93 animations (number and name), Enter plays it in a loop on the hog in play; STOP ANIMATION gives the hog its own back |
| NOTES LIST, WRITE THE REPORT, KEYS | as F10, `--debug-report` and this table |

## Defect notes

F9 takes a screenshot, stops the match and opens the note form:

- **CATEGORY** (left/right): MAP / TERRAIN, OBJECT, GRAPHICS, ANIMATION, GAME EVENT,
  HUD / SCREENS, AUDIO, MULTIPLAYER, COMPUTER PLAYER, OTHER;
- **SEVERITY**: BLOCKING, OBVIOUS, MINOR;
- **TEXT**: one line typed on the keyboard (accents included).

Enter saves it, Esc throws it away; the match then goes on as before. The
form remembers the last category and severity.

With the note the game saves what it knew when F9 was pressed: map and
mission, rules, camera position and angles (free or game camera), turn, team,
the hog in play with its class, position and weapon, the object or tile at the
middle of the screen, the OpenHogs version and the screenshot.

### Where the notes go

```
debug/notes/2026-11-29-KEEP.md                 the notes taken on KEEP that day
debug/notes/screens/20261129-204105-KEEP.png   their screenshots
debug/notes/report.md                          every note together (--debug-report)
```

`debug/` sits next to the `config/` folder (like `saves/`) and is **never
committed**: the screenshots show the original game's graphics.

Each note is a Markdown section, readable as it is, with every field also in
a data block that the game reads back (the notes list, the report):

````
## #3 · OPEN · OBVIOUS · OBJECT · KEEP

the tree floats above the ground

![screenshot](screens/20261129-204105-KEEP.png)

```openhogs-note
id: 3
created: 2026-11-29 20:41:05
status: open
category: object
severity: obvious
text: the tree floats above the ground
map: KEEP
camera: 5759.6 5287.8 -6952.4 130.8 -20.0
camera-mode: free
turn: 1
team: 0
hog: 6
hog-class: grunt
hog-position: 6400.0 4800.0 -6400.0
weapon: GRENADE
looked-at: object 12 TREE3 at 100,20,300 angles 0,1024,0 ...
version: 0.1.0
```
````

The text above the data block can be edited freely; the data block is what
counts. Ids are unique across the whole folder.

### The report and the fixes

`openhogs --debug-report` (or WRITE THE REPORT in the debug menu) writes
`debug/notes/report.md`: a count of the open notes by category and severity,
then the open notes by category, the worst first, then the resolved ones.

The cycle (phase 7's *defect triage*): the report is read (Claude reads it
from the connected folder), the notes are grouped and given to the block of
work they belong to (`map-audit`, `ps1-graphics`...) or to a block of
scattered fixes, and once fixed they are marked resolved (R in the notes
list). Only text derived from the notes goes into the repository
(`docs/defects.md`, issues), never the screenshots.

## For screenshots and tests

`--debug-keys` presses keys in the match before a `--screenshot`, so the
debug tools can be pictured without a person at the keyboard:

```sh
openhogs --debug --map KEEP --seconds 2 --debug-keys F3,F2 --screenshot overlays.png
```

The logic of the debug environment (notes and their files, the note form, the
clock, the free camera, the look probe, the map list) is in the `debug`
module (`src/debug`) and unit tested; `apps/game/DebugTools` draws it and
connects it to the match; the cheats are `World::debug...` functions.
