# openhogs-mapaudit: runs the map audit (src/tools/mapaudit) on the maps
# and writes the reports; with --gallery it also renders five views of
# each map through a hidden OpenGL window.

add_executable(openhogs-mapaudit main.cpp)

target_link_libraries(openhogs-mapaudit PRIVATE
    OpenHogs::mapaudit
    OpenHogs::render
    OpenHogs::app_common
    SDL3::SDL3)
openhogs_set_warnings(openhogs-mapaudit)
