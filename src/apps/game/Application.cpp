// Application.cpp - see Application.h for an overview.

#include "Application.h"

#include "MenuControls.h"

#include "openhogs/game/BattleAwards.h"
#include "openhogs/game/Cutscenes.h"
#include "openhogs/game/FieldConditions.h"
#include "openhogs/game/MatchSounds.h"

#include "openhogs/audio/AudioSettings.h"
#include "openhogs/core/IniFile.h"
#include "openhogs/render/GlObjects.h"
#include "openhogs/ui/BattleResultsPage.h"

#include <SDL3/SDL.h>
#include <glad/gl.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>

namespace openhogs::gameapp {

namespace {

constexpr glm::vec4 kMenuShade{0.0f, 0.0f, 0.0f, 0.35f};  // darkens the map behind the menus
constexpr float kLoadingY = 220.0f;
constexpr std::size_t kMapListRows = 9;  // the level list scrolls beyond this
constexpr std::size_t kLauncherRows = 16;  // the debug map list shows more at once

} // namespace

ui::VolumeLevels toVolumeLevels(const audio::Volumes& volumes) {
    const auto level = [](float volume) { return static_cast<int>(std::lround(volume * ui::kMaxVolumeLevel)); };
    ui::VolumeLevels levels{level(volumes.master), level(volumes.effects), level(volumes.speech), level(volumes.music)};
    levels.mode = static_cast<ui::SoundModeChoice>(volumes.mode);  // same order
    return levels;
}

audio::Volumes toVolumes(const ui::VolumeLevels& levels) {
    const auto volume = [](int level) { return static_cast<float>(level) / ui::kMaxVolumeLevel; };
    audio::Volumes volumes;
    volumes.master = volume(levels.master);
    volumes.effects = volume(levels.effects);
    volumes.speech = volume(levels.speech);
    volumes.music = volume(levels.music);
    volumes.mode = static_cast<audio::SoundMode>(levels.mode);
    return volumes;
}

audio::Volumes mergeMenuVolumes(const audio::Volumes& loaded, const ui::VolumeLevels& levels) {
    const ui::VolumeLevels loadedLevels = toVolumeLevels(loaded);
    const audio::Volumes chosen = toVolumes(levels);
    audio::Volumes merged = loaded;
    if (levels.master != loadedLevels.master) merged.master = chosen.master;
    if (levels.effects != loadedLevels.effects) merged.effects = chosen.effects;
    if (levels.speech != loadedLevels.speech) merged.speech = chosen.speech;
    merged.mode = chosen.mode;
    return merged;
}

Application::Application(const core::VirtualFileSystem& vfs, ApplicationOptions options)
    : vfs_(vfs), maps_(std::move(options.maps)), width_(options.width), height_(options.height),
      window_("OpenHogs", options.width, options.height, options.hiddenWindow), savePath_(options.savePath),
      versionRules_(game::versionRules(options.version)), configPath_(options.configPath),
      loadedVolumes_(options.volumes), debug_(options.debug), debugNotesFolder_(options.debugNotesFolder) {
    sounds_ = options.sound ? std::make_unique<SoundPlayer>(vfs, options.volumes) : std::make_unique<SoundPlayer>();
    gamepads_ = std::make_unique<Gamepads>();
    interface_ = std::make_unique<Interface>(vfs);
    frontEnd_ = std::make_unique<ui::FrontEnd>(interface_->strings(), maps_, toVolumeLevels(options.volumes),
                                               options.keyBindings);
    frontEnd_->setSavedCampaign(CampaignSession::hasSave(savePath_));
    campaign_ = std::make_unique<CampaignSession>(vfs, *interface_, savePath_, versionRules_);

    if (options.intro) {
        playCutscenes(game::introCutscenes());
        // Then the title, as the executable shows it the first time the
        // front end is entered (FUN_0045cfd0).
        title_ = std::make_unique<TitleScreen>(vfs);
        if (!title_->available()) title_.reset();
    }

    // The original front end's pictures; its background is behind the menus.
    pictures_ = std::make_unique<FrontEndPictures>(vfs);
    background_ = std::make_unique<MenuBackground>(*pictures_);
    originalMenu_ = std::make_unique<OriginalMenuView>(*pictures_, interface_->menuFont(), interface_->bigFont());
    originalMenu_->setCredits(interface_->strings().creditRows);
    menuModels_ = std::make_unique<MenuModels>(vfs_);
    if (debug_) launcher_ = std::make_unique<debug::DebugLauncher>(debug::describeMaps(vfs_, maps_), options.version);
}

Application::~Application() {
    // Explicit order: the match and the GPU resources go before the
    // window's OpenGL context (members are destroyed in reverse order, this
    // only makes it obvious).
    cutscenes_.reset();
    title_.reset();
    game_.reset();
    gamepads_.reset();
    campaign_.reset();
    frontEnd_.reset();
    menuModels_.reset();
    originalMenu_.reset();
    background_.reset();
    pictures_.reset();
    interface_.reset();
}

void Application::drawLoading() {
    // One frame with "LOADING, PLEASE WAIT." while a map loads (a second or
    // two), so the game does not look frozen.
    window_.sizeInPixels(width_, height_);
    glViewport(0, 0, width_, height_);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    auto& ui = interface_->renderer();
    ui.begin(width_, height_);
    interface_->drawBanner(interface_->strings().loading, kLoadingY);
    ui.end();
    window_.swap();
}

void Application::startMatch(const GameOptions& options) {
    drawLoading();
    game_.reset();  // free the previous match first
    GameOptions withRules = options;
    withRules.versionRules = versionRules_;
    withRules.keyBindings = frontEnd_->keyBindings();
    game_ = std::make_unique<Game>(vfs_, withRules, *interface_, *sounds_, *gamepads_);
    originalMenu_->reset();  // back in the menus, the panel drops in again
}

void Application::startDebugMatch(const debug::DebugMatchSettings& settings) {
    GameOptions options;
    if (settings.mission) {
        // The mission as the campaign plays it, with a fresh squad of the
        // first nation.
        const auto& strings = interface_->strings();
        const game::Campaign campaign(0, strings.hogNames.front());
        options = CampaignSession::optionsForMission(vfs_, strings, campaign, *settings.mission,
                                                     std::make_shared<std::size_t>(0));
    } else {
        options.mapName = settings.map;
        game::FieldConditions conditions;
        conditions.hogsPerTeam = settings.hogsPerTeam;
        options.prepareHogs = [conditions](std::vector<game::Hog>& hogs) { game::applyFieldConditions(hogs, conditions); };
    }
    // Who the computer plays for, whatever the mission says.
    auto teams = game::mapTeams(vfs_, options.mapName);
    switch (settings.computer) {
    case debug::DebugComputer::Others:
        if (!teams.empty()) teams.erase(teams.begin());
        options.computerTeams = teams;
        break;
    case debug::DebugComputer::All: options.computerTeams = teams; break;
    case debug::DebugComputer::None: options.computerTeams.clear(); break;
    }
    versionRules_ = game::versionRules(settings.rules);
    options.debug = DebugSession{debugNotesFolder_, settings.mission,
                                 settings.rules == game::GameVersion::Pc ? "pc" : "ps1"};
    startMatch(options);
}

bool Application::handleLauncherInput(ui::MenuInput input) {
    const auto result = launcher_->handle(input);
    switch (result.type) {
    case debug::DebugLauncher::Result::Type::Moved: playMenuSound(*sounds_, ui::MenuSound::Move); break;
    case debug::DebugLauncher::Result::Type::Changed: playMenuSound(*sounds_, ui::MenuSound::Select); break;
    case debug::DebugLauncher::Result::Type::Start:
        playMenuSound(*sounds_, ui::MenuSound::Select);
        try {
            startDebugMatch(result.settings);
        } catch (const std::exception& error) {
            // A broken map is exactly what the debug environment is for:
            // say so and stay on the list.
            std::cerr << "Error: cannot start " << result.settings.map << ": " << error.what() << "\n";
            game_.reset();
        }
        break;
    case debug::DebugLauncher::Result::Type::Quit: return false;
    case debug::DebugLauncher::Result::Type::None: break;
    }
    return true;
}

void Application::playCutscenes(std::vector<std::string> paths) {
    cutscenes_ = std::make_unique<CutscenePlayer>(vfs_, *sounds_, std::move(paths));
    if (cutscenes_->finished()) cutscenes_.reset();
}

void Application::advanceCutscenes(double seconds) {
    // In steps of a frame, as a running game would.
    constexpr double kStep = 1.0 / 25.0;
    for (double done = 0.0; cutscenes_ && done < seconds; done += kStep) {
        if (!cutscenes_->update(kStep)) cutscenes_.reset();
    }
}

void Application::showTitle(double seconds) {
    title_ = std::make_unique<TitleScreen>(vfs_);
    if (!title_->available()) {
        title_.reset();
        return;
    }
    title_->update(seconds, *sounds_);
}

void Application::leaveMatch() {
    if (debug_) {
        // Back to the map list, on the map just played.
        launcher_->showMaps(game_->mapName());
        game_.reset();
        return;
    }
    if (campaignMatch_) {
        // Back to the campaign's results page, after the video of a
        // conquered island, as in the original.
        const auto videos = campaign_->missionEnded(*game_);
        campaignMatch_ = false;
        game_.reset();
        if (!videos.empty()) playCutscenes(videos);
        return;
    }
    // A match played to the end: the BATTLE RESULTS page, as the original.
    if (game_->world().phase() == game::MatchPhase::Over) {
        frontEnd_->showBattleResults(battleResultLines(game_->world()));
    } else {
        frontEnd_->showMainMenu();
    }
    game_.reset();
}

std::vector<std::string> Application::battleResultLines(const game::World& world) const {
    const auto results = game::battleResults(world.hogs(), world.turns() ? world.turns()->teams() : std::vector<int>{},
                                             world.winner());
    const auto& strings = interface_->strings();
    return ui::battleResultLines(
        results, strings, [&](int team) { return world.nationOf(team); },
        [&](std::size_t hog) {
            const auto& pig = world.hogs()[hog];
            return pig.name.empty() ? strings.teamName(world.nationOf(pig.team)) : pig.name;
        });
}

void Application::startCampaignMission() {
    try {
        startMatch(campaign_->missionOptions());
        campaignMatch_ = true;
    } catch (const std::exception& error) {
        // A missing map must not end the game: stay on the campaign pages.
        std::cerr << "Error: cannot start the mission: " << error.what() << "\n";
        game_.reset();
    }
}

bool Application::handleMenuInput(ui::MenuInput input) {
    if (launcher_) return handleLauncherInput(input);
    if (!inCampaign_) {
        return handleFrontEndResult(frontEnd_->handle(input));
    }
    switch (campaign_->handleInput(input, *sounds_)) {
    case CampaignSession::Action::StartMission:
        startCampaignMission();
        break;
    case CampaignSession::Action::Leave:
        inCampaign_ = false;
        frontEnd_->setSavedCampaign(CampaignSession::hasSave(savePath_));
        break;
    case CampaignSession::Action::None:
        break;
    }
    return true;
}

bool Application::handleFrontEndResult(const ui::FrontEndResult& result) {
    playMenuSound(*sounds_, result.sound);
    switch (result.request) {
    case ui::FrontEndResult::Request::LevelChosen: {
        std::vector<int> teams;
        try {
            teams = game::mapTeams(vfs_, result.map);
        } catch (const std::exception& error) {
            std::cerr << "Error: cannot read " << result.map << ": " << error.what() << "\n";
        }
        return handleFrontEndResult(frontEnd_->setLevelTeams(teams));
    }
    case ui::FrontEndResult::Request::StartMatch: {
        GameOptions options;
        options.mapName = result.map;
        options.computerTeams = result.settings.computerTeams;
        options.teamNations = result.settings.teamNations;
        options.turnSeconds = result.settings.turnSeconds;
        options.suddenDeathRound = result.settings.suddenDeathRound;
        options.deathmatchLimit = result.settings.deathmatchLimit;
        options.selectPig = result.settings.selectPig;
        const auto conditions = result.settings.conditions;
        options.prepareHogs = [conditions](std::vector<game::Hog>& hogs) { game::applyFieldConditions(hogs, conditions); };
        try {
            startMatch(options);
        } catch (const std::exception& error) {
            // A broken map must not end the game: stay on the menus.
            std::cerr << "Error: cannot start " << result.map << ": " << error.what() << "\n";
            game_.reset();
        }
        break;
    }
    case ui::FrontEndResult::Request::NewCampaign:
        campaign_->startNew(result.nation);
        inCampaign_ = true;
        break;
    case ui::FrontEndResult::Request::LoadCampaign:
        campaign_->openLoad();
        inCampaign_ = true;
        break;
    case ui::FrontEndResult::Request::VolumesChanged:
        sounds_->setVolumes(mergeMenuVolumes(loadedVolumes_, frontEnd_->volumes()));
        saveVolumes();
        break;
    case ui::FrontEndResult::Request::ControlsChanged:
        saveKeyBindings();
        break;
    case ui::FrontEndResult::Request::Quit:
        return false;
    case ui::FrontEndResult::Request::None:
        break;
    }
    return true;
}

void Application::saveVolumes() {
    if (configPath_.empty()) return;
    try {
        core::updateIniFile(configPath_, "Audio", audio::volumesToIni(mergeMenuVolumes(loadedVolumes_, frontEnd_->volumes())));
    } catch (const std::exception& error) {
        std::cerr << "Warning: volumes not saved: " << error.what() << "\n";
    }
}

void Application::saveKeyBindings() {
    if (configPath_.empty()) return;
    try {
        core::updateIniFile(configPath_, "Controls", frontEnd_->keyBindings().iniValues());
    } catch (const std::exception& error) {
        std::cerr << "Warning: keys not saved: " << error.what() << "\n";
    }
}

bool Application::sendMenuInputs(const std::vector<ui::MenuInput>& inputs) {
    for (const auto input : inputs) {
        if (game_) {
            break;  // a match started: the remaining inputs are not for the menus
        }
        if (!handleMenuInput(input)) {
            return false;
        }
    }
    return true;
}

void Application::handleEvent(const SDL_Event& event, bool& running) {
    if (event.type == SDL_EVENT_QUIT) {
        running = false;
        return;
    }
    if (gamepads_->handleDeviceEvent(event)) {
        return;
    }
    if (cutscenes_) {
        // Any key, button or click skips the videos.
        if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
            event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            cutscenes_->skip();
            cutscenes_.reset();
        }
        return;
    }
    if (title_) {
        // Any key, button or click goes on to the main menu.
        if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
            event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            title_.reset();
        }
        return;
    }
    if (game_) {
        switch (game_->handleEvent(event)) {
        case GameRequest::LeaveMatch:
            leaveMatch();
            break;
        case GameRequest::VolumesChanged:
            frontEnd_->setVolumes(game_->pauseVolumes());
            sounds_->setVolumes(mergeMenuVolumes(loadedVolumes_, frontEnd_->volumes()));
            saveVolumes();
            break;
        case GameRequest::DebugScreenshot: {
            bool saved = false;
            try {
                saveScreenshot(game_->debugScreenshotPath());
                saved = true;
            } catch (const std::exception& error) {
                std::cerr << "Warning: no screenshot for the note: " << error.what() << "\n";
            }
            game_->debugScreenshotTaken(saved);
            break;
        }
        case GameRequest::Screenshot: {
            const std::string file = "openhogs-" + game_->mapName() + ".png";
            saveScreenshot(file);
            std::cout << "Saved " << file << "\n";
            break;
        }
        case GameRequest::None:
            break;
        }
        return;
    }
    if (!inCampaign_ && frontEnd_->waitingForKey() && event.type == SDL_EVENT_KEY_DOWN) {
        // CONTROLS: the key pressed goes to the control waiting for one.
        handleFrontEndResult(frontEnd_->keyPressed(keyName(event.key.scancode)));
        return;
    }
    if (inCampaign_ && campaign_->typingName() && event.type == SDL_EVENT_KEY_DOWN && typeIntoName(event.key.key)) {
        return;
    }
    std::optional<ui::MenuInput> input;
    if (event.type == SDL_EVENT_KEY_DOWN) {
        input = menuInputForKey(event.key.key);
    } else if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        input = Gamepads::menuInputForButton(event.gbutton.button);
    }
    if (input) {
        running = handleMenuInput(*input);
    }
}

