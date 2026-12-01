// openhogs - the game.
//
// Usage:
//   openhogs [options]
//
// Without --map the game starts on the main menu.
//
// Options:
//   --config <file>      OpenHogs configuration (default: config/openhogs.ini, also
//                        looked up next to the program; created from
//                        openhogs.default.ini the first time)
//   --version            print the version and exit
//   --game <folder>      use this game folder directly, without config or packs
//   --map <name>         skip the menus and play this map, e.g. ESTU
//   --list-maps          print the names of the maps, then exit
//   --hog <n>            hog to start with (1 = the first hog of the map; it
//                        must belong to the team that plays first)
//   --no-sound           play without sound
//   --no-intro           skip the start-up videos
//   --video <file>       with --screenshot: show this video at --seconds
//   --title              with --screenshot: show the title screen at --seconds
//   --seconds <s>        with --screenshot: let the match (or the menu) run this long first
//   --auto-walk          with --screenshot: the active hog runs forward meanwhile
//   --sight              with --screenshot: look through the rifle sight
//   --arrival <title>    with --map: open the match as a campaign mission does,
//                        the squads coming down by parachute under <title>
//   --weapon-menu        with --screenshot: open the weapon menu
//   --rules <pc|ps1>     the PC's or the PlayStation's rules (else [Game] Version)
//   --weapon <n>         with --screenshot: the active hog selects its n-th weapon (1 = first)
//   --fire-at <s>        with --screenshot: the active hog fires at s seconds
//   --computer <who>     with --map: "others" = the computer plays every team
//                        but the first, "all" = it plays every team, "none" =
//                        nobody (the player plays every team)
//   --pause              with --screenshot: show the pause menu
//   --menu-keys <keys>   with --screenshot and no --map: press these menu keys
//                        first, e.g. "down,enter" (up, down, left, right,
//                        enter, back)
//   --screenshot <file>  render the match (or the menu) to a PNG file and exit
//   --size <W>x<H>       window size in pixels (default 1280x720)
//   --debug              the debug environment: a list of every map instead of
//                        the menus, and the debug tools in the match (F1 menu,
//                        F9 defect note); see docs/debug-environment.md
//   --mission <n>        with --debug: play campaign mission n (its map, opening,
//                        objectives and a fresh squad); --map may be left out
//   --debug-report       gather every defect note into debug/notes/report.md, then exit
//   --debug-keys <keys>  with --debug and --screenshot: press these keys in the match
//                        first, by SDL name, e.g. "F3,F1" (to picture the debug tools)
//
// Files are read through the content module, so content packs
// (config/openhogs.ini) are applied unless --game is used.

#include "Application.h"

#include "openhogs/apps/GameFiles.h"
#include "openhogs/audio/AudioSettings.h"
#include "openhogs/core/IniFile.h"
#include "openhogs/core/Version.h"
#include "openhogs/debug/NoteStore.h"
#include "openhogs/game/Campaign.h"
#include "openhogs/game/GameVersion.h"
#include "openhogs/scene/MapScene.h"

// SDL_main.h turns main() into the right entry point on every platform
// (e.g. WinMain on Windows). It must be included in this file only.
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

using namespace openhogs;

