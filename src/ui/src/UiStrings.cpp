// UiStrings.cpp - see UiStrings.h for an overview.

#include "openhogs/ui/UiStrings.h"

#include "openhogs/core/PathUtils.h"
#include "openhogs/game/Levels.h"

#include <cctype>
#include <utility>

namespace openhogs::ui {

namespace {

// Entry numbers in fetext.
constexpr std::size_t kFeYes = 6;
constexpr std::size_t kFeNo = 7;
constexpr std::size_t kFeVibrationOn = 347;   // the PlayStation's pause menu
constexpr std::size_t kFeVibrationOff = 348;
constexpr std::size_t kFePlayTraining = 141;  // before the Boot Camp (screen 39)
constexpr std::size_t kFeReallyQuitApp = 148;  // the PC's quit question (screen 43)
constexpr std::size_t kFeMainMenu = 8;
constexpr std::size_t kFeOnePlayer = 9;
constexpr std::size_t kFeMultiPlayer = 10;
constexpr std::size_t kFeOptions = 11;
constexpr std::size_t kFeQuit = 16;
constexpr std::size_t kFeVolumeControl = 74;
constexpr std::size_t kFeMode = 75;
// CREDITS: name and job in pairs (left and right column), 503 to 652.
constexpr std::size_t kFeCreditsFirst = 503, kFeCreditsLast = 652;
// CONTROLS: the actions' names (FORWARD, BACK...), 349 onwards.
constexpr std::size_t kFeControlNames = 349;
constexpr std::size_t kFeAudio = 21;     // OPTIONS (screen 2): AUDIO, CONTROLS, CREDITS
constexpr std::size_t kFeControls = 22;
constexpr std::size_t kFeCredits = 23;
constexpr std::size_t kFeOn = 307;       // VOICES ON (306 is its OFF)
constexpr std::array<std::size_t, 3> kFeSoundModes{334, 335, 336};  // MONO, STEREO, SURROUND
constexpr std::size_t kFeMaster = 76;
constexpr std::size_t kFeEffects = 77;
constexpr std::size_t kFeVoices = 78;
constexpr std::size_t kFeSelectLevel = 105;
constexpr std::size_t kFeStartGame = 134;
constexpr std::size_t kFeSelectTeam = 24;
constexpr std::size_t kFeStartMission = 50;
constexpr std::size_t kFeNewGame = 55;
constexpr std::size_t kFeLoadGame = 56;
constexpr std::size_t kFePromote = 71;
constexpr std::size_t kFeSwapPosition = 72;
constexpr std::size_t kFeRename = 73;
constexpr std::size_t kFeSaveTeam = 51;
constexpr std::size_t kFeLoadArmy = 45;
constexpr std::size_t kFeSaveArmy = 79;
constexpr std::size_t kFeNameYourPig = 52;
constexpr std::size_t kFeNameYourTeam = 57;
constexpr std::size_t kFeMissionNumber = 248;
constexpr std::size_t kFeNaughtyPigs = 747;
constexpr std::size_t kFeCareerPath = 90;
constexpr std::size_t kFeDeathMatch = 109;
constexpr std::size_t kFeSuddenDeath = 301;
constexpr std::size_t kFeOff = 332;
constexpr std::array<std::size_t, 4> kFeTeamLetters{60, 61, 62, 63};
constexpr std::size_t kFeFieldConditions = 66;
constexpr std::size_t kFePigs = 297;
constexpr std::size_t kFeTurnTime = 298;
constexpr std::size_t kFeDeathmatchLimit = 299;
constexpr std::size_t kFeSelectPig = 302;
constexpr std::size_t kFeHealth = 300;
constexpr std::size_t kFeNormal = 303;
constexpr std::size_t kFeHalf = 304;
constexpr std::size_t kFeDouble = 305;
// HEAVY WEAPONS 91, ENGINEER 92, ESPIONAGE 93, MEDIC 94, in UiStrings::careers order.
constexpr std::array<std::size_t, 4> kFeCareers{91, 94, 93, 92};
// Each nation's block: the team name, then its nine hog names.
constexpr std::array<std::size_t, 7> kFeHogNameBlocks{166, 186, 176, 216, 206, 196, 226};
constexpr std::size_t kHogNamesPerNation = 9;
constexpr std::size_t kFePlayer = 330;
constexpr std::size_t kFeCpu = 331;
constexpr std::size_t kFeBack = 350;
constexpr std::size_t kFeLoading = 465;
constexpr std::size_t kFeMusic = 648;
// Team names, in scene::characterTeams() order.
constexpr std::array<std::size_t, 7> kFeTeamNames{25, 27, 26, 30, 29, 28, 226};

// Entry numbers in gtext.
constexpr std::size_t kGtVictory = 165;
constexpr std::size_t kGtDraw = 166;
constexpr std::size_t kGtGetReady = 168;
constexpr std::size_t kGtEnemyTurn = 169;
constexpr std::size_t kGtFindsProvisions = 172;
constexpr std::size_t kGtMissionTitle = 158;
constexpr std::size_t kGtMissionResults = 187;
constexpr std::size_t kGtMissionFailed = 188;
constexpr std::size_t kGtMissionAborted = 189;
constexpr std::size_t kGtLevelComplete = 190;
constexpr std::size_t kGtSurvivalBonus = 191;
constexpr std::size_t kGtSpecialBonus = 192;
constexpr std::size_t kGtNone = 96;
constexpr std::size_t kGtBattleResults = 195;
constexpr std::size_t kGtEnemyGrilled = 196;
constexpr std::size_t kGtFriendsFried = 197;
constexpr std::size_t kGtVictoryBonus = 198;
constexpr std::size_t kGtSpecialAwards = 199;
constexpr std::size_t kGtTotal = 200;
constexpr std::size_t kGtWins = 201;
constexpr std::size_t kGtSpecialAward = 202;
constexpr std::size_t kGtFirstAward = 203;  // to 208
constexpr int kGtFirstTrainingText = 211;    // to 234
constexpr std::size_t kGtRetry = 193;
constexpr std::size_t kGtEditSquad = 194;
constexpr std::size_t kGtRip = 271;
constexpr std::size_t kGtPaused = 173;
constexpr std::size_t kGtAbortSkirmish = 180;
constexpr std::size_t kGtContinue = 181;
constexpr std::size_t kGtAreYouSure = 182;
constexpr std::size_t kGtSpeech = 175;
constexpr std::size_t kGtSpeechOn = 176;
constexpr std::size_t kGtSpeechOff = 177;
constexpr std::size_t kGtAbortMission = 179;
constexpr std::size_t kGtPauseYes = 183;
constexpr std::size_t kGtPauseNo = 184;
constexpr std::size_t kGtMasterVolume = 238;
constexpr std::size_t kGtSfxVolume = 239;
// Class names: the game names each rank; OpenHogs' classes use the rank
// their model stands for (heavy weapons -> "GUNNER").
const std::vector<std::pair<std::string, std::size_t>> kGtClassNames{
    {"ace", 78},    {"grunt", 63},    {"heavy", 64},  {"legend", 79}, {"medic", 75},
    {"sapper", 68}, {"saboteur", 70}, {"sniper", 72}, {"spy", 73}};

// The buildings' and vehicles' names, in the order of the executable's
// tables: buildings 82-88 (86, SANDBAGS, is not used), vehicles 89-95.
const std::vector<std::pair<std::string, std::size_t>> kGtObjectNames{
    {"BIG_GUN", 82},  {"M_TENT1", 83}, {"M_TENT2", 84}, {"PILLBOX", 85}, {"SHELTER", 87},
    {"TENT_S", 88},   {"AIRSHIP1", 89}, {"AMLAUNCH", 90}, {"AM_TANK", 91}, {"BOAT", 92},
    {"PP1", 93},      {"TANK", 94},    {"CARRY", 95}};

bool isBlank(const std::string& text) {
    for (const char c : text) {
        if (!std::isspace(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

// Replaces `target` with entry `index` of `table`, if there is a real one.
void take(std::string& target, const std::vector<std::string>& table, std::size_t index) {
    if (index < table.size() && !isBlank(table[index])) {
        target = table[index];
    }
}

} // namespace

std::string UiStrings::trainingText(int text) const {
    const int index = text - kGtFirstTrainingText;
    if (index < 0 || index >= static_cast<int>(trainingTexts.size())) return "";
    return trainingTexts[static_cast<std::size_t>(index)];
}

const std::string& UiStrings::teamName(int team) const {
    const auto count = static_cast<int>(teamNames.size());
    return teamNames[static_cast<std::size_t>(((team % count) + count) % count)];
}

std::string UiStrings::objectName(std::string_view model) const {
    for (const auto& [id, name] : objectNames) {
        if (id == model) return name;
    }
    return std::string(model);
}

std::string UiStrings::className(std::string_view classId) const {
    for (const auto& [id, name] : classNames) {
        if (id == classId) return name;
    }
    std::string upper(classId);
    for (char& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return upper;
}

std::string UiStrings::teamLabel(std::size_t index) const {
    if (index < teamLetters.size()) return teamLetters[index];
    return "TEAM " + std::to_string(index + 1);
}

std::string UiStrings::missionName(const game::Mission& mission) const {
    const auto found = missionNames.find(mission.nameEntry);
    return found != missionNames.end() ? found->second : "MISSION " + std::to_string(mission.number);
}

std::string UiStrings::levelName(std::string_view map) const {
    if (const auto info = game::findLevel(map)) {
        const auto found = missionNames.find(info->nameEntry);
        if (found != missionNames.end()) return found->second;
    }
    return core::toUpper(map);  // a map that is not one of the levels
}

std::string UiStrings::rankName(game::RankId rank) const {
    const auto ranks = game::allRanks();
    for (std::size_t i = 0; i < ranks.size(); ++i) {
        if (ranks[i].id == rank) {
            return i < rankNames.size() ? rankNames[i] : std::string(ranks[i].fallbackName);
        }
    }
    return {};
}

UiStrings loadUiStrings(const std::vector<std::string>& frontEndText, const std::vector<std::string>& gameText) {
    UiStrings strings;
    const auto& fe = frontEndText;
    take(strings.yes, fe, kFeYes);
    take(strings.no, fe, kFeNo);
    take(strings.vibrationOn, fe, kFeVibrationOn);
    take(strings.vibrationOff, fe, kFeVibrationOff);
    take(strings.playTraining, fe, kFePlayTraining);
    take(strings.mainMenu, fe, kFeMainMenu);
    take(strings.onePlayer, fe, kFeOnePlayer);
    take(strings.multiPlayer, fe, kFeMultiPlayer);
    take(strings.options, fe, kFeOptions);
    take(strings.quit, fe, kFeQuit);
    take(strings.reallyQuit, fe, kFeReallyQuitApp);
    take(strings.volumeControl, fe, kFeVolumeControl);
    take(strings.mode, fe, kFeMode);
    take(strings.audio, fe, kFeAudio);
    take(strings.controls, fe, kFeControls);
    take(strings.credits, fe, kFeCredits);
    take(strings.on, fe, kFeOn);
    if (fe.size() > kFeCreditsLast) {
        strings.creditRows.clear();
        for (std::size_t i = kFeCreditsFirst; i + 1 <= kFeCreditsLast; i += 2) {
            strings.creditRows.emplace_back(fe[i], fe[i + 1]);
        }
    }
    for (std::size_t i = 0; i < strings.controlNames.size(); ++i) {
        take(strings.controlNames[i], fe, kFeControlNames + i);
    }
    for (std::size_t i = 0; i < kFeSoundModes.size(); ++i) {
        take(strings.soundModes[i], fe, kFeSoundModes[i]);
    }
    take(strings.master, fe, kFeMaster);
    take(strings.effects, fe, kFeEffects);
    take(strings.voices, fe, kFeVoices);
    take(strings.selectLevel, fe, kFeSelectLevel);
    take(strings.back, fe, kFeBack);
    take(strings.loading, fe, kFeLoading);
    take(strings.music, fe, kFeMusic);
    take(strings.startGame, fe, kFeStartGame);
    take(strings.player, fe, kFePlayer);
    take(strings.cpu, fe, kFeCpu);
    take(strings.selectTeam, fe, kFeSelectTeam);
    take(strings.startMission, fe, kFeStartMission);
    take(strings.newGame, fe, kFeNewGame);
    take(strings.loadGame, fe, kFeLoadGame);
    take(strings.promote, fe, kFePromote);
    take(strings.swapPosition, fe, kFeSwapPosition);
    take(strings.rename, fe, kFeRename);
    take(strings.saveTeam, fe, kFeSaveTeam);
    take(strings.loadArmy, fe, kFeLoadArmy);
    take(strings.saveArmy, fe, kFeSaveArmy);
    take(strings.nameYourPig, fe, kFeNameYourPig);
    take(strings.nameYourTeam, fe, kFeNameYourTeam);
    take(strings.missionNumber, fe, kFeMissionNumber);
    take(strings.naughtyPigs, fe, kFeNaughtyPigs);
    take(strings.careerPath, fe, kFeCareerPath);
    take(strings.skirmish, fe, kFeDeathMatch);
    take(strings.suddenDeath, fe, kFeSuddenDeath);
    take(strings.off, fe, kFeOff);
    for (std::size_t i = 0; i < kFeTeamLetters.size(); ++i) {
        take(strings.teamLetters[i], fe, kFeTeamLetters[i]);
    }
    take(strings.fieldConditions, fe, kFeFieldConditions);
    take(strings.pigs, fe, kFePigs);
    take(strings.turnTime, fe, kFeTurnTime);
    take(strings.deathmatchLimit, fe, kFeDeathmatchLimit);
    take(strings.selectPig, fe, kFeSelectPig);
    take(strings.health, fe, kFeHealth);
    take(strings.normal, fe, kFeNormal);
    take(strings.half, fe, kFeHalf);
    take(strings.doubled, fe, kFeDouble);
    for (std::size_t i = 0; i < kFeCareers.size(); ++i) {
        take(strings.careers[i], fe, kFeCareers[i]);
    }
    for (std::size_t nation = 0; nation < kFeHogNameBlocks.size(); ++nation) {
        auto& names = strings.hogNames[nation];
        for (std::size_t i = 0; i < kHogNamesPerNation && i < names.size(); ++i) {
            take(names[i], fe, kFeHogNameBlocks[nation] + 1 + i);
        }
    }
    for (std::size_t team = 0; team < kFeTeamNames.size(); ++team) {
        take(strings.teamNames[team], fe, kFeTeamNames[team]);
    }

    const auto& gt = gameText;
    take(strings.victory, gt, kGtVictory);
    take(strings.draw, gt, kGtDraw);
    take(strings.getReady, gt, kGtGetReady);
    take(strings.enemyTurn, gt, kGtEnemyTurn);
    take(strings.findsProvisions, gt, kGtFindsProvisions);
    take(strings.missionTitle, gt, kGtMissionTitle);
    take(strings.missionResults, gt, kGtMissionResults);
    take(strings.missionFailed, gt, kGtMissionFailed);
    take(strings.missionAborted, gt, kGtMissionAborted);
    take(strings.levelComplete, gt, kGtLevelComplete);
    take(strings.survivalBonus, gt, kGtSurvivalBonus);
    take(strings.specialBonus, gt, kGtSpecialBonus);
    take(strings.none, gt, kGtNone);
    take(strings.battleResults, gt, kGtBattleResults);
    take(strings.enemyGrilled, gt, kGtEnemyGrilled);
    take(strings.friendsFried, gt, kGtFriendsFried);
    take(strings.victoryBonus, gt, kGtVictoryBonus);
    take(strings.specialAwards, gt, kGtSpecialAwards);
    take(strings.total, gt, kGtTotal);
    take(strings.wins, gt, kGtWins);
    take(strings.specialAward, gt, kGtSpecialAward);
    for (std::size_t i = 0; i < strings.awardNames.size(); ++i) {
        take(strings.awardNames[i], gt, kGtFirstAward + i);
    }
    for (std::size_t i = 0; i < strings.trainingTexts.size(); ++i) {
        take(strings.trainingTexts[i], gt, static_cast<std::size_t>(kGtFirstTrainingText) + i);
    }
    take(strings.retry, gt, kGtRetry);
    take(strings.editSquad, gt, kGtEditSquad);
    take(strings.rip, gt, kGtRip);
    // Every level's name (gtext 11 + level number): the campaign's
    // missions and the multiplayer arenas alike.
    for (const auto& info : game::allLevels()) {
        if (info.nameEntry < gt.size() && !isBlank(gt[info.nameEntry])) {
            strings.missionNames[info.nameEntry] = gt[info.nameEntry];
        }
    }
    take(strings.paused, gt, kGtPaused);
    take(strings.abortSkirmish, gt, kGtAbortSkirmish);
    take(strings.continueGame, gt, kGtContinue);
    take(strings.areYouSure, gt, kGtAreYouSure);
    take(strings.abortMission, gt, kGtAbortMission);
    take(strings.masterVolume, gt, kGtMasterVolume);
    take(strings.sfxVolume, gt, kGtSfxVolume);
    take(strings.speech, gt, kGtSpeech);
    take(strings.speechOn, gt, kGtSpeechOn);
    take(strings.speechOff, gt, kGtSpeechOff);
    take(strings.pauseYes, gt, kGtPauseYes);
    take(strings.pauseNo, gt, kGtPauseNo);
    for (const auto& rank : game::allRanks()) {
        std::string name(rank.fallbackName);
        take(name, gt, rank.textEntry);
        strings.rankNames.push_back(name);
    }
    for (auto& [id, name] : strings.classNames) {
        for (const auto& [classId, index] : kGtClassNames) {
            if (classId == id) take(name, gt, index);
        }
    }
    for (auto& [model, name] : strings.objectNames) {
        for (const auto& [objectModel, index] : kGtObjectNames) {
            if (objectModel == model) take(name, gt, index);
        }
    }
    return strings;
}

} // namespace openhogs::ui