void Application::playMachineSounds() {
    // The front end's machines (ui::MachineSound), with the executable's
    // FESounds and volumes.
    for (const auto sound : originalMenu_->takeSounds()) {
        switch (sound) {
        case ui::MachineSound::Dial: sounds_->play(SoundBankId::FrontEnd, "Indu006", 0.5f); break;
        case ui::MachineSound::Cog: sounds_->play(SoundBankId::FrontEnd, "cog", 0.2f); break;
        case ui::MachineSound::Landed: sounds_->play(SoundBankId::FrontEnd, "click5"); break;
        case ui::MachineSound::Steam: sounds_->play(SoundBankId::FrontEnd, "SPARKS02", 0.3f); break;
        }
    }
}

bool Application::typeIntoName(SDL_Keycode key) {
    // While a name is written the keyboard types: letters, digits and the
    // font's signs go into it, Backspace takes one out; the arrows, Enter
    // and Esc still move over the grid, pick and leave.
    if (key == SDLK_BACKSPACE) {
        campaign_->erase(*sounds_);
        return true;
    }
    if (key == SDLK_SPACE || (key >= SDLK_A && key <= SDLK_Z) || (key >= SDLK_0 && key <= SDLK_9) || key == SDLK_MINUS ||
        key == SDLK_APOSTROPHE || key == SDLK_COMMA || key == SDLK_ASTERISK || key == SDLK_AMPERSAND ||
        key == SDLK_PLUS) {
        campaign_->type(static_cast<char>(key), *sounds_);
        return true;
    }
    return false;
}

