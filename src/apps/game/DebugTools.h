// DebugTools.h
//
// The debug environment inside a match (`openhogs --debug`): tools to look
// at a map from anywhere, try things at once and write down what is wrong
// while playing. The logic that can be tested on its own lives in the
// debug module (src/debug); this class connects it to the match, draws it
// and reads the keys.
//
// Keys (the F keys, so they never clash with the player's controls):
//   F1   the debug menu: every tool below, the overlays one by one, the
//        cheats, the animation player, the notes list and the report
//   F2   free camera on / off (WASD fly, Q/E down / up, Shift faster,
//        arrows or right mouse look)
//   F3   overlays on / off (collision boxes, object numbers, what is at the
//        middle of the screen, crates and objectives, hogs' state)
//   F5   pause / go on            F6   one step (when paused)
//   F7   speed: x1, x1/2, x1/4    F8   teleport the hog to the point looked at
//   F9   write a defect note (a screenshot is taken first)
//   F10  the notes list: Enter flies there, R marks resolved / open
//   F11  play the next animation on the hog in play (F1 to choose one)
//
// The match keeps its own keys; the debug pages take the keyboard while
// they are open, and the free camera takes the movement keys.
//
// DebugTools is a friend of Game: it changes the world, the camera and the
// computer's teams directly, as a debugger would, instead of widening
// Game's interface for normal play with things only testing needs.

#pragma once

#include "Game.h"

#include "openhogs/debug/DefectNote.h"
#include "openhogs/debug/FreeCamera.h"
#include "openhogs/debug/LookProbe.h"
#include "openhogs/debug/NoteForm.h"
#include "openhogs/debug/NoteStore.h"
#include "openhogs/debug/TimeControl.h"
#include "openhogs/formats/MapObjects.h"
#include "openhogs/game/AnimationPlayer.h"
#include "openhogs/render/Camera.h"
#include "openhogs/ui/Menu.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

union SDL_Event;

namespace openhogs::gameapp {

class DebugTools {
public:
    DebugTools(Game& game, const core::VirtualFileSystem& vfs, DebugSession session);

    // An input event, before the match sees it. std::nullopt: not for the
    // debug tools (the match handles it as usual).
    std::optional<GameRequest> handleEvent(const SDL_Event& event);

    // How long the match moves on in a frame of `realSeconds` (pause, slow
    // motion, single steps).
    double gameSeconds(double realSeconds, double stepSeconds) { return time_.gameSeconds(realSeconds, stepSeconds); }

    // Once a frame: the free camera moves in real time, the animation
    // player with the match's time.
    void update(double realSeconds, double gameSeconds);

    // The hog in play must not move: the free camera or a debug page has
    // the keys.
    bool holdsPlayerInput() const;

    bool freeCameraOn() const { return freeCameraOn_; }
    render::Camera freeCamera() const;

    // The animation the player shows on a hog instead of its own, if any.
    const game::AnimationPlayer* animationFor(std::size_t hog) const;

    // The overlays, the status line and the open page (between the UI
    // renderer's begin() and end()).
    void draw(int width, int height);

    // F9 asks the application for a screenshot (GameRequest::DebugScreenshot)
    // to this file, then calls screenshotTaken() to open the note form.
    const std::filesystem::path& screenshotPath() const { return pendingScreenshot_; }
    void screenshotTaken(bool saved);

private:
    // Overlays that can be switched on one by one in the debug menu.
    struct Overlays {
        bool boxes = false;
        bool objects = false;
        bool look = false;
        bool markers = false;
        bool hogs = false;
        bool any() const { return boxes || objects || look || markers || hogs; }
    };

    // --- input ---
    std::optional<GameRequest> handleKey(const SDL_Event& event);
    std::optional<GameRequest> handleFormKey(const SDL_Event& event);
    void handleMenuInput(ui::MenuInput input);
    void handleNotesInput(ui::MenuInput input);
    std::optional<GameRequest> startNote();
    void saveNote();

    // --- the tools ---
    void toggleFreeCamera();
    void toggleOverlays();
    void teleportActiveHog();
    void playAnimation(std::size_t animation);
    void stopAnimation();
    void dropCrate();
    void endMatch(bool playerWins);
    void toggleComputerForActiveTeam();
    void setInfiniteHealth(bool on);
    void writeReport();
    void flyToNote(const debug::DefectNote& note);
    void showStatus(std::string message);

    // --- what the game knows ---
    render::Camera viewCamera() const;  // the camera the scene is drawn with
    std::optional<debug::LookTarget> lookTarget() const;
    std::string describeLook(const debug::LookTarget& target) const;
    std::string describeObject(std::size_t object) const;
    debug::NoteContext noteContext() const;
    std::size_t animationCount() const;

    // --- pages ---
    void openMenu();
    void rebuildMenu();
    void openNotes();
    void rebuildNotes();

    // --- drawing ---
    void drawBoxes(const glm::mat4& viewProjection, const glm::vec3& eye);
    void drawObjectLabels(const glm::mat4& viewProjection, const glm::vec3& eye);
    void drawMarkers(const glm::mat4& viewProjection);
    void drawHogInfo(const glm::mat4& viewProjection);
    void drawLookPanel();
    void drawStatusLine();
    void drawNoteForm();
    void drawHelp();
    // A point of the scene on the UI canvas; std::nullopt behind the camera.
    std::optional<glm::vec2> toCanvas(const glm::mat4& viewProjection, const glm::vec3& point) const;
    void drawLabel(const glm::vec2& at, const std::string& text, const glm::vec4& colour);

    Game& game_;
    DebugSession session_;
    debug::NoteStore notes_;
    std::vector<formats::MapObject> objects_;  // the map's .POG, for the overlays

    debug::TimeControl time_;
    debug::FreeCamera freeCam_;
    bool freeCameraOn_ = false;
    float mouseTurnDegrees_ = 0.0f;  // mouse movement since the last update
    float mouseLookDegrees_ = 0.0f;
    Overlays overlays_;
    bool infiniteHealth_ = false;
    std::size_t nextCrateWeapon_ = 0;  // DROP CRATE goes through the weapons

    // The animation player: a hog showing one animation in a loop.
    std::optional<std::size_t> previewHog_;
    game::AnimationPlayer preview_;
    std::size_t chosenAnimation_ = 0;

    // The pages that take the keyboard; at most one is open.
    enum class Page { None, Menu, Notes, Help };
    Page page_ = Page::None;
    ui::Menu menu_;
    ui::Menu notesMenu_;
    std::vector<debug::DefectNote> listedNotes_;

    // A note being written: its screenshot, its context and time, the form.
    debug::NoteForm form_;
    std::filesystem::path pendingScreenshot_;
    std::string pendingCreated_;
    debug::NoteContext pendingContext_;
    bool pausedBeforeNote_ = false;

    std::string status_;          // a message for a few seconds (NOTE #3 SAVED)
    double statusSecondsLeft_ = 0.0;
};

} // namespace openhogs::gameapp
