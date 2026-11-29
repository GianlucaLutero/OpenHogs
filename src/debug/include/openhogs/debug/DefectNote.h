// DefectNote.h
//
// A defect note: something wrong the tester saw while playing in the debug
// environment (`openhogs --debug`), written down in the game with F9.
//
// A note has what the tester typed (a category, a severity and a line of
// text) and what the game knew at that moment (the map, the camera, the
// hog in play, the object or tile looked at...), so that whoever fixes it
// can go back to the same place and see the same thing.
//
// Notes are saved as Markdown, readable as they are, with every field
// also in a fenced data block so a program (NoteStore, the report, or
// Claude reading the report) can read them back exactly:
//
//     ## #3 · OPEN · OBVIOUS · OBJECT · KEEP
//
//     The tree floats above the ground.
//
//     ![screenshot](screens/20261129-204105-KEEP.png)
//
//     ```openhogs-note
//     id: 3
//     created: 2026-11-29 20:41:05
//     status: open
//     ...
//     ```
//
// Only the data block is read back; the heading and the text above it are
// written for people.

#pragma once

#include <glm/glm.hpp>

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace openhogs::debug {

// What kind of defect, to send it to the right block of work.
enum class DefectCategory {
    Map,          // terrain, water, map edges
    Object,       // a map object built or placed wrongly
    Graphics,     // lights, sky, fog, effects
    Animation,    // a hog's animations, the camera's moves
    Event,        // turns, weapons, scripts, campaign
    Hud,          // HUD, labels, menus, screens
    Audio,        // music, sounds, voices
    Multiplayer,  // local multiplayer
    Ai,           // the computer's play
    Other,
};

inline constexpr std::array kAllCategories{
    DefectCategory::Map,   DefectCategory::Object, DefectCategory::Graphics,    DefectCategory::Animation,
    DefectCategory::Event, DefectCategory::Hud,    DefectCategory::Audio,       DefectCategory::Multiplayer,
    DefectCategory::Ai,    DefectCategory::Other,
};

// How bad it is.
enum class Severity {
    Blocking,  // the game cannot go on, or a feature cannot be used
    Obvious,   // anyone would notice it
    Minor,     // a detail
};

inline constexpr std::array kAllSeverities{Severity::Blocking, Severity::Obvious, Severity::Minor};

// The word saved in the files ("object"), which must never change once
// notes exist, and the label shown in the game ("OBJECT").
std::string_view categoryKey(DefectCategory category);
std::string_view categoryLabel(DefectCategory category);
std::optional<DefectCategory> parseCategory(std::string_view key);
std::string_view severityKey(Severity severity);
std::string_view severityLabel(Severity severity);
std::optional<Severity> parseSeverity(std::string_view key);

// What the game knew when the note was taken. Fields the game could not
// fill (no hog in play, nothing looked at) keep their empty defaults.
struct NoteContext {
    std::string map;              // "KEEP"
    std::optional<int> mission;   // the campaign mission being played, if any
    std::string rules;            // "pc" or "ps1"
    glm::vec3 cameraPosition{0.0f};
    float cameraYawDegrees = 0.0f;
    float cameraPitchDegrees = 0.0f;
    bool freeCamera = false;      // the debug camera, not the game's
    int turn = -1;                // the turn number, -1 outside the turns
    int team = -1;                // the team in play
    int hog = -1;                 // the hog in play (index among the map's hogs)
    std::string hogClass;         // its class ("GR")
    glm::vec3 hogPosition{0.0f};
    std::string weapon;           // its selected weapon
    std::string lookedAt;         // the object or tile at the middle of the screen
    std::string version;          // the OpenHogs version
};

struct DefectNote {
    int id = 0;                   // unique among all notes; NoteStore gives it
    std::string created;          // "2026-11-29 20:41:05", local time
    DefectCategory category = DefectCategory::Other;
    Severity severity = Severity::Obvious;
    std::string text;             // one line, as typed
    bool resolved = false;
    std::string screenshot;       // relative to the notes folder; empty if none
    NoteContext context;
};

// The note as a Markdown section (heading, text, screenshot, data block),
// ending with a blank line.
std::string formatNote(const DefectNote& note);

// Every note found in a Markdown text, in the order they appear. Data
// blocks that do not hold a valid note (no id, an unknown category...)
// are skipped, so a hand-edited file loses only what was broken.
std::vector<DefectNote> parseNotes(std::string_view markdown);

} // namespace openhogs::debug