void Application::update(double seconds) {
    if (cutscenes_) {
        if (!cutscenes_->update(seconds)) cutscenes_.reset();
        return;
    }
    if (title_) {
        title_->update(seconds, *sounds_);
        return;
    }
    if (game_) {
        game_->advance(seconds);
        return;
    }
    if (launcher_) return;  // the debug map list does not move
    if (inCampaign_) campaign_->update(seconds);
    if (inCampaign_ && !campaign_->showingPicture() && campaignScreen()) {
        const auto* pages = campaign_->menu();
        originalMenu_->setSquadInfo(
            pages->screen() == ui::CampaignScreen::Results || pages->screen() == ui::CampaignScreen::Promotion
                ? pages->lines()
                : pages->squadLines(),
            pages->hogIndex());
        originalMenu_->setSaveSlots(&pages->slots(), interface_->strings().missionNumber);
        originalMenu_->setNameEntry(&pages->nameEntry());
        const auto screen = *campaignScreen();
        originalMenu_->show(campaignMenuShown(), screen, screen == OriginalScreen::HogPage ? &pages->squadMenu() : nullptr);
        originalMenu_->update(seconds);
    }
    if (!inCampaign_ && showsOriginalScreen()) {
        if (originalScreen() == OriginalScreen::Players) originalMenu_->setTeamPlayers(teamPlayers());
        if (originalScreen() == OriginalScreen::Results) originalMenu_->setSquadInfo(frontEnd_->resultLines(), 0);
        const auto waiting = frontEnd_->waitingForKey();
        originalMenu_->setWaitingRow(waiting ? std::optional<std::size_t>(static_cast<std::size_t>(*waiting))
                                             : std::nullopt);
        originalMenu_->show(frontEnd_->menu(), originalScreen(), frontEnd_->menuUnder());
        originalMenu_->update(seconds);
    }
    playMachineSounds();
    // The menus play the long theme in a loop, as the original's front end.
    sounds_->keepMusic(game::kThemeTrack, 1.0f, true);
}

