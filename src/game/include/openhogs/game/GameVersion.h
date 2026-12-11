// GameVersion.h
//
// Which release of Hogs of War a match follows where the PC and the
// PlayStation versions differ (docs/formats/executable.md, "Differences
// between versions"; the Hogs of War Wiki's single-player page):
//
//   - on the PlayStation the computer's hogs walk to better places before
//     they shoot; on PC they never walk (part of the AI code was missing
//     from the PC port, as one of its developers said);
//   - the PlayStation loops a team's tune through its turn; the PC plays
//     it once;
//   - only the PlayStation has the hard mode: after the campaign is won it
//     starts again from mission 1 with every enemy one rank higher, and
//     ends with a second film (FMV 09, an empty file on PC);
//   - how the match is drawn (docs/formats/executable-ps1.md): the
//     PlayStation has no distance fog (its code never sets the GTE's far
//     colour), draws falling snow and rain over the screen (the PC's
//     weather routine is empty), and has no toy or space sky, so five
//     levels take another sky there; its water is a deeper blue;
//   - the HUD (block 31): the PlayStation shows no team strength tube at
//     the start of a round and has a VIBRATION line in its pause menu.
//
// The PlayStation rules are the default, as the owner chose (decision 136).
// Settings: [Game] Version = pc or ps1 (config/openhogs.ini).

#pragma once

#include <optional>
#include <string_view>

namespace openhogs::game {

enum class GameVersion { Pc, PlayStation };

struct VersionRules {
    bool computerWalks = false;
    bool turnTuneLoops = false;
    bool hardMode = false;
    bool distanceFog = true;        // the PC's afSetFog fog
    bool screenWeather = false;     // snow and rain drawn over the screen
    bool playStationSkies = false;  // LevelInfo::playStationSky instead of sky
    bool playStationWater = false;  // scene::kPlayStationWaterColour
    bool playStationCamera = false;  // game::kPlayStationCamera: farther and higher, trailing more
    bool teamStrengthBox = true;    // the big tube with the teams' strength at each round
    bool pauseVibration = false;    // the pause menu's (greyed) VIBRATION line
};

VersionRules versionRules(GameVersion version);

// "pc" or "ps1" (any case); empty for anything else.
std::optional<GameVersion> parseGameVersion(std::string_view text);

} // namespace openhogs::game
