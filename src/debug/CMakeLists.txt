# debug: the logic of the debug environment (`openhogs --debug`), with no
# drawing or window code, so it can be unit tested. The game application
# (apps/game/DebugTools) draws it and connects it to the match.
#
#   DefectNote    - a defect note: category, severity, text and the game's context; Markdown files
#   NoteStore     - the notes folder (debug/notes/): adding, listing, resolving, the report
#   NoteForm      - the F9 form for writing a note in the game
#   TimeControl   - pause, slow motion and single steps of the match
#   FreeCamera    - the camera that flies anywhere, away from the hog
#   LookProbe     - what is at the middle of the screen: an object or a tile
#   DebugLauncher - the start page: every map, and the quick choices before playing

add_library(openhogs_debug STATIC
    src/DebugLauncher.cpp
    src/DefectNote.cpp
    src/FreeCamera.cpp
    src/LookProbe.cpp
    src/NoteForm.cpp
    src/NoteStore.cpp
    src/TimeControl.cpp)
add_library(OpenHogs::debug ALIAS openhogs_debug)

target_include_directories(openhogs_debug PUBLIC include)
target_link_libraries(openhogs_debug PUBLIC OpenHogs::core OpenHogs::formats OpenHogs::game OpenHogs::ui)
openhogs_set_warnings(openhogs_debug)