std::vector<ui::OriginalTeamHolders::Player> Application::teamPlayers() const {
    using Player = ui::OriginalTeamHolders::Player;
    std::vector<Player> players;
    for (const int control : frontEnd_->teamControls()) {
        players.push_back(control == 0 ? Player::Person : control == 1 ? Player::Computer : Player::Off);
    }
    return players;
}

const ui::Menu& Application::campaignMenuShown() {
    const auto* pages = campaign_->menu();
    if (pages->screen() != ui::CampaignScreen::Swap) return pages->menu();
    // SWAP POSITION: the squad page with the hog to swap with chosen (the
    // swap list leaves out the hog being moved; ids are the hogs' places).
    swapView_ = pages->squadMenu();
    swapView_.setTitle(pages->menu().title());
    swapView_.select(pages->menu().selectedItem().id);
    return swapView_;
}

std::optional<OriginalScreen> Application::campaignScreen() const {
    const auto* pages = campaign_ ? campaign_->menu() : nullptr;
    if (!pages) return std::nullopt;
    switch (pages->screen()) {
    case ui::CampaignScreen::Squad:
        // The original's squad page has room for eight hogs.
        if (pages->menu().items().size() == ui::kSquadHogs + ui::kSquadOptions) return OriginalScreen::Squad;
        return std::nullopt;
    case ui::CampaignScreen::Hog:
        if (pages->squadMenu().items().size() == ui::kSquadHogs + ui::kSquadOptions) return OriginalScreen::HogPage;
        return std::nullopt;
    case ui::CampaignScreen::Swap:
        // Chosen on the squad page itself (see campaignMenuShown()).
        if (pages->squadMenu().items().size() == ui::kSquadHogs + ui::kSquadOptions) return OriginalScreen::Squad;
        return std::nullopt;
    case ui::CampaignScreen::Results: return OriginalScreen::Results;
    case ui::CampaignScreen::Promotion: return OriginalScreen::Promotion;
    case ui::CampaignScreen::Load:
    case ui::CampaignScreen::Save: return OriginalScreen::SaveBoard;
    case ui::CampaignScreen::NameTeam:
    case ui::CampaignScreen::NameHog: return OriginalScreen::NameEntry;
    case ui::CampaignScreen::Training: return OriginalScreen::Question;
    }
    return std::nullopt;
}

