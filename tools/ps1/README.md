# Studying the PlayStation version

OpenHogs takes no data from the PlayStation disc for the game itself, but
the `ps1` rules (`[Game] Version = ps1`) should behave like the
PlayStation. These tools show how: they unpack the PlayStation's code for
Ghidra, pair its functions with the PC's, compare the data tables, and
drive the PCSX-Redux emulator from text files. What was found with them is
in [`docs/formats/executable-ps1.md`](../../docs/formats/executable-ps1.md).

> **Never commit what these tools produce.** The unpacked code, memory
> images, Ghidra projects, decompiled text, RAM dumps, screenshots and
> save states all come from the game, which belongs to its owners. Keep
> them outside the repository (the examples use `/tmp` and `C:\PS1`).

You need your own European disc image (SLES-01041, track 1 as a raw
`.bin`), Python 3, Ghidra 11.4 (see `tools/ghidra/README.md`) and, for
the emulator, [PCSX-Redux](https://github.com/grumpycoders/pcsx-redux).

## 1. Unpack the code

The executable `SLES_010.41` is only a loader; the game is packed in
`TIMS/GAMETIM2.MAD`, `FE/ALLMOD.MAD` and `AUDIO/E3SOUNDS.BIN`.

```sh
python3 tools/ps1/extract_modules.py "Hogs of War (Europe) (Track 1).bin" /tmp/ps1
```

It writes the executable, the three unpacked modules and two memory
images loaded at 0x80010000: `game_image.bin` (the match) and
`fe_image.bin` (the menus).

## 2. Analyse them with Ghidra

```sh
GHIDRA=/tmp/ghidra/ghidra_11.4.2_PUBLIC
mkdir -p /tmp/ps1/proj
"$GHIDRA/support/analyzeHeadless" /tmp/ps1/proj ps1 \
    -import /tmp/ps1/game_image.bin -loader BinaryLoader \
    -loader-baseAddr 0x80010000 -processor "MIPS:LE:32:default" \
    -scriptPath "tools/ps1;tools/ghidra" -preScript SeedPs1.java \
    -postScript export_decompiled.py /tmp/ps1/game_decompiled.c
```

A raw image has no symbols, so `SeedPs1.java` first sets `gp`
(0x8002B500), marks the entry point and creates a function at every `jal`
target and at every pointer to a stack-frame prologue (C++ virtual
tables). About 1,500 functions are found in the match image. The same
command with `fe_image.bin` analyses the menus.

## 3. Pair the functions with the PC's

With the PC listing made as in `tools/ghidra/README.md`:

```sh
python3 tools/ps1/map_functions.py /tmp/ps1/game_decompiled.c \
    /tmp/ps1/game_image.bin /tmp/hogs_decompiled.c /tmp/ps1/pairs.tsv
```

Functions sharing their debug messages are paired, then the pairs are
extended to the functions they call in the same order.

## 4. Compare the data tables

```sh
python3 tools/ps1/compare_tables.py warhogs_.exe /tmp/ps1/game_image.bin
```

Mission order, turn times, level properties, weapons and ammunition,
field by field.

## 5. Drive the emulator

`emulator/openhogs_probe.lua` runs inside PCSX-Redux and obeys commands
written to `C:\PS1\out\cmd.txt`, one per line:

| Command | Does |
|---------|------|
| `press CROSS+UP 4` | hold buttons (SELECT, START, UP, RIGHT, DOWN, LEFT, L1, L2, R1, R2, TRIANGLE, CIRCLE, CROSS, SQUARE) for 4 frames |
| `wait 50` | let 50 frames pass |
| `ram NAME` | write the 2 MiB of RAM to `out\NAME.ram` |
| `shot NAME` | write the screen to `out\NAME.shot` (`probe.py png NAME` makes a PNG) |
| `save NAME` / `load NAME` | save or load `C:\PS1\states\NAME.sstate` |
| `watch NAME ADDR BYTES EVERY` | append that memory, in hex, to `out\NAME.csv` every EVERY frames |
| `unwatch NAME` | stop it |
| `until ADDR VALUE FRAMES [BUTTON]` | wait until the word at ADDR is VALUE (hex), `nonzero` or a RAM `pointer`, tapping BUTTON every 30 frames |
| `poke ADDR BYTES` | write bytes (hex) into RAM, e.g. `poke 8002B5D1 05` for campaign mission 5 |
| `reload` | run the edited script again, without restarting the emulator |
| `quit` | close the emulator |

1. Copy `emulator/openhogs_probe.lua` to `C:\PS1\scripts\` and
   `emulator/run-probe.bat` to `C:\PS1\`; edit the three paths at the top
   of the batch file.
2. Double-click `run-probe.bat` **once**. If a second emulator is started,
   only the newer one obeys (`out\owner.txt`).
3. Send commands, from the same computer or any shell that sees
   `C:\PS1\out`:

```sh
python3 tools/ps1/emulator/probe.py C:/PS1/out run "press START 4" "wait 100" "shot title"
python3 tools/ps1/emulator/probe.py C:/PS1/out png title
```

A campaign mission's state, from the squad page of a new campaign saved
as `squad-new` (mission 5 here):

```text
load squad-new
poke 8002B5D1 05
until 800F6F08 pointer 6000 CROSS
wait 30
press CROSS 4
until 80029180 nonzero 3000
save mission-05
```

`out\status.txt` shows the frame count and the commands waiting;
`out\log.txt` lists each command done, with the frame it ran at.

Useful addresses (European release, checked in RAM): the game clock in
hundredths of a second at 0x80029180; the match object pointer at
0x800F6F08 (turn mode at +0x4B0, turn time at +0x42C, the team in play at
+0x49C, whose hog is at +0xC); in a hog, the position record's pointer at
+0x14 (x, height, z as int32) and the health × 128 at +0x5C; the campaign
mission number at 0x8002B5D1. More in `docs/formats/executable-ps1.md`.
