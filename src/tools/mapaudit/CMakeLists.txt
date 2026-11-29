# mapaudit: checks how the original maps are built (objects floating or
# sunk, missing models, broken model triangles, the terrain's orientations
# and water) and writes a report per map. The logic is a library, unit
# tested; the openhogs-mapaudit program (src/apps/mapaudit) runs it and can
# render a gallery of each map.

add_library(openhogs_mapaudit STATIC
    src/MapAudit.cpp)
add_library(OpenHogs::mapaudit ALIAS openhogs_mapaudit)

target_include_directories(openhogs_mapaudit PUBLIC include)
target_link_libraries(openhogs_mapaudit PUBLIC OpenHogs::core OpenHogs::formats OpenHogs::scene OpenHogs::game)
openhogs_set_warnings(openhogs_mapaudit)