OriginalScreen Application::originalScreen() const {
    switch (frontEnd_->screen()) {
    case ui::FrontEndScreen::ConfirmQuit: return OriginalScreen::Question;
    case ui::FrontEndScreen::Volume: return OriginalScreen::Volume;
    case ui::FrontEndScreen::SelectLevel: return OriginalScreen::LevelList;
    case ui::FrontEndScreen::Players: return OriginalScreen::Players;
    case ui::FrontEndScreen::FieldConditions: return OriginalScreen::FieldConditions;
    case ui::FrontEndScreen::Controls: return OriginalScreen::Controls;
    case ui::FrontEndScreen::Credits: return OriginalScreen::Credits;
    case ui::FrontEndScreen::BattleResults: return OriginalScreen::Results;
    default: return OriginalMenuView::suitsSelectList(frontEnd_->menu()) ? OriginalScreen::SelectList : OriginalScreen::List;
    }
}

bool Application::showsOriginalScreen() const {
    const auto& menu = frontEnd_->menu();
    switch (originalScreen()) {
    case OriginalScreen::LevelList: return !menu.items().empty();
    case OriginalScreen::Players: return true;
    case OriginalScreen::FieldConditions: return frontEnd_->menuUnder() != nullptr;
    case OriginalScreen::Controls:
    case OriginalScreen::Credits:
    case OriginalScreen::Results: return true;
    default: break;
    }
    if (originalScreen() == OriginalScreen::Volume) {
        return OriginalMenuView::suitsVolume(menu) && frontEnd_->menuUnder() &&
               OriginalMenuView::suits(*frontEnd_->menuUnder());
    }
    return OriginalMenuView::suits(menu) || OriginalMenuView::suitsSelectList(menu);
}

