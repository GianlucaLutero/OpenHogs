@echo off
rem Starts PCSX-Redux on the Hogs of War disc with the OpenHogs probe script.
rem Edit the three paths below for your computer, then double-click this file.
rem Commands are then written to C:\PS1\out\cmd.txt (see openhogs_probe.lua and
rem tools/ps1/README.md). Start it once: a second emulator would take over.
set REDUX=C:\PS1\pcsx-redux\pcsx-redux.exe
set DISC=C:\PS1\disc\Hogs of War (Europe).cue
set SCRIPT=C:\PS1\scripts\openhogs_probe.lua
mkdir C:\PS1\out 2>nul
mkdir C:\PS1\states 2>nul
rem -interpreter: the dynarec stopped with "Unknown instruction for dynarec"
rem while a mission loaded after a poke; the interpreter is slower but safe.
start "" "%REDUX%" -interpreter -iso "%DISC%" -run -dofile "%SCRIPT%"