namespace {

struct Options {
    std::filesystem::path configPath = "config/openhogs.ini";
    std::optional<std::filesystem::path> gameFolder;
    std::optional<std::filesystem::path> screenshotPath;
    std::optional<std::string> mapName;
    std::optional<std::size_t> hog;  // 1-based, as typed
    double seconds = 0.0;
    bool listMaps = false;
    bool sound = true;
    bool autoWalk = false;
    bool sight = false;
    std::string arrivalTitle;
    bool weaponMenu = false;
    std::optional<game::GameVersion> version;  // --rules
    std::optional<std::size_t> weaponSlot;  // 1-based, as typed
    std::optional<double> fireAt;
    bool pause = false;
    bool intro = true;
    std::optional<std::string> video;  // with --screenshot: a video to show
    bool title = false;                // with --screenshot: the title screen
    std::string computer;  // "", "others" or "all"
    std::vector<ui::MenuInput> menuKeys;
    bool debug = false;
    std::optional<int> mission;  // --mission
    bool debugReport = false;
    std::vector<std::string> debugKeys;  // --debug-keys
    int width = 1280;
    int height = 720;
};

void printUsage() {
    std::cout << "OpenHogs\n\n"
                 "Usage: openhogs [options]\n\n"
                 "  --config <file>      configuration file (default: config/openhogs.ini)\n"
                 "  --version            print the version and exit\n"
                 "  --game <folder>      read this game folder directly (no config, no packs)\n"
                 "  --map <name>         skip the menus and play this map, e.g. ESTU\n"
                 "  --list-maps          list the maps\n"
                 "  --hog <n>            hog to start with (1 = first; must be in the team that plays first)\n"
                 "  --no-sound           play without sound\n"
                 "  --no-intro           skip the start-up videos\n"
                 "  --video <file>       with --screenshot: show this video (e.g. Language/Streams/sheff.bik)\n"
                 "  --title              with --screenshot: show the title screen\n"
                 "  --seconds <s>        with --screenshot: let the match (or the menu) run this long first\n"
                 "  --auto-walk          with --screenshot: the active hog runs forward meanwhile\n"
                 "  --sight              with --screenshot: look through the rifle sight (with a gun)\n"
                 "  --arrival <title>    with --map: open the match as a campaign mission does,\n"
                 "                       the squads coming down by parachute under <title>\n"
                 "  --weapon-menu        with --screenshot: open the weapon menu\n"
                 "  --rules <pc|ps1>     the PC's or the PlayStation's rules (default: [Game] Version, else ps1)\n"
                 "  --weapon <n>         with --screenshot: the active hog selects its n-th weapon\n"
                 "  --fire-at <s>        with --screenshot: the active hog fires at s seconds\n"
                 "  --computer <who>     with --map: others (computer plays all teams but the first), all or none\n"
                 "  --pause              with --screenshot: show the pause menu\n"
                 "  --menu-keys <keys>   with --screenshot and no --map: press these menu keys first,\n"
                 "                       e.g. down,enter (up, down, left, right, enter, back)\n"
                 "  --screenshot <file>  save the match (or the menu) as a PNG image and exit\n"
                 "  --size <W>x<H>       window size (default 1280x720)\n"
                 "  --debug              debug environment: every map in a list, debug tools in the match\n"
                 "                       (F1 debug menu, F2 free camera, F9 defect note)\n"
                 "  --mission <n>        with --debug: play campaign mission n (--map may be left out)\n"
                 "  --debug-report       gather the defect notes into debug/notes/report.md and exit\n"
                 "  --debug-keys <keys>  with --debug and --screenshot: press these keys first, e.g. F3,F1\n\n"
                 "Menus: arrows or W/A/S/D move, Enter picks, Esc goes back.\n"
                 "Match: W/S or Up/Down run / walk back, A/D or Left/Right turn, Space jump,\n"
                 "Q/E weapon, R/F aim, Ctrl or X fire (hold to throw further), V or right mouse rifle sight,\n"
                 "Tab other hog (before moving), Enter end turn, left mouse turns the camera,\n"
                 "wheel zooms, Esc or P pause menu, F12 screenshot\n";
}

// "down,down,enter" -> the menu inputs; std::nullopt for an unknown key.
std::optional<std::vector<ui::MenuInput>> parseMenuKeys(const std::string& text) {
    std::vector<ui::MenuInput> inputs;
    std::size_t start = 0;
    while (start <= text.size()) {
        const auto comma = std::min(text.find(',', start), text.size());
        const std::string key = text.substr(start, comma - start);
        if (key == "up") inputs.push_back(ui::MenuInput::Up);
        else if (key == "down") inputs.push_back(ui::MenuInput::Down);
        else if (key == "left") inputs.push_back(ui::MenuInput::Left);
        else if (key == "right") inputs.push_back(ui::MenuInput::Right);
        else if (key == "enter") inputs.push_back(ui::MenuInput::Confirm);
        else if (key == "back") inputs.push_back(ui::MenuInput::Back);
        else return std::nullopt;
        start = comma + 1;
    }
    return inputs;
}

// "F3,F1" -> {"F3", "F1"}.
std::vector<std::string> splitList(const std::string& text) {
    std::vector<std::string> items;
    std::size_t start = 0;
    while (start <= text.size()) {
        const auto comma = std::min(text.find(',', start), text.size());
        if (comma > start) items.push_back(text.substr(start, comma - start));
        start = comma + 1;
    }
    return items;
}

// Presses keys in the match as if typed (SDL key names, "F3"), for
// screenshots of the debug tools.
void pressKeys(gameapp::Game& game, const std::vector<std::string>& names) {
    for (const auto& name : names) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = SDL_GetKeyFromName(name.c_str());
        event.key.scancode = SDL_GetScancodeFromName(name.c_str());
        if (event.key.key == SDLK_UNKNOWN) throw std::runtime_error("unknown key in --debug-keys: " + name);
        // A note's screenshot is not wanted here: open its form at once.
        if (game.handleEvent(event) == gameapp::GameRequest::DebugScreenshot) game.debugScreenshotTaken(false);
    }
}