void Application::advanceMenus(double seconds) {
    constexpr double kStep = 1.0 / 50.0;
    for (double done = 0.0; done < seconds; done += kStep) update(kStep);
}

void Application::drawLauncher(int width, int height) {
    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    auto& ui = interface_->renderer();
    ui.begin(width, height);
    background_->draw(ui);
    ui.drawRect(0.0f, 0.0f, ui.canvasWidth(), render::kCanvasHeight, kMenuShade);
    interface_->drawMenu(launcher_->menu(), kLauncherRows, launcher_->lines());
    render::TextStyle hint;
    hint.colour = colours::kDisabled;
    hint.align = render::TextAlign::Centre;
    const std::string keys = launcher_->page() == debug::DebugLauncher::Page::Maps
                                 ? "UP/DOWN MAP, LEFT/RIGHT TEN AT A TIME, ENTER CHOOSE, ESC QUIT"
                                 : "LEFT/RIGHT CHANGE, ENTER START, ESC BACK. IN THE MATCH: F1 DEBUG MENU, F9 NOTE";
    ui.drawText(interface_->smallFont(), keys, ui.canvasWidth() / 2.0f, render::kCanvasHeight - 20.0f, hint);
    ui.end();
}

void Application::drawMenus(int width, int height) {
    if (launcher_) {
        drawLauncher(width, height);
        return;
    }
    const bool briefing = inCampaign_ && campaign_->showingPicture();
    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    auto& ui = interface_->renderer();
    ui.begin(width, height);
    if (!briefing) background_->draw(ui);
    if (inCampaign_ && !briefing && campaignScreen()) {
        const auto* pages = campaign_->menu();
        originalMenu_->setSquadInfo(
            pages->screen() == ui::CampaignScreen::Results || pages->screen() == ui::CampaignScreen::Promotion
                ? pages->lines()
                : pages->squadLines(),
            pages->hogIndex());
        originalMenu_->setSaveSlots(&pages->slots(), interface_->strings().missionNumber);
        originalMenu_->setNameEntry(&pages->nameEntry());
        if (const auto* campaign = campaign_->campaign()) originalMenu_->setNation(campaign->nation());
        const auto screen = *campaignScreen();
        originalMenu_->draw(ui, campaignMenuShown(), screen,
                            screen == OriginalScreen::HogPage ? &pages->squadMenu() : nullptr);
    } else if (inCampaign_) {
        originalMenu_->reset();
        if (!briefing) ui.drawRect(0.0f, 0.0f, ui.canvasWidth(), render::kCanvasHeight, kMenuShade);
        campaign_->draw();
    } else if (showsOriginalScreen()) {
        if (originalScreen() == OriginalScreen::Results) originalMenu_->setSquadInfo(frontEnd_->resultLines(), 0);
        const auto waiting = frontEnd_->waitingForKey();
        originalMenu_->setWaitingRow(waiting ? std::optional<std::size_t>(static_cast<std::size_t>(*waiting))
                                             : std::nullopt);
        originalMenu_->draw(ui, frontEnd_->menu(), originalScreen(), frontEnd_->menuUnder());
    } else {
        originalMenu_->reset();
        ui.drawRect(0.0f, 0.0f, ui.canvasWidth(), render::kCanvasHeight, kMenuShade);
        interface_->drawMenu(frontEnd_->menu(), kMapListRows);
    }
    ui.end();

    // The 3D models stand over the pictures: CAREER PATH's hog on its
    // pedestal, the debriefing's medals.
    MenuModels::Screen screen;
    screen.originX = (ui.canvasWidth() - ui::kOriginalScreenWidth) / 2.0f;
    screen.windowWidth = width;
    screen.windowHeight = height;
    if (inCampaign_ && !briefing && campaignScreen()) {
        if (const auto hog = originalMenu_->pedestalHog()) {
            menuModels_->drawHog(screen, hog->classId, hog->nation, hog->feet, hog->height, hog->yawRadians, hog->seconds);
        }
    } else if (inCampaign_) {
        campaign_->drawModels(*menuModels_, screen);
    }
    glViewport(0, 0, width, height);
}

