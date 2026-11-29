// Tests for the defect notes of the debug environment: debug::DefectNote
// (the Markdown format), debug::NoteStore (the notes folder and the
// report) and debug::NoteForm (writing a note in the game).
//
// The notes are how defects found while playing reach the fixes: a note
// that is lost, read back wrong, counted twice or given a duplicate id
// means a defect that is never fixed or a fix made in the wrong place.

#include "openhogs/debug/DefectNote.h"
#include "openhogs/debug/NoteForm.h"
#include "openhogs/debug/NoteStore.h"

#include "../support/TempDirectory.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <sstream>

using namespace openhogs::debug;
using Catch::Approx;

namespace {

DefectNote sampleNote() {
    DefectNote note;
    note.created = "2026-11-29 20:41:05";
    note.category = DefectCategory::Object;
    note.severity = Severity::Blocking;
    note.text = "The tree floats: about 40 units above the ground";
    note.screenshot = "screens/20261129-204105-KEEP.png";
    note.context.map = "KEEP";
    note.context.mission = 7;
    note.context.rules = "ps1";
    note.context.cameraPosition = {1200.5f, -340.0f, 800.0f};
    note.context.cameraYawDegrees = 45.0f;
    note.context.cameraPitchDegrees = -12.5f;
    note.context.freeCamera = true;
    note.context.turn = 4;
    note.context.team = 1;
    note.context.hog = 3;
    note.context.hogClass = "grunt";
    note.context.hogPosition = {100.0f, 20.0f, -300.0f};
    note.context.weapon = "GRENADE";
    note.context.lookedAt = "object 12 TREE3 at 100,20,300";
    note.context.version = "0.1.0";
    return note;
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

} // namespace

// Every field written is read back as it was, or the fix would be made
// at the wrong place (camera, hog position) or for the wrong mission.
TEST_CASE("A defect note survives being written and read back", "[debug]") {
    DefectNote note = sampleNote();
    note.id = 12;
    const auto read = parseNotes(formatNote(note));
    REQUIRE(read.size() == 1);
    const auto& back = read.front();
    CHECK(back.id == 12);
    CHECK(back.created == note.created);
    CHECK(back.category == DefectCategory::Object);
    CHECK(back.severity == Severity::Blocking);
    CHECK(back.text == note.text);
    CHECK(back.screenshot == note.screenshot);
    CHECK_FALSE(back.resolved);
    CHECK(back.context.map == "KEEP");
    CHECK(back.context.mission == 7);
    CHECK(back.context.rules == "ps1");
    CHECK(back.context.cameraPosition.x == Approx(1200.5f));
    CHECK(back.context.cameraPosition.y == Approx(-340.0f));
    CHECK(back.context.cameraPitchDegrees == Approx(-12.5f));
    CHECK(back.context.freeCamera);
    CHECK(back.context.turn == 4);
    CHECK(back.context.hog == 3);
    CHECK(back.context.hogClass == "grunt");
    CHECK(back.context.hogPosition.z == Approx(-300.0f));
    CHECK(back.context.weapon == "GRENADE");
    CHECK(back.context.lookedAt == note.context.lookedAt);
}

// A note is one line of data: a line break typed or pasted into it must
// not cut the field and lose the rest of the note.
TEST_CASE("A note's text stays on one line in the file", "[debug]") {
    DefectNote note = sampleNote();
    note.text = "first line\nsecond line";
    const auto read = parseNotes(formatNote(note));
    REQUIRE(read.size() == 1);
    CHECK(read.front().text == "first line second line");
    CHECK(read.front().context.map == "KEEP");
}

// The files are meant to be edited by hand (Claude and the tester both
// read them): a broken block must cost only that note, and ordinary code
// blocks are not notes.
TEST_CASE("Broken or foreign blocks in a notes file are skipped", "[debug]") {
    DefectNote good = sampleNote();
    good.id = 2;
    const std::string text = "# notes\n\n```cpp\nint id: 3;\n```\n\n"
                             "```openhogs-note\nid: 1\ncategory: nonsense\nseverity: minor\n```\n\n" +
                             formatNote(good);
    const auto read = parseNotes(text);
    REQUIRE(read.size() == 1);
    CHECK(read.front().id == 2);
}

// Ids must be unique across every file of the folder: "note 3" in the
// report and in the game's list must be one note.
TEST_CASE("Notes get increasing ids across days and maps", "[debug]") {
    openhogs::tests::TempDirectory folder;
    NoteStore store(folder.path());
    DefectNote keep = sampleNote();
    DefectNote boom = sampleNote();
    boom.context.map = "BOOM";
    DefectNote nextDay = sampleNote();
    nextDay.created = "2026-11-30 09:00:00";

    CHECK(store.add(keep) == 1);
    CHECK(store.add(boom) == 2);
    CHECK(store.add(nextDay) == 3);
    CHECK(store.add(keep) == 4);  // back in the first file

    CHECK(std::filesystem::exists(folder.path() / "2026-11-29-KEEP.md"));
    CHECK(std::filesystem::exists(folder.path() / "2026-11-29-BOOM.md"));
    CHECK(std::filesystem::exists(folder.path() / "2026-11-30-KEEP.md"));
    const auto all = store.all();
    REQUIRE(all.size() == 4);
    CHECK(all.front().id == 1);
    CHECK(all.back().id == 4);
    CHECK(parseNotes(readFile(folder.path() / "2026-11-29-KEEP.md")).size() == 2);
}

// Marking a note resolved changes that note only, in its own file, and
// keeps the others: the notes list's R key must never lose notes.
TEST_CASE("Resolving a note rewrites only its status", "[debug]") {
    openhogs::tests::TempDirectory folder;
    NoteStore store(folder.path());
    store.add(sampleNote());
    store.add(sampleNote());

    CHECK(store.setResolved(2, true));
    CHECK_FALSE(store.setResolved(99, true));
    const auto all = store.all();
    REQUIRE(all.size() == 2);
    CHECK_FALSE(all[0].resolved);
    CHECK(all[1].resolved);
    CHECK(all[1].text == sampleNote().text);
    CHECK(store.setResolved(2, false));
    CHECK_FALSE(store.all()[1].resolved);
}

// The report gathers every note once (it lies in the same folder, but
// must not be read as notes again), the open ones first and worst first,
// so the most important defects are at the top.
TEST_CASE("The report lists open notes by severity and is not read back as notes", "[debug]") {
    openhogs::tests::TempDirectory folder;
    NoteStore store(folder.path());
    DefectNote minor = sampleNote();
    minor.severity = Severity::Minor;
    minor.text = "minor one";
    DefectNote blocking = sampleNote();
    blocking.text = "blocking one";
    DefectNote fixed = sampleNote();
    fixed.text = "fixed one";
    store.add(minor);
    store.add(blocking);
    store.setResolved(store.add(fixed), true);

    const auto path = store.writeReport();
    CHECK(path.filename() == "report.md");
    const std::string report = readFile(path);
    CHECK(report.find("3 notes, 2 open, 1 resolved") != std::string::npos);
    CHECK(report.find("blocking one") < report.find("minor one"));
    CHECK(report.find("minor one") < report.find("fixed one"));
    CHECK(parseNotes(report).size() == 3);
    CHECK(store.all().size() == 3);  // the report did not double them
}

// The form starts on the text (most notes need only that), remembers the
// last category between notes and wraps round the lists.
TEST_CASE("The note form chooses a category and severity with the arrows", "[debug]") {
    using openhogs::ui::MenuInput;
    NoteForm form;
    form.open();
    CHECK(form.row() == NoteForm::Row::Text);
    form.handle(MenuInput::Up);
    form.handle(MenuInput::Up);
    CHECK(form.row() == NoteForm::Row::Category);
    form.handle(MenuInput::Left);  // from the first category round to the last
    CHECK(form.category() == DefectCategory::Other);
    form.handle(MenuInput::Down);
    form.handle(MenuInput::Right);
    CHECK(form.severity() == Severity::Minor);
    CHECK(form.handle(MenuInput::Confirm) == NoteForm::Result::Save);
    CHECK_FALSE(form.isOpen());

    form.open();
    CHECK(form.text().empty());
    CHECK(form.category() == DefectCategory::Other);  // remembered
    CHECK(form.handle(MenuInput::Back) == NoteForm::Result::Cancel);
}

// Italian accents are typed as several bytes: backspace must take a whole
// letter and the length limit must never leave half a letter in the file.
TEST_CASE("The note form types and erases whole UTF-8 letters", "[debug]") {
    NoteForm form;
    form.open();
    form.type("perch\xC3\xA9");  // perché
    form.erase();
    CHECK(form.text() == "perch");
    form.type("\n\tx");
    CHECK(form.text() == "perchx");

    form.open();
    form.type(std::string(NoteForm::kMaxTextBytes - 1, 'a'));
    form.type("\xC3\xA9");  // only one byte would fit
    CHECK(form.text().size() == NoteForm::kMaxTextBytes - 1);
}
