// DebugLauncher.h
//
// The debug environment's start page (`openhogs --debug`): every map of
// the game in one list, and a few quick choices before playing it.
//
//     DEBUG: CHOOSE A MAP (61)
//       BOOM        M07  SUNNY     212 objects
//       BRIDGE      M03  SUNSET    148 objects
//       ...
//
//     KEEP                              (Enter on a map)
//       MODE       < FREE MATCH | MISSION 07 >
//       COMPUTER   < ALL BUT THE FIRST TEAM | NONE | ALL TEAMS >
//       RULES      < PS1 | PC >
//       HOGS       < AS THE MAP | 1 | 2 | 3 | 4 >
//       START
//
// MISSION plays the map as the campaign mission it belongs to: its opening
// by parachute, its turn time, objectives and a fresh squad. A FREE MATCH
// plays the map's own hogs. Like the other menus, this is only state and
// rules; the game draws it.

#pragma once

#include "openhogs/core/VirtualFileSystem.h"
#include "openhogs/game/GameVersion.h"
#include "openhogs/ui/Menu.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace openhogs::debug {

// What the map list says about a map.
struct DebugMapInfo {
    std::string name;            // "KEEP"
    std::optional<int> mission;  // the campaign mission played on it (0 = Boot Camp)
    std::string sky;             // "SUNNY"; empty for maps that are not levels
    std::size_t objects = 0;     // objects in its .POG
};

// Reads what the list shows for each map (the .POG of each). A map that
// cannot be read is listed with 0 objects rather than left out, so the
// tester can still try it and note the problem.
std::vector<DebugMapInfo> describeMaps(const core::VirtualFileSystem& vfs, const std::vector<std::string>& maps);

// The campaign mission played on a map (case-insensitive), if any.
std::optional<int> campaignMissionOn(std::string_view map);

// Who the computer plays for in a debug match.
enum class DebugComputer {
    Others,  // every team but the first (the usual test: the player against the computer)
    None,    // nobody: the tester plays every team
    All,     // every team: a match to watch
};

struct DebugMatchSettings {
    std::string map;
    std::optional<int> mission;  // play it as this campaign mission
    DebugComputer computer = DebugComputer::Others;
    game::GameVersion rules = game::GameVersion::PlayStation;
    int hogsPerTeam = 0;         // free matches: 0 = as the map places them
};

class DebugLauncher {
public:
    enum class Page { Maps, Settings };

    struct Result {
        enum class Type { None, Moved, Changed, Start, Quit };
        Type type = Type::None;
        DebugMatchSettings settings;  // Start: what to play
    };

    // The largest HOGS choice (the most a map has per team is four).
    static constexpr int kMostHogsPerTeam = 4;

    DebugLauncher(std::vector<DebugMapInfo> maps, game::GameVersion rules);

    Result handle(ui::MenuInput input);

    Page page() const { return page_; }
    // The menu shown now (the map list or the settings).
    const ui::Menu& menu() const { return page_ == Page::Maps ? mapMenu_ : settingsMenu_; }
    // Lines under the settings' title: what is known of the chosen map.
    std::vector<std::string> lines() const;

    // Back to the map list with this map selected (after a match).
    void showMaps(const std::string& selectedMap = {});

    const std::vector<DebugMapInfo>& maps() const { return maps_; }

private:
    void openSettings(std::size_t mapIndex);
    DebugMatchSettings currentSettings() const;

    std::vector<DebugMapInfo> maps_;
    Page page_ = Page::Maps;
    ui::Menu mapMenu_;
    ui::Menu settingsMenu_;
    std::size_t chosenMap_ = 0;
    // The settings are kept from one map to the next: a tester going
    // through the maps one by one sets them once.
    int computerChoice_ = 0;
    int rulesChoice_ = 0;
    int hogsChoice_ = 0;
    int modeChoice_ = 0;
};

} // namespace openhogs::debug
