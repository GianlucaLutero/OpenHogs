// DebugTools.cpp - see DebugTools.h for an overview.

#include "DebugTools.h"

#include "MenuControls.h"

#include "openhogs/core/PathUtils.h"
#include "openhogs/core/Version.h"
#include "openhogs/game/Weapons.h"
#include "openhogs/scene/CharacterLibrary.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <exception>
#include <iostream>

namespace openhogs::gameapp {

namespace {

// Colours of the overlays.
constexpr glm::vec4 kBoxColour{1.0f, 0.85f, 0.2f, 0.8f};
constexpr glm::vec4 kLookedAtColour{1.0f, 0.3f, 0.3f, 1.0f};
constexpr glm::vec4 kObjectLabelColour{0.75f, 0.9f, 1.0f, 1.0f};
constexpr glm::vec4 kMarkerColour{0.5f, 1.0f, 0.5f, 1.0f};
constexpr glm::vec4 kHogColour{1.0f, 1.0f, 0.6f, 1.0f};
constexpr glm::vec4 kPanelColour{0.0f, 0.0f, 0.0f, 0.6f};
constexpr glm::vec4 kStatusColour{0.6f, 1.0f, 0.6f, 1.0f};
constexpr glm::vec4 kFormHighlight{0.55f, 0.45f, 0.1f, 0.7f};

// Overlays are drawn only for things this near the camera, so a whole map
// of labels does not cover the screen.
constexpr float kBoxReach = 6000.0f;
constexpr float kLabelReach = 3500.0f;
constexpr float kLineWidth = 1.0f;  // canvas units

// The free camera: arrow keys turn it this fast, the mouse this much a pixel.
constexpr float kArrowTurnDegreesPerSecond = 90.0f;
constexpr float kMouseDegreesPerPixel = 0.15f;

constexpr double kStatusSeconds = 3.0;
constexpr std::size_t kMenuRows = 14;

// The debug menu's items.
enum MenuItemId {
    kFreeCamera = 1,
    kBoxes,
    kObjects,
    kLook,
    kMarkers,
    kHogs,
    kSpeed,
    kPause,
    kInfiniteHealth,
    kInfiniteAmmo,
    kHealth,
    kAllWeapons,
    kTeleport,
    kEndTurn,
    kComputerTeam,
    kDropCrate,
    kWin,
    kLose,
    kAnimation,
    kStopAnimation,
    kNotes,
    kReport,
    kHelp,
    kClose,
};

ui::MenuItem onOff(int id, std::string label, bool on) {
    ui::MenuItem item;
    item.id = id;
    item.label = std::move(label);
    item.kind = ui::MenuItem::Kind::Choice;
    item.choices = {"OFF", "ON"};
    item.value = on ? 1 : 0;
    return item;
}

ui::MenuItem action(int id, std::string label, std::string detail = {}) {
    ui::MenuItem item;
    item.id = id;
    item.label = std::move(label);
    item.detail = std::move(detail);
    return item;
}

// The local time, formatted with strftime (`format`).
std::string localTime(const char* format) {
    const std::time_t now = std::time(nullptr);
    std::tm parts{};
#ifdef _WIN32
    localtime_s(&parts, &now);
#else
    localtime_r(&now, &parts);
#endif
    char text[64];
    std::strftime(text, sizeof text, format, &parts);
    return text;
}

std::string formatNumber(float value) {
    return std::to_string(static_cast<int>(std::lround(value)));
}

std::string formatPoint(const glm::vec3& p) {
    return formatNumber(p.x) + "," + formatNumber(p.y) + "," + formatNumber(p.z);
}

// The debug texts are drawn with the game's small font, which may have
// only capitals.
std::string shown(std::string_view text) {
    std::string upper = core::toUpper(text);
    std::replace(upper.begin(), upper.end(), '_', '-');  // the font has no underscore (GR_ME)
    return upper;
}

const render::UiFont& debugFont(Interface& userInterface) {
    return userInterface.smallFont();
}

float lineHeight(Interface& userInterface) {
    return static_cast<float>(debugFont(userInterface).font().lineHeight) + 1.0f;
}

// A straight line on the UI canvas, as a thin quad.
void drawLine(render::UiRenderer& ui, const glm::vec2& a, const glm::vec2& b, const glm::vec4& colour) {
    const glm::vec2 along = b - a;
    const float length = glm::length(along);
    if (length < 1e-3f) return;
    const glm::vec2 side = glm::vec2(-along.y, along.x) / length * (kLineWidth / 2.0f);
    ui.drawTriangles({a - side, b - side, b + side, a - side, b + side, a + side}, colour);
}

} // namespace

DebugTools::DebugTools(Game& game, const core::VirtualFileSystem& vfs, DebugSession session)
    : game_(game), session_(std::move(session)), notes_(session_.notesFolder) {
    // The map's objects as the file has them, for the overlays (the match
    // keeps only what it needs of them).
    try {
        const std::string pog = "maps/" + core::toLower(game_.mapName()) + ".pog";
        if (vfs.exists(pog)) objects_ = formats::parseMapObjects(vfs.readFile(pog));
    } catch (const std::exception& error) {
        std::cerr << "Warning: debug overlays without objects: " << error.what() << "\n";
    }
    showStatus("DEBUG: F1 MENU, F9 NOTE");
}

// --- input ------------------------------------------------------------------

std::optional<GameRequest> DebugTools::handleEvent(const SDL_Event& event) {
    switch (event.type) {
    case SDL_EVENT_TEXT_INPUT:
        if (!form_.isOpen()) return std::nullopt;
        form_.type(event.text.text);
        return GameRequest::None;
    case SDL_EVENT_KEY_DOWN:
        return handleKey(event);
    case SDL_EVENT_MOUSE_MOTION:
        // The free camera looks around while the right button is held.
        if (!freeCameraOn_ || (event.motion.state & SDL_BUTTON_RMASK) == 0) return std::nullopt;
        mouseTurnDegrees_ += event.motion.xrel * kMouseDegreesPerPixel;
        mouseLookDegrees_ -= event.motion.yrel * kMouseDegreesPerPixel;
        return GameRequest::None;
    case SDL_EVENT_MOUSE_WHEEL:
        if (freeCameraOn_) return GameRequest::None;  // the game camera's zoom must not change meanwhile
        return std::nullopt;
    default:
        return std::nullopt;
    }
}

std::optional<GameRequest> DebugTools::handleKey(const SDL_Event& event) {
    if (form_.isOpen()) return handleFormKey(event);
    if (game_.paused_) return std::nullopt;  // the pause menu has the keys
    const SDL_Keycode key = event.key.key;

    if (page_ != Page::None) {
        // An open page takes every key; its own F key or Esc closes it.
        const bool closes = key == SDLK_ESCAPE || (key == SDLK_F1 && page_ != Page::Notes) ||
                            (key == SDLK_F10 && page_ == Page::Notes);
        if (closes) {
            page_ = Page::None;
            return GameRequest::None;
        }
        if (page_ == Page::Notes && key == SDLK_R && !listedNotes_.empty()) {
            const auto& note = listedNotes_[notesMenu_.selectedIndex()];
            try {
                notes_.setResolved(note.id, !note.resolved);
            } catch (const std::exception& error) {
                showStatus(std::string("CANNOT SAVE: ") + error.what());
            }
            rebuildNotes();
            return GameRequest::None;
        }
        if (const auto input = menuInputForKey(key)) {
            if (page_ == Page::Menu) handleMenuInput(*input);
            if (page_ == Page::Notes) handleNotesInput(*input);
            if (page_ == Page::Help && (*input == ui::MenuInput::Back || *input == ui::MenuInput::Confirm)) {
                page_ = Page::None;
            }
        }
        return GameRequest::None;
    }

    switch (key) {
    case SDLK_F1: openMenu(); return GameRequest::None;
    case SDLK_F2: toggleFreeCamera(); return GameRequest::None;
    case SDLK_F3: toggleOverlays(); return GameRequest::None;
    case SDLK_F5: time_.togglePause(); return GameRequest::None;
    case SDLK_F6:
        if (!time_.paused()) time_.togglePause();
        time_.requestStep();
        return GameRequest::None;
    case SDLK_F7: time_.cycleSpeed(); return GameRequest::None;
    case SDLK_F8: teleportActiveHog(); return GameRequest::None;
    case SDLK_F9: return startNote();
    case SDLK_F10: openNotes(); return GameRequest::None;
    case SDLK_F11: {
        const std::size_t count = std::max<std::size_t>(animationCount(), 1);
        const bool back = (event.key.mod & SDL_KMOD_SHIFT) != 0;
        if (previewHog_) chosenAnimation_ = (chosenAnimation_ + (back ? count - 1 : 1)) % count;
        playAnimation(chosenAnimation_);
        return GameRequest::None;
    }
    default: break;
    }

    if (freeCameraOn_) {
        // The free camera's keys, read every frame in update(): the hog
        // must not jump or change weapon meanwhile.
        switch (event.key.scancode) {
        case SDL_SCANCODE_W:
        case SDL_SCANCODE_A:
        case SDL_SCANCODE_S:
        case SDL_SCANCODE_D:
        case SDL_SCANCODE_Q:
        case SDL_SCANCODE_E:
        case SDL_SCANCODE_UP:
        case SDL_SCANCODE_DOWN:
        case SDL_SCANCODE_LEFT:
        case SDL_SCANCODE_RIGHT:
        case SDL_SCANCODE_SPACE: return GameRequest::None;
        default: break;
        }
    }
    return std::nullopt;
}

std::optional<GameRequest> DebugTools::handleFormKey(const SDL_Event& event) {
    // Letters go into the text through SDL_EVENT_TEXT_INPUT; here only the
    // keys that move, erase, save or cancel.
    debug::NoteForm::Result result = debug::NoteForm::Result::None;
    switch (event.key.key) {
    case SDLK_BACKSPACE: form_.erase(); break;
    case SDLK_UP: result = form_.handle(ui::MenuInput::Up); break;
    case SDLK_DOWN: result = form_.handle(ui::MenuInput::Down); break;
    case SDLK_LEFT: result = form_.handle(ui::MenuInput::Left); break;
    case SDLK_RIGHT: result = form_.handle(ui::MenuInput::Right); break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER: result = form_.handle(ui::MenuInput::Confirm); break;
    case SDLK_ESCAPE: result = form_.handle(ui::MenuInput::Back); break;
    default: break;
    }
    if (result != debug::NoteForm::Result::None) {
        if (SDL_Window* window = SDL_GetKeyboardFocus()) SDL_StopTextInput(window);
        if (result == debug::NoteForm::Result::Save) saveNote();
        if (result == debug::NoteForm::Result::Cancel) showStatus("NOTE THROWN AWAY");
        if (time_.paused() != pausedBeforeNote_) time_.togglePause();  // the match goes on as before
    }
    return GameRequest::None;  // every key belongs to the form while it is open
}

std::optional<GameRequest> DebugTools::startNote() {
    // What the game knows is taken now, with the screenshot, before the
    // form covers the view; the match stops while the tester writes.
    pendingCreated_ = localTime("%Y-%m-%d %H:%M:%S");
    pendingContext_ = noteContext();
    pausedBeforeNote_ = time_.paused();
    if (!time_.paused()) time_.togglePause();
    try {
        pendingScreenshot_ = notes_.screenshotPath(localTime("%Y%m%d-%H%M%S"), game_.mapName());
    } catch (const std::exception& error) {
        std::cerr << "Warning: no screenshot for the note: " << error.what() << "\n";
        pendingScreenshot_.clear();
        screenshotTaken(false);
        return GameRequest::None;
    }
    return GameRequest::DebugScreenshot;
}

void DebugTools::screenshotTaken(bool saved) {
    if (!saved) pendingScreenshot_.clear();
    form_.open();
    if (SDL_Window* window = SDL_GetKeyboardFocus()) SDL_StartTextInput(window);
}

void DebugTools::saveNote() {
    debug::DefectNote note;
    note.created = pendingCreated_;
    note.category = form_.category();
    note.severity = form_.severity();
    note.text = form_.text();
    note.context = pendingContext_;
    if (!pendingScreenshot_.empty()) {
        note.screenshot = "screens/" + pendingScreenshot_.filename().string();
    }
    try {
        const int id = notes_.add(note);
        showStatus("NOTE #" + std::to_string(id) + " SAVED");
        std::cout << "Defect note #" << id << " saved in " << notes_.folder().string() << "\n";
    } catch (const std::exception& error) {
        showStatus(std::string("NOTE NOT SAVED: ") + error.what());
        std::cerr << "Error: note not saved: " << error.what() << "\n";
    }
}

void DebugTools::handleMenuInput(ui::MenuInput input) {
    // The animation entry chooses with left / right, as a choice would,
    // but has too many entries to be one.
    if (menu_.selectedItem().id == kAnimation && (input == ui::MenuInput::Left || input == ui::MenuInput::Right)) {
        const std::size_t count = std::max<std::size_t>(animationCount(), 1);
        chosenAnimation_ = (chosenAnimation_ + (input == ui::MenuInput::Right ? 1 : count - 1)) % count;
        rebuildMenu();
        return;
    }
    const auto response = menu_.handle(input);
    auto& world = game_.world_;
    const auto active = world.activeHog();
    const int value = response.type == ui::MenuResponse::Type::Changed ? menu_.item(response.itemId).value : 0;
    const bool on = value == 1;

    switch (response.type) {
    case ui::MenuResponse::Type::Back: page_ = Page::None; return;
    case ui::MenuResponse::Type::Changed:
        switch (response.itemId) {
        case kFreeCamera:
            if (on != freeCameraOn_) toggleFreeCamera();
            break;
        case kBoxes: overlays_.boxes = on; break;
        case kObjects: overlays_.objects = on; break;
        case kLook: overlays_.look = on; break;
        case kMarkers: overlays_.markers = on; break;
        case kHogs: overlays_.hogs = on; break;
        case kSpeed: time_.setSpeed(static_cast<debug::TimeSpeed>(value)); break;
        case kPause:
            if (on != time_.paused()) time_.togglePause();
            break;
        case kInfiniteHealth: setInfiniteHealth(on); break;
        case kInfiniteAmmo: world.debugSetInfiniteAmmo(on); break;
        case kHealth:
            if (active) world.debugSetHealth(*active, static_cast<float>(value * 10));
            break;
        case kComputerTeam:
            toggleComputerForActiveTeam();
            break;
        default: break;
        }
        break;
    case ui::MenuResponse::Type::Activated:
        switch (response.itemId) {
        case kAllWeapons:
            if (active) world.debugGiveAllWeapons(*active);
            showStatus("ALL WEAPONS GIVEN");
            break;
        case kTeleport: teleportActiveHog(); break;
        case kEndTurn:
            world.endTurn();
            page_ = Page::None;
            break;
        case kDropCrate: dropCrate(); break;
        case kWin: endMatch(true); page_ = Page::None; break;
        case kLose: endMatch(false); page_ = Page::None; break;
        case kAnimation: playAnimation(chosenAnimation_); break;
        case kStopAnimation: stopAnimation(); break;
        case kNotes: openNotes(); return;
        case kReport: writeReport(); break;
        case kHelp: page_ = Page::Help; return;
        case kClose: page_ = Page::None; return;
        default: break;
        }
        break;
    default: return;  // moved: nothing to rebuild
    }
    if (page_ == Page::Menu) rebuildMenu();
}

void DebugTools::handleNotesInput(ui::MenuInput input) {
    const auto response = notesMenu_.handle(input);
    if (response.type == ui::MenuResponse::Type::Back) page_ = Page::None;
    if (response.type == ui::MenuResponse::Type::Activated && !listedNotes_.empty()) {
        flyToNote(listedNotes_[notesMenu_.selectedIndex()]);
        page_ = Page::None;
    }
}

// --- the tools --------------------------------------------------------------

void DebugTools::toggleFreeCamera() {
    if (!freeCameraOn_) {
        // It starts where the game camera is, so the view does not jump.
        const render::Camera now = game_.sceneCamera();
        freeCam_.placeAt(now.position, now.yawDegrees, now.pitchDegrees);
    }
    freeCameraOn_ = !freeCameraOn_;
    showStatus(freeCameraOn_ ? "FREE CAMERA: WASD Q/E SHIFT, ARROWS OR RIGHT MOUSE" : "GAME CAMERA");
}

void DebugTools::toggleOverlays() {
    if (overlays_.any()) {
        overlays_ = {};
    } else {
        overlays_.boxes = overlays_.objects = overlays_.look = overlays_.markers = overlays_.hogs = true;
    }
}

void DebugTools::teleportActiveHog() {
    auto& world = game_.world_;
    const auto active = world.activeHog();
    const auto target = lookTarget();
    if (!active || !target) {
        showStatus("NOTHING TO TELEPORT TO");
        return;
    }
    world.debugTeleport(*active, target->point);
    showStatus("TELEPORTED TO " + formatPoint(world.hogs()[*active].position));
}

void DebugTools::playAnimation(std::size_t animation) {
    const auto active = game_.world_.activeHog();
    if (!active || animation >= animationCount()) {
        showStatus("NO HOG TO ANIMATE");
        return;
    }
    chosenAnimation_ = animation;
    previewHog_ = active;
    preview_ = game::AnimationPlayer{};
    preview_.play(animation, game::AnimationPlayer::Repeat::Loop, true);
}

void DebugTools::stopAnimation() {
    previewHog_.reset();
}

void DebugTools::dropCrate() {
    const auto target = lookTarget();
    const auto weapons = game::allWeapons();
    if (!target || weapons.empty()) {
        showStatus("NOWHERE TO DROP A CRATE");
        return;
    }
    const auto weapon = weapons[nextCrateWeapon_++ % weapons.size()].id;
    game_.world_.debugDropCrate(target->point, weapon);
    showStatus("CRATE: " + shown(game::weaponSpec(weapon).fallbackName));
}

void DebugTools::endMatch(bool playerWins) {
    auto& world = game_.world_;
    if (!world.turns()) return;
    // The player's team is the one in play, unless the computer plays it:
    // then the first team the computer does not play.
    const auto& teams = world.turns()->teams();
    int player = world.turns()->activeTeam();
    if (game_.isComputerTeam(player)) {
        for (const int team : teams) {
            if (!game_.isComputerTeam(team)) {
                player = team;
                break;
            }
        }
    }
    std::optional<int> winner = player;
    if (!playerWins) {
        winner.reset();
        for (const int team : teams) {
            if (team != player) {
                winner = team;
                break;
            }
        }
    }
    world.debugEndMatch(winner);
}

void DebugTools::toggleComputerForActiveTeam() {
    const auto& turns = game_.world_.turns();
    if (!turns) return;
    const int team = turns->activeTeam();
    if (game_.computerTeams_.erase(team) == 0) game_.computerTeams_.insert(team);
    showStatus("TEAM " + std::to_string(team) + (game_.isComputerTeam(team) ? ": COMPUTER" : ": PLAYER"));
}

void DebugTools::setInfiniteHealth(bool on) {
    // For the player's teams: the computer's hogs can still be beaten.
    infiniteHealth_ = on;
    if (!game_.world_.turns()) return;
    for (const int team : game_.world_.turns()->teams()) {
        game_.world_.debugSetInvulnerable(team, on && !game_.isComputerTeam(team));
    }
}

void DebugTools::writeReport() {
    try {
        const auto path = notes_.writeReport();
        showStatus("REPORT: " + path.filename().string());
        std::cout << "Defect report written to " << path.string() << "\n";
    } catch (const std::exception& error) {
        showStatus(std::string("NO REPORT: ") + error.what());
    }
}

void DebugTools::flyToNote(const debug::DefectNote& note) {
    if (core::toUpper(note.context.map) != core::toUpper(game_.mapName())) {
        showStatus("NOTE #" + std::to_string(note.id) + " IS ON " + shown(note.context.map));
        return;
    }
    freeCam_.placeAt(note.context.cameraPosition, note.context.cameraYawDegrees, note.context.cameraPitchDegrees);
    freeCameraOn_ = true;
    showStatus("AT NOTE #" + std::to_string(note.id) + ": F2 FOR THE GAME CAMERA");
}

void DebugTools::showStatus(std::string message) {
    status_ = shown(message);
    statusSecondsLeft_ = kStatusSeconds;
}

// --- every frame --------------------------------------------------------------

void DebugTools::update(double realSeconds, double gameSeconds) {
    statusSecondsLeft_ = std::max(0.0, statusSecondsLeft_ - realSeconds);

    if (freeCameraOn_) {
        debug::FreeCameraInput input;
        const bool keysFree = page_ == Page::None && !form_.isOpen() && !game_.paused_;
        if (keysFree) {
            const bool* keys = SDL_GetKeyboardState(nullptr);
            input.forward = keys[SDL_SCANCODE_W];
            input.backward = keys[SDL_SCANCODE_S];
            input.left = keys[SDL_SCANCODE_A];
            input.right = keys[SDL_SCANCODE_D];
            input.down = keys[SDL_SCANCODE_Q];
            input.up = keys[SDL_SCANCODE_E];
            input.fast = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
            const float turn = kArrowTurnDegreesPerSecond * static_cast<float>(realSeconds);
            input.turnRightDegrees = (keys[SDL_SCANCODE_RIGHT] ? turn : 0.0f) - (keys[SDL_SCANCODE_LEFT] ? turn : 0.0f);
            input.lookUpDegrees = (keys[SDL_SCANCODE_UP] ? turn : 0.0f) - (keys[SDL_SCANCODE_DOWN] ? turn : 0.0f);
        }
        input.turnRightDegrees += mouseTurnDegrees_;
        input.lookUpDegrees += mouseLookDegrees_;
        freeCam_.update(input, realSeconds);
    }
    mouseTurnDegrees_ = mouseLookDegrees_ = 0.0f;

    if (previewHog_) {
        const auto& hogs = game_.world_.hogs();
        if (*previewHog_ >= hogs.size() || !hogs[*previewHog_].alive) {
            previewHog_.reset();
        } else {
            preview_.update(gameSeconds, game_.library_.animations());
        }
    }
}

bool DebugTools::holdsPlayerInput() const {
    return freeCameraOn_ || page_ != Page::None || form_.isOpen();
}

render::Camera DebugTools::freeCamera() const {
    render::Camera camera;
    camera.position = freeCam_.position();
    camera.yawDegrees = freeCam_.yawDegrees();
    camera.pitchDegrees = freeCam_.pitchDegrees();
    return camera;
}

const game::AnimationPlayer* DebugTools::animationFor(std::size_t hog) const {
    return previewHog_ && *previewHog_ == hog ? &preview_ : nullptr;
}

// --- what the game knows ------------------------------------------------------

render::Camera DebugTools::viewCamera() const {
    return game_.sceneCamera();
}

std::optional<debug::LookTarget> DebugTools::lookTarget() const {
    const render::Camera camera = viewCamera();
    return debug::probeLook(game_.world_.map(), camera.position, camera.forward());
}

std::string DebugTools::describeObject(std::size_t index) const {
    if (index >= objects_.size()) return "object " + std::to_string(index);
    const auto& o = objects_[index];
    std::string text = "object " + std::to_string(index) + " " + o.modelName;
    text += " at " + std::to_string(o.x) + "," + std::to_string(o.y) + "," + std::to_string(o.z);
    text += " angles " + std::to_string(o.angleX) + "," + std::to_string(o.angleY) + "," + std::to_string(o.angleZ);
    text += " box " + std::to_string(o.boxSizeX) + "," + std::to_string(o.boxSizeY) + "," + std::to_string(o.boxSizeZ);
    text += " type " + std::to_string(o.typeId) + " id " + std::to_string(o.id);
    if (o.scriptType != 0) {
        text += " script " + std::to_string(o.scriptType) + " group " + std::to_string(o.scriptGroup);
    }
    char flags[48];
    std::snprintf(flags, sizeof flags, " presence 0x%02X flags 0x%04X", o.presence, o.flags);
    text += flags;
    if (o.health != formats::kDefaultHealth) text += " health " + std::to_string(o.health);
    return text;
}

std::string DebugTools::describeLook(const debug::LookTarget& target) const {
    if (target.kind == debug::LookTarget::Kind::Object) return describeObject(target.object);
    return debug::describeTile(game_.world_.terrain(), target.point);
}

debug::NoteContext DebugTools::noteContext() const {
    const auto& world = game_.world_;
    debug::NoteContext context;
    context.map = game_.mapName();
    context.mission = session_.mission;
    context.rules = session_.rules;
    const render::Camera camera = viewCamera();
    context.cameraPosition = camera.position;
    context.cameraYawDegrees = camera.yawDegrees;
    context.cameraPitchDegrees = camera.pitchDegrees;
    context.freeCamera = freeCameraOn_;
    if (const auto& turns = world.turns()) {
        context.turn = turns->turnNumber();
        context.team = turns->activeTeam();
    }
    if (const auto active = world.activeHog()) {
        const auto& hog = world.hogs()[*active];
        context.hog = static_cast<int>(*active);
        context.hogClass = std::string(hog.characterClass ? hog.characterClass->id : "");
        context.hogPosition = hog.position;
        context.weapon = std::string(game::weaponSpec(hog.selectedWeapon()).fallbackName);
    }
    if (const auto target = lookTarget()) context.lookedAt = describeLook(*target);
    context.version = core::kVersion;
    return context;
}

std::size_t DebugTools::animationCount() const {
    return game_.library_.animations().size();
}

// --- pages ------------------------------------------------------------------

void DebugTools::openMenu() {
    page_ = Page::Menu;
    rebuildMenu();
}

void DebugTools::rebuildMenu() {
    const auto& world = game_.world_;
    const auto active = world.activeHog();
    const int selected = menu_.items().empty() ? kFreeCamera : menu_.selectedItem().id;

    std::vector<ui::MenuItem> items;
    items.push_back(onOff(kFreeCamera, "FREE CAMERA (F2)", freeCameraOn_));
    items.push_back(onOff(kBoxes, "COLLISION BOXES", overlays_.boxes));
    items.push_back(onOff(kObjects, "OBJECT NUMBERS", overlays_.objects));
    items.push_back(onOff(kLook, "LOOKED-AT INFO", overlays_.look));
    items.push_back(onOff(kMarkers, "CRATES AND OBJECTIVES", overlays_.markers));
    items.push_back(onOff(kHogs, "HOGS' STATE", overlays_.hogs));

    ui::MenuItem speed;
    speed.id = kSpeed;
    speed.label = "SPEED (F7)";
    speed.kind = ui::MenuItem::Kind::Choice;
    speed.choices = {"X1", "X1/2", "X1/4"};
    speed.value = static_cast<int>(time_.speed());
    items.push_back(speed);
    items.push_back(onOff(kPause, "PAUSE (F5, F6 STEP)", time_.paused()));
    items.push_back(onOff(kInfiniteHealth, "INFINITE HEALTH", infiniteHealth_));
    items.push_back(onOff(kInfiniteAmmo, "INFINITE AMMO", world.debugInfiniteAmmo()));

    ui::MenuItem health;
    health.id = kHealth;
    health.label = "HEALTH (X10)";
    health.kind = ui::MenuItem::Kind::Slider;
    if (active) {
        const auto& hog = world.hogs()[*active];
        health.maxValue = std::max(1, static_cast<int>(std::ceil(hog.maxHealth / 10.0f)));
        health.value = static_cast<int>(std::lround(hog.health / 10.0f));
    }
    health.enabled = active.has_value();
    items.push_back(health);

    items.push_back(action(kAllWeapons, "ALL WEAPONS"));
    items.push_back(action(kTeleport, "TELEPORT HOG TO VIEW (F8)"));
    items.push_back(action(kEndTurn, "END TURN"));
    const bool computerPlays = world.turns() && game_.isComputerTeam(world.turns()->activeTeam());
    items.push_back(onOff(kComputerTeam, "COMPUTER PLAYS THIS TEAM", computerPlays));
    items.push_back(action(kDropCrate, "DROP A CRATE AT VIEW",
                           shown(game::weaponSpec(game::allWeapons()[nextCrateWeapon_ % game::allWeapons().size()].id)
                                     .fallbackName)));
    items.push_back(action(kWin, "WIN NOW"));
    items.push_back(action(kLose, "LOSE NOW"));
    const std::string name(scene::animationName(chosenAnimation_));
    items.push_back(action(kAnimation, "PLAY ANIMATION < >",
                           std::to_string(chosenAnimation_) + " " + shown(name.empty() ? "(no name)" : name)));
    items.push_back(action(kStopAnimation, "STOP ANIMATION"));
    items.push_back(action(kNotes, "NOTES LIST (F10)"));
    items.push_back(action(kReport, "WRITE THE REPORT"));
    items.push_back(action(kHelp, "KEYS"));
    items.push_back(action(kClose, "CLOSE"));
    menu_ = ui::Menu("DEBUG: " + shown(game_.mapName()), std::move(items));
    menu_.select(selected);
}

void DebugTools::openNotes() {
    page_ = Page::Notes;
    rebuildNotes();
}

void DebugTools::rebuildNotes() {
    const std::size_t selected = notesMenu_.items().empty() ? 0 : notesMenu_.selectedIndex();
    try {
        listedNotes_ = notes_.all();
    } catch (const std::exception& error) {
        listedNotes_.clear();
        showStatus(std::string("CANNOT READ THE NOTES: ") + error.what());
    }
    // This map's notes first: those are the ones the camera can fly to.
    std::stable_partition(listedNotes_.begin(), listedNotes_.end(), [&](const debug::DefectNote& note) {
        return core::toUpper(note.context.map) == core::toUpper(game_.mapName());
    });
    std::vector<ui::MenuItem> items;
    for (std::size_t i = 0; i < listedNotes_.size(); ++i) {
        const auto& note = listedNotes_[i];
        std::string label = "#" + std::to_string(note.id) + " " + std::string(debug::severityLabel(note.severity)) +
                            " " + std::string(debug::categoryLabel(note.category)) + ": " + note.text;
        constexpr std::size_t kLongestLabel = 60;
        if (label.size() > kLongestLabel) label = label.substr(0, kLongestLabel - 3) + "...";
        items.push_back(action(static_cast<int>(i), shown(label),
                               (note.resolved ? "RESOLVED " : "") + shown(note.context.map)));
    }
    notesMenu_ = ui::Menu("NOTES (" + std::to_string(listedNotes_.size()) + "): ENTER GOES THERE, R RESOLVED",
                          std::move(items));
    if (!listedNotes_.empty()) notesMenu_.select(static_cast<int>(std::min(selected, listedNotes_.size() - 1)));
}

// --- drawing ----------------------------------------------------------------

std::optional<glm::vec2> DebugTools::toCanvas(const glm::mat4& viewProjection, const glm::vec3& point) const {
    const glm::vec4 clip = viewProjection * glm::vec4(point, 1.0f);
    if (clip.w <= 1.0f) return std::nullopt;  // behind (or right at) the camera
    const glm::vec2 ndc = glm::vec2(clip) / clip.w;
    const float width = game_.interface_.renderer().canvasWidth();
    return glm::vec2((ndc.x * 0.5f + 0.5f) * width, (0.5f - ndc.y * 0.5f) * render::kCanvasHeight);
}

void DebugTools::drawLabel(const glm::vec2& at, const std::string& text, const glm::vec4& colour) {
    auto& ui = game_.interface_.renderer();
    if (at.x < 0.0f || at.y < 0.0f || at.x > ui.canvasWidth() || at.y > render::kCanvasHeight) return;
    render::TextStyle style;
    style.colour = colour;
    style.align = render::TextAlign::Centre;
    ui.drawText(debugFont(game_.interface_), shown(text), at.x, at.y, style);
}

void DebugTools::draw(int width, int height) {
    const render::Camera camera = viewCamera();
    const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
    const glm::mat4 viewProjection = camera.projectionMatrix(aspect) * camera.viewMatrix();

    if (overlays_.boxes) drawBoxes(viewProjection, camera.position);
    if (overlays_.objects) drawObjectLabels(viewProjection, camera.position);
    if (overlays_.markers) drawMarkers(viewProjection);
    if (overlays_.hogs) drawHogInfo(viewProjection);
    if (overlays_.look) drawLookPanel();
    if (freeCameraOn_ || overlays_.look) {
        // The middle of the screen, where the probe looks.
        auto& ui = game_.interface_.renderer();
        const glm::vec2 middle{ui.canvasWidth() / 2.0f, render::kCanvasHeight / 2.0f};
        drawLine(ui, middle - glm::vec2(6.0f, 0.0f), middle + glm::vec2(6.0f, 0.0f), kLookedAtColour);
        drawLine(ui, middle - glm::vec2(0.0f, 6.0f), middle + glm::vec2(0.0f, 6.0f), kLookedAtColour);
    }
    drawStatusLine();

    switch (page_) {
    case Page::Menu: game_.interface_.drawMenu(menu_, kMenuRows); break;
    case Page::Notes:
        game_.interface_.drawMenu(notesMenu_, kMenuRows,
                                  listedNotes_.empty() ? std::vector<std::string>{"NO NOTES YET: F9 WRITES ONE"}
                                                       : std::vector<std::string>{});
        break;
    case Page::Help: drawHelp(); break;
    case Page::None: break;
    }
    if (form_.isOpen()) drawNoteForm();
}

void DebugTools::drawBoxes(const glm::mat4& viewProjection, const glm::vec3& eye) {
    auto& ui = game_.interface_.renderer();
    const auto looked = lookTarget();
    const std::optional<std::size_t> lookedObject =
        looked && looked->kind == debug::LookTarget::Kind::Object ? std::optional<std::size_t>(looked->object)
                                                                   : std::nullopt;
    for (const auto& box : game_.world_.map().boxes()) {
        if (glm::distance(box.centre, eye) > kBoxReach) continue;
        // The eight corners, turned as the box is (see CollisionBox).
        const float c = std::cos(box.yawRadians);
        const float s = std::sin(box.yawRadians);
        std::array<std::optional<glm::vec2>, 8> corners;
        for (int i = 0; i < 8; ++i) {
            const glm::vec3 local{(i & 1) ? box.halfSize.x : -box.halfSize.x, (i & 2) ? box.halfSize.y : -box.halfSize.y,
                                  (i & 4) ? box.halfSize.z : -box.halfSize.z};
            const glm::vec3 world = box.centre + glm::vec3(c * local.x + s * local.z, local.y, -s * local.x + c * local.z);
            corners[static_cast<std::size_t>(i)] = toCanvas(viewProjection, world);
        }
        const glm::vec4 colour = lookedObject == box.object ? kLookedAtColour : kBoxColour;
        // The twelve edges join corners that differ in one coordinate.
        for (int a = 0; a < 8; ++a) {
            for (const int bit : {1, 2, 4}) {
                const int b = a | bit;
                if (b == a) continue;
                const auto& from = corners[static_cast<std::size_t>(a)];
                const auto& to = corners[static_cast<std::size_t>(b)];
                if (from && to) drawLine(ui, *from, *to, colour);
            }
        }
    }
}

void DebugTools::drawObjectLabels(const glm::mat4& viewProjection, const glm::vec3& eye) {
    for (std::size_t i = 0; i < objects_.size(); ++i) {
        const auto& o = objects_[i];
        const glm::vec3 at{static_cast<float>(o.x), static_cast<float>(o.y), static_cast<float>(o.z)};
        if (glm::distance(at, eye) > kLabelReach) continue;
        if (const auto point = toCanvas(viewProjection, at)) {
            drawLabel(*point, "#" + std::to_string(i) + " " + o.modelName, kObjectLabelColour);
        }
    }
}

void DebugTools::drawMarkers(const glm::mat4& viewProjection) {
    const auto& world = game_.world_;
    for (const auto& pickup : world.pickups()) {
        if (pickup.taken || pickup.hidden) continue;
        const auto point = toCanvas(viewProjection, pickup.centre + glm::vec3(0.0f, pickup.halfSize.y + 40.0f, 0.0f));
        if (!point) continue;
        std::string what = pickup.kind == game::PickupKind::Health            ? "HEALTH " + std::to_string(pickup.amount)
                           : pickup.kind == game::PickupKind::PromotionPoints ? "POINTS " + std::to_string(pickup.amount)
                           : pickup.weapon() ? std::string(game::weaponSpec(*pickup.weapon()).fallbackName)
                                             : "ITEM " + std::to_string(pickup.item);
        drawLabel(*point, "CRATE " + what, kMarkerColour);
    }
    for (const auto& objective : world.objectives()) {
        if (objective.done) continue;
        std::string what = "OBJECTIVE TYPE " + std::to_string(objective.type) + " GROUP " + std::to_string(objective.group);
        if (objective.object < objects_.size()) {
            const auto& o = objects_[objective.object];
            const glm::vec3 at{static_cast<float>(o.x), static_cast<float>(o.y) + 120.0f, static_cast<float>(o.z)};
            if (const auto point = toCanvas(viewProjection, at)) drawLabel(*point, what, kMarkerColour);
        }
        if (objective.target != glm::vec3(0.0f)) {
            if (const auto point = toCanvas(viewProjection, objective.target)) drawLabel(*point, "TARGET OF " + what, kMarkerColour);
        }
    }
}

void DebugTools::drawHogInfo(const glm::mat4& viewProjection) {
    const auto& world = game_.world_;
    static constexpr std::array kStates{"STANDING", "RUNNING", "WALKING BACK", "TURNING",
                                        "SWIMMING", "AIRBORNE", "LANDING", "DEAD"};
    for (std::size_t i = 0; i < world.hogs().size(); ++i) {
        const auto& hog = world.hogs()[i];
        const auto point = toCanvas(viewProjection, hog.position + glm::vec3(0.0f, 330.0f, 0.0f));
        if (!point) continue;
        const auto state = static_cast<std::size_t>(hog.motion.state);
        const auto& animation = animationFor(i) ? *animationFor(i) : hog.animation;
        std::string text = "#" + std::to_string(i) + " T" + std::to_string(hog.team) + " " +
                           std::string(hog.characterClass ? hog.characterClass->id : "?") + " " +
                           formatNumber(hog.health) + "HP " + (state < kStates.size() ? kStates[state] : "?") +
                           " A" + std::to_string(animation.animation()) + " F" + formatNumber(animation.frame());
        if (hog.invulnerable) text += " INV";
        drawLabel(*point, text, kHogColour);
    }
}

void DebugTools::drawLookPanel() {
    auto& ui = game_.interface_.renderer();
    const auto& font = debugFont(game_.interface_);
    const float line = lineHeight(game_.interface_);
    const render::Camera camera = viewCamera();
    std::vector<std::string> lines;
    lines.push_back("CAMERA " + formatPoint(camera.position) + " YAW " + formatNumber(camera.yawDegrees) + " PITCH " +
                    formatNumber(camera.pitchDegrees) + (freeCameraOn_ ? " (FREE)" : ""));
    if (const auto active = game_.world_.activeHog()) {
        const auto& hog = game_.world_.hogs()[*active];
        lines.push_back("HOG #" + std::to_string(*active) + " AT " + formatPoint(hog.position) + " YAW " +
                        formatNumber(glm::degrees(hog.yawRadians)));
    }
    if (const auto target = lookTarget()) {
        lines.push_back("LOOKING AT " + formatPoint(target->point) + ", " + formatNumber(target->distance) + " AWAY");
        // Long descriptions are cut into lines that fit the panel.
        const std::string description = shown(describeLook(*target));
        constexpr std::size_t kCharactersPerLine = 70;
        for (std::size_t start = 0; start < description.size(); start += kCharactersPerLine) {
            lines.push_back(description.substr(start, kCharactersPerLine));
        }
    } else {
        lines.push_back("LOOKING AT THE SKY");
    }
    float widest = 0.0f;
    for (const auto& text : lines) widest = std::max(widest, render::UiRenderer::textWidth(font, text));
    // Under the HUD's top tube, at the left.
    constexpr float kPanelTop = 70.0f;
    ui.drawRect(4.0f, kPanelTop, widest + 8.0f, line * static_cast<float>(lines.size()) + 6.0f, kPanelColour);
    float y = kPanelTop + 3.0f;
    for (const auto& text : lines) {
        ui.drawText(font, text, 8.0f, y);
        y += line;
    }
}

void DebugTools::drawStatusLine() {
    auto& ui = game_.interface_.renderer();
    const auto& font = debugFont(game_.interface_);
    std::string text = "DEBUG " + shown(game_.mapName());
    if (session_.mission) text += " M" + std::to_string(*session_.mission);
    text += " " + shown(session_.rules);
    if (!time_.label().empty()) text += "  -  " + time_.label();
    if (freeCameraOn_) text += "  -  FREE CAMERA";
    if (infiniteHealth_) text += "  -  INF HEALTH";
    if (game_.world_.debugInfiniteAmmo()) text += "  -  INF AMMO";
    if (previewHog_) {
        const std::string name(scene::animationName(preview_.animation()));
        text += "  -  ANIM " + std::to_string(preview_.animation()) + " " + shown(name) + " F" +
                formatNumber(preview_.frame());
    }
    if (statusSecondsLeft_ > 0.0) text += "  -  " + status_;
    const float line = lineHeight(game_.interface_);
    const float y = render::kCanvasHeight - line - 2.0f;
    ui.drawRect(0.0f, y - 2.0f, render::UiRenderer::textWidth(font, text) + 8.0f, line + 4.0f, kPanelColour);
    render::TextStyle style;
    style.colour = kStatusColour;
    ui.drawText(font, text, 4.0f, y, style);
}

void DebugTools::drawNoteForm() {
    auto& ui = game_.interface_.renderer();
    const auto& font = debugFont(game_.interface_);
    const float line = lineHeight(game_.interface_) + 4.0f;
    const std::array<std::string, 2> hints{"UP/DOWN: ROW. LEFT/RIGHT: CHANGE. TYPE THE TEXT.",
                                           "ENTER SAVES, ESC THROWS THE NOTE AWAY."};
    constexpr float kValueColumn = 90.0f;
    constexpr std::size_t kVisibleText = 64;  // characters of the text shown
    float width = kValueColumn + render::UiRenderer::textWidth(font, std::string(kVisibleText + 3, 'M')) * 0.75f;
    for (const auto& hint : hints) width = std::max(width, render::UiRenderer::textWidth(font, hint) + 16.0f);
    width = std::min(width, ui.canvasWidth() - 20.0f);
    const float x = (ui.canvasWidth() - width) / 2.0f;
    const float y = 150.0f;
    ui.drawRect(x, y, width, line * 7.0f, colours::kPanel);

    render::TextStyle title;
    title.colour = colours::kTitle;
    ui.drawText(font, "DEFECT NOTE: " + shown(pendingContext_.map), x + 8.0f, y + 6.0f, title);

    const auto rowY = [&](int index) { return y + 6.0f + line * static_cast<float>(index); };
    const auto row = [&](int index, debug::NoteForm::Row which, const std::string& label, const std::string& value) {
        if (form_.row() == which) ui.drawRect(x + 4.0f, rowY(index) - 2.0f, width - 8.0f, line, kFormHighlight);
        ui.drawText(font, label, x + 8.0f, rowY(index));
        ui.drawText(font, value, x + kValueColumn, rowY(index));
    };
    row(1, debug::NoteForm::Row::Category, "CATEGORY", "< " + std::string(debug::categoryLabel(form_.category())) + " >");
    row(2, debug::NoteForm::Row::Severity, "SEVERITY", "< " + std::string(debug::severityLabel(form_.severity())) + " >");
    // The end of a long text, so the cursor stays in view; the cursor is a
    // bar (the font has no underscore).
    std::string text = shown(form_.text());
    if (text.size() > kVisibleText) text = "..." + text.substr(text.size() - kVisibleText);
    row(3, debug::NoteForm::Row::Text, "TEXT", text);
    const float cursorX = x + kValueColumn + render::UiRenderer::textWidth(font, text) + 1.0f;
    ui.drawRect(cursorX, rowY(3), 2.0f, lineHeight(game_.interface_) - 2.0f, colours::kSelected);

    render::TextStyle hint;
    hint.colour = colours::kDisabled;
    for (std::size_t i = 0; i < hints.size(); ++i) {
        ui.drawText(font, hints[i], x + 8.0f, rowY(4) + 6.0f + line * static_cast<float>(i), hint);
    }
}

void DebugTools::drawHelp() {
    auto& ui = game_.interface_.renderer();
    const auto& font = debugFont(game_.interface_);
    const std::vector<std::string> lines{
        "DEBUG KEYS",
        "F1  DEBUG MENU (OVERLAYS, CHEATS, ANIMATIONS, NOTES, REPORT)",
        "F2  FREE CAMERA: WASD FLY, Q/E DOWN/UP, SHIFT FASTER, ARROWS OR RIGHT MOUSE LOOK",
        "F3  OVERLAYS ON/OFF",
        "F5  PAUSE    F6  ONE STEP    F7  SPEED X1, X1/2, X1/4",
        "F8  TELEPORT THE HOG TO THE POINT AT THE MIDDLE OF THE SCREEN",
        "F9  WRITE A DEFECT NOTE (WITH A SCREENSHOT)",
        "F10 NOTES LIST: ENTER FLIES THERE, R RESOLVED / OPEN",
        "F11 NEXT ANIMATION ON THE HOG (SHIFT: PREVIOUS)",
        "F12 SCREENSHOT",
        "",
        "ENTER OR ESC CLOSES",
    };
    const float line = lineHeight(game_.interface_) + 2.0f;
    float widest = 0.0f;
    for (const auto& text : lines) widest = std::max(widest, render::UiRenderer::textWidth(font, text));
    const float x = (ui.canvasWidth() - widest) / 2.0f;
    const float y = 120.0f;
    ui.drawRect(x - 10.0f, y - 8.0f, widest + 20.0f, line * static_cast<float>(lines.size()) + 16.0f, colours::kPanel);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        render::TextStyle style;
        if (i == 0) style.colour = colours::kTitle;
        ui.drawText(font, lines[i], x, y + line * static_cast<float>(i), style);
    }
}

} // namespace openhogs::gameapp