bool parseSize(const std::string& text, int& width, int& height) {
    const auto split = text.find('x');
    if (split == std::string::npos) {
        return false;
    }
    width = std::stoi(text.substr(0, split));
    height = std::stoi(text.substr(split + 1));
    return width > 0 && height > 0;
}

// Returns std::nullopt when the arguments are wrong.
std::optional<Options> parseArguments(const std::vector<std::string>& args) {
    Options options;
    try {
        for (std::size_t i = 0; i < args.size(); ++i) {
            const std::string& arg = args[i];
            if (arg == "--list-maps") {
                options.listMaps = true;
                continue;
            }
            if (arg == "--no-sound") {
                options.sound = false;
                continue;
            }
            if (arg == "--auto-walk") {
                options.autoWalk = true;
                continue;
            }
            if (arg == "--sight") {
                options.sight = true;
                continue;
            }
            if (arg == "--weapon-menu") {
                options.weaponMenu = true;
                continue;
            }
            if (arg == "--pause") {
                options.pause = true;
                continue;
            }
            if (arg == "--title") {
                options.title = true;
                continue;
            }
            if (arg == "--no-intro") {
                options.intro = false;
                continue;
            }
            if (arg == "--debug") {
                options.debug = true;
                continue;
            }
            if (arg == "--debug-report") {
                options.debugReport = true;
                continue;
            }
            if (i + 1 >= args.size()) {
                return std::nullopt;
            }
            const std::string& value = args[++i];
            if (arg == "--config") {
                options.configPath = value;
            } else if (arg == "--game") {
                options.gameFolder = value;
            } else if (arg == "--map") {
                options.mapName = value;
            } else if (arg == "--arrival") {
                options.arrivalTitle = value;
            } else if (arg == "--hog") {
                options.hog = static_cast<std::size_t>(std::stoul(value));
                if (*options.hog == 0) return std::nullopt;
            } else if (arg == "--weapon") {
                options.weaponSlot = static_cast<std::size_t>(std::stoul(value));
                if (*options.weaponSlot == 0) return std::nullopt;
            } else if (arg == "--debug-keys") {
                options.debugKeys = splitList(value);
            } else if (arg == "--mission") {
                options.mission = std::stoi(value);
                if (*options.mission < 0) return std::nullopt;
            } else if (arg == "--fire-at") {
                options.fireAt = std::stod(value);
            } else if (arg == "--seconds") {
                options.seconds = std::stod(value);
            } else if (arg == "--video") {
                options.video = value;
            } else if (arg == "--screenshot") {
                options.screenshotPath = value;
            } else if (arg == "--computer") {
                if (value != "others" && value != "all" && value != "none") return std::nullopt;
                options.computer = value;
            } else if (arg == "--menu-keys") {
                const auto keys = parseMenuKeys(value);
                if (!keys) return std::nullopt;
                options.menuKeys = *keys;
            } else if (arg == "--rules") {
                options.version = game::parseGameVersion(value);
                if (!options.version) return std::nullopt;
            } else if (arg == "--size") {
                if (!parseSize(value, options.width, options.height)) return std::nullopt;
            } else {
                return std::nullopt;
            }
        }
    } catch (const std::exception&) {
        return std::nullopt;  // a number that does not parse
    }
    return options;
}

// The debug environment's notes folder: debug/notes next to the config
// folder, as saves/ is (both stay out of git).
std::filesystem::path debugNotesFolder(const std::filesystem::path& configPath) {
    return configPath.parent_path().parent_path() / "debug" / "notes";
}

int writeDebugReport(const std::filesystem::path& configPath) {
    const debug::NoteStore notes(debugNotesFolder(configPath));
    const auto all = notes.all();
    const auto path = notes.writeReport();
    std::cout << all.size() << " defect notes gathered in " << path.string() << "\n";
    return 0;
}