void Application::draw(int width, int height) {
    if (cutscenes_) {
        glViewport(0, 0, width, height);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        auto& ui = interface_->renderer();
        ui.begin(width, height);
        cutscenes_->draw(ui);
        ui.end();
        return;
    }
    if (title_) {
        glViewport(0, 0, width, height);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        auto& ui = interface_->renderer();
        ui.begin(width, height);
        title_->draw(*interface_);
        ui.end();
        return;
    }
    if (game_) {
        game_->draw(width, height);
    } else {
        drawMenus(width, height);
    }
}

void Application::run() {
    bool running = true;
    Uint64 previous = SDL_GetTicksNS();

    while (running) {
        SDL_Event event;
        while (running && SDL_PollEvent(&event)) {
            handleEvent(event, running);
        }

        const Uint64 now = SDL_GetTicksNS();
        // Loading a map takes a while: do not count that time as play.
        const double elapsed = std::min(static_cast<double>(now - previous) / 1e9, 0.25);
        previous = now;
        update(elapsed);

        window_.sizeInPixels(width_, height_);
        draw(width_, height_);
        window_.swap();
    }
}

void Application::saveScreenshot(const std::filesystem::path& path) {
    // Off-screen, so it works even with a hidden or covered window.
    render::GlFramebuffer target(width_, height_);
    target.bind();
    draw(width_, height_);
    const auto image = render::captureFramebuffer(width_, height_);
    render::GlFramebuffer::unbind();
    apps::savePng(image, path);
}

} // namespace openhogs::gameapp
