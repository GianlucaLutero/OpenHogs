// DebugLauncher.cpp - see DebugLauncher.h for an overview.

#include "openhogs/debug/DebugLauncher.h"

#include "openhogs/core/PathUtils.h"
#include "openhogs/formats/MapObjects.h"
#include "openhogs/game/Campaign.h"
#include "openhogs/game/Levels.h"

#include <cstdio>
#include <exception>

namespace openhogs::debug {

namespace {

// Ids of the settings page's items.
enum SettingsItem { kMode = 1, kComputer, kRules, kHogs, kStart, kBack };

// Left / right on the map list jump this many maps.
constexpr int kMapPageJump = 10;

std::string skyName(game::SkyType sky) {
    using game::SkyType;
    switch (sky) {
    case SkyType::Cold: return "COLD";
    case SkyType::Desert: return "DESERT";
    case SkyType::Night1: return "NIGHT 1";
    case SkyType::Night2: return "NIGHT 2";
    case SkyType::Night3: return "NIGHT 3";
    case SkyType::Ominous: return "OMINOUS";
    case SkyType::Sunny: return "SUNNY";
    case SkyType::Sunrise: return "SUNRISE";
    case SkyType::Sunset: return "SUNSET";
    case SkyType::Toy: return "TOY";
    case SkyType::Space: return "SPACE";
    }
    return "";
}

std::string missionLabel(int mission) {
    if (mission == game::kBootCampMission) return "BOOT CAMP";
    char text[16];
    std::snprintf(text, sizeof text, "MISSION %02d", mission);
    return text;
}

// "M07  SUNNY  212 OBJECTS": the map list's right-hand column.
std::string mapDetail(const DebugMapInfo& map) {
    std::string detail;
    if (map.mission) {
        char text[8];
        std::snprintf(text, sizeof text, "M%02d  ", *map.mission);
        detail += text;
    }
    if (!map.sky.empty()) detail += map.sky + "  ";
    detail += std::to_string(map.objects) + " OBJECTS";
    return detail;
}

ui::MenuItem choice(int id, std::string label, std::vector<std::string> choices, int value) {
    ui::MenuItem item;
    item.id = id;
    item.label = std::move(label);
    item.kind = ui::MenuItem::Kind::Choice;
    item.choices = std::move(choices);
    item.value = std::min(value, static_cast<int>(item.choices.size()) - 1);
    return item;
}

ui::MenuItem action(int id, std::string label) {
    ui::MenuItem item;
    item.id = id;
    item.label = std::move(label);
    return item;
}

// The order of the COMPUTER choices: the usual test first.
constexpr DebugComputer kComputerChoices[] = {DebugComputer::Others, DebugComputer::None, DebugComputer::All};

} // namespace

std::optional<int> campaignMissionOn(std::string_view map) {
    const std::string wanted = core::toUpper(map);
    if (core::toUpper(game::campaignMission(game::kBootCampMission).map) == wanted) return game::kBootCampMission;
    for (const auto& mission : game::campaignMissions()) {
        if (core::toUpper(mission.map) == wanted) return mission.number;
    }
    return std::nullopt;
}

std::vector<DebugMapInfo> describeMaps(const core::VirtualFileSystem& vfs, const std::vector<std::string>& maps) {
    std::vector<DebugMapInfo> described;
    for (const auto& name : maps) {
        DebugMapInfo info;
        info.name = name;
        info.mission = campaignMissionOn(name);
        if (const auto level = game::findLevel(name)) info.sky = skyName(level->sky);
        try {
            const std::string objects = "maps/" + core::toLower(name) + ".pog";
            if (vfs.exists(objects)) info.objects = formats::parseMapObjects(vfs.readFile(objects)).size();
        } catch (const std::exception&) {
            info.objects = 0;  // listed anyway: trying it shows what is wrong
        }
        described.push_back(std::move(info));
    }
    return described;
}

DebugLauncher::DebugLauncher(std::vector<DebugMapInfo> maps, game::GameVersion rules)
    : maps_(std::move(maps)), rulesChoice_(rules == game::GameVersion::PlayStation ? 0 : 1) {
    std::vector<ui::MenuItem> items;
    for (std::size_t i = 0; i < maps_.size(); ++i) {
        ui::MenuItem item = action(static_cast<int>(i), maps_[i].name);
        item.detail = mapDetail(maps_[i]);
        items.push_back(std::move(item));
    }
    mapMenu_ = ui::Menu("DEBUG: CHOOSE A MAP (" + std::to_string(maps_.size()) + ")", std::move(items));
}

void DebugLauncher::showMaps(const std::string& selectedMap) {
    page_ = Page::Maps;
    for (std::size_t i = 0; i < maps_.size(); ++i) {
        if (core::toUpper(maps_[i].name) == core::toUpper(selectedMap)) mapMenu_.select(static_cast<int>(i));
    }
}

void DebugLauncher::openSettings(std::size_t mapIndex) {
    chosenMap_ = mapIndex;
    page_ = Page::Settings;
    const auto& map = maps_[mapIndex];
    std::vector<std::string> modes{"FREE MATCH"};
    if (map.mission) modes.push_back(missionLabel(*map.mission));
    if (!map.mission) modeChoice_ = 0;  // this map has no mission to play

    std::vector<ui::MenuItem> items;
    items.push_back(choice(kMode, "MODE", modes, modeChoice_));
    items.push_back(choice(kComputer, "COMPUTER", {"ALL BUT THE FIRST TEAM", "NONE", "ALL TEAMS"}, computerChoice_));
    items.push_back(choice(kRules, "RULES", {"PS1", "PC"}, rulesChoice_));
    std::vector<std::string> hogs{"AS THE MAP"};
    for (int n = 1; n <= kMostHogsPerTeam; ++n) hogs.push_back(std::to_string(n));
    ui::MenuItem hogsItem = choice(kHogs, "HOGS PER TEAM", hogs, hogsChoice_);
    hogsItem.enabled = modeChoice_ == 0;  // a mission deploys its own squad
    items.push_back(std::move(hogsItem));
    items.push_back(action(kStart, "START"));
    items.push_back(action(kBack, "BACK"));
    settingsMenu_ = ui::Menu(map.name, std::move(items));
    settingsMenu_.select(kStart);
}

DebugMatchSettings DebugLauncher::currentSettings() const {
    DebugMatchSettings settings;
    const auto& map = maps_[chosenMap_];
    settings.map = map.name;
    if (modeChoice_ == 1 && map.mission) settings.mission = map.mission;
    settings.computer = kComputerChoices[computerChoice_];
    settings.rules = rulesChoice_ == 0 ? game::GameVersion::PlayStation : game::GameVersion::Pc;
    settings.hogsPerTeam = settings.mission ? 0 : hogsChoice_;
    return settings;
}

std::vector<std::string> DebugLauncher::lines() const {
    if (page_ != Page::Settings) return {};
    const auto& map = maps_[chosenMap_];
    std::vector<std::string> lines;
    lines.push_back(map.mission ? "CAMPAIGN: " + missionLabel(*map.mission) : "NOT IN THE CAMPAIGN");
    lines.push_back((map.sky.empty() ? std::string("NO LEVEL SKY") : "SKY: " + map.sky) + ", " +
                    std::to_string(map.objects) + " OBJECTS");
    return lines;
}

DebugLauncher::Result DebugLauncher::handle(ui::MenuInput input) {
    Result result;
    if (page_ == Page::Maps) {
        if (maps_.empty()) {
            if (input == ui::MenuInput::Back) result.type = Result::Type::Quit;
            return result;
        }
        if (input == ui::MenuInput::Left || input == ui::MenuInput::Right) {
            // A long list: left and right page through it.
            const auto step = input == ui::MenuInput::Right ? ui::MenuInput::Down : ui::MenuInput::Up;
            for (int i = 0; i < kMapPageJump; ++i) mapMenu_.handle(step);
            result.type = Result::Type::Moved;
            return result;
        }
        const auto response = mapMenu_.handle(input);
        switch (response.type) {
        case ui::MenuResponse::Type::Activated:
            openSettings(static_cast<std::size_t>(response.itemId));
            result.type = Result::Type::Changed;
            break;
        case ui::MenuResponse::Type::Back: result.type = Result::Type::Quit; break;
        case ui::MenuResponse::Type::Moved: result.type = Result::Type::Moved; break;
        default: break;
        }
        return result;
    }

    const auto response = settingsMenu_.handle(input);
    switch (response.type) {
    case ui::MenuResponse::Type::Changed: {
        const int value = settingsMenu_.item(response.itemId).value;
        if (response.itemId == kMode) modeChoice_ = value;
        if (response.itemId == kComputer) computerChoice_ = value;
        if (response.itemId == kRules) rulesChoice_ = value;
        if (response.itemId == kHogs) hogsChoice_ = value;
        if (response.itemId == kMode) {
            openSettings(chosenMap_);  // HOGS PER TEAM is only for free matches
            settingsMenu_.select(kMode);
        }
        result.type = Result::Type::Changed;
        break;
    }
    case ui::MenuResponse::Type::Activated:
        if (response.itemId == kStart) {
            result.type = Result::Type::Start;
            result.settings = currentSettings();
        } else {
            showMaps();
            result.type = Result::Type::Changed;
        }
        break;
    case ui::MenuResponse::Type::Back:
        showMaps();
        result.type = Result::Type::Changed;
        break;
    case ui::MenuResponse::Type::Moved: result.type = Result::Type::Moved; break;
    case ui::MenuResponse::Type::None: break;
    }
    return result;
}

} // namespace openhogs::debug