int runGame(Options options) {
    if (!options.gameFolder) options.configPath = apps::findConfig(options.configPath);
    if (options.debugReport) return writeDebugReport(options.configPath);
    if (options.mission && !options.debug) {
        throw std::runtime_error("--mission needs --debug");
    }
    if (options.mission && !options.mapName) {
        options.mapName = std::string(game::campaignMission(*options.mission).map);
    }
    const auto vfs = apps::openGameFiles(options.gameFolder, options.configPath);
    const auto maps = scene::listMaps(vfs);
    if (maps.empty()) {
        throw std::runtime_error("No maps found: is the game folder correct?");
    }
    if (options.listMaps) {
        for (const auto& map : maps) {
            std::cout << map << "\n";
        }
        return 0;
    }

    const bool screenshotOnly = options.screenshotPath.has_value();

    gameapp::ApplicationOptions appOptions;
    appOptions.width = options.width;
    appOptions.height = options.height;
    appOptions.hiddenWindow = screenshotOnly;
    appOptions.sound = options.sound && !screenshotOnly;
    appOptions.maps = maps;
    // The start-up videos, unless going straight to a match, a screenshot
    // or the debug environment.
    appOptions.intro = options.intro && !screenshotOnly && !options.mapName && !options.debug;
    appOptions.debug = options.debug;
    appOptions.debugNotesFolder = debugNotesFolder(options.configPath);
    // The campaign is saved next to the configuration folder: saves/campaign.ini.
    appOptions.savePath = options.configPath.parent_path().parent_path() / "saves" / "campaign.ini";
    if (!options.gameFolder) {
        const auto ini = core::IniFile::load(options.configPath);
        appOptions.volumes = audio::volumesFromIni(ini);
        appOptions.keyBindings = ui::KeyBindings::fromIni(ini);
        // Volumes and keys changed in the menus are saved back into the
        // file (not for screenshots, whose menu keys are scripted).
        if (!screenshotOnly) appOptions.configPath = options.configPath;
        const std::string version = ini.getString("Game", "Version", "ps1");
        const auto parsed = game::parseGameVersion(version);
        if (!parsed) throw std::runtime_error("[Game] Version must be pc or ps1, got " + version);
        appOptions.version = *parsed;
    }
    if (options.version) appOptions.version = *options.version;
    gameapp::Application app(vfs, appOptions);

    if (options.mapName && options.debug) {
        // Straight into a debug match; leaving it shows the map list.
        debug::DebugMatchSettings settings;
        settings.map = *options.mapName;
        settings.mission = options.mission;
        settings.rules = appOptions.version;
        // As on the map list, the computer plays every team but the first
        // unless --computer says otherwise.
        settings.computer = debug::DebugComputer::Others;
        if (options.computer == "all") settings.computer = debug::DebugComputer::All;
        if (options.computer == "none") settings.computer = debug::DebugComputer::None;
        app.startDebugMatch(settings);
    } else if (options.mapName) {
        gameapp::GameOptions gameOptions;
        gameOptions.mapName = *options.mapName;
        if (options.hog) {
            gameOptions.startHog = *options.hog - 1;
        }
        if (!options.computer.empty() && options.computer != "none") {
            auto teams = game::mapTeams(vfs, *options.mapName);
            if (options.computer == "others" && !teams.empty()) {
                teams.erase(teams.begin());
            }
            gameOptions.computerTeams = teams;
        }
        gameOptions.missionTitle = options.arrivalTitle;
        if (screenshotOnly) {
            gameOptions.autoWalk = options.autoWalk;
            gameOptions.autoSight = options.sight;
            gameOptions.openWeaponMenu = options.weaponMenu;
            gameOptions.autoFireAt = options.fireAt;
            if (options.weaponSlot) gameOptions.autoWeaponSlot = *options.weaponSlot - 1;
        }
        app.startMatch(gameOptions);
    }

    if (!screenshotOnly) {
        app.run();
        return 0;
    }
    if (options.video) {
        app.playCutscenes({*options.video});
        app.advanceCutscenes(options.seconds);
    } else if (options.title) {
        app.showTitle(options.seconds);
    } else if (auto* game = app.game()) {
        game->simulate(options.seconds);
        pressKeys(*game, options.debugKeys);
        if (options.pause) game->pause();
    } else {
        app.sendMenuInputs(options.menuKeys);
        if (auto* started = app.game()) {
            started->simulate(options.seconds);
        } else {
            app.advanceMenus(options.seconds);
        }
    }
    app.saveScreenshot(*options.screenshotPath);
    std::cout << "Saved " << options.screenshotPath->string() << "\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    const std::vector<std::string> args(argv + 1, argv + argc);
    if (!args.empty() && args[0] == "--version") {
        std::cout << "OpenHogs " << core::kVersion << "\n";
        return 0;
    }
    const auto options = parseArguments(args);
    if (!options || (!args.empty() && args[0] == "--help")) {
        printUsage();
        return options ? 0 : 1;
    }

    try {
        return runGame(*options);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
}
