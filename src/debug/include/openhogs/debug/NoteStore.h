// NoteStore.h
//
// The folder where the debug environment keeps its defect notes
// (DefectNote.h), normally debug/notes/ next to the config folder:
//
//     debug/notes/2026-11-29-KEEP.md      the notes taken on KEEP that day
//     debug/notes/screens/20261129-204105-KEEP.png   their screenshots
//     debug/notes/report.md               all notes together (writeReport)
//
// One file per day and map keeps the files small and easy to look through.
// The folder is ignored by git: the screenshots show the original game's
// graphics, which must never be committed.
//
// Ids are unique across the whole folder, so "note 12" means one note
// whichever file it is in.

#pragma once

#include "openhogs/debug/DefectNote.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace openhogs::debug {

class NoteStore {
public:
    explicit NoteStore(std::filesystem::path folder);

    const std::filesystem::path& folder() const { return folder_; }

    // Where a screenshot taken at `stamp` (a file-name-safe time such as
    // "20261129-204105") on `map` goes; creates the screens folder.
    std::filesystem::path screenshotPath(std::string_view stamp, std::string_view map) const;

    // Saves a new note in the file of its day and map, giving it the next
    // free id (the one passed in is ignored). Returns the id.
    // Throws std::runtime_error if the file cannot be written.
    int add(DefectNote note);

    // Every note of every file in the folder, by id.
    std::vector<DefectNote> all() const;

    // Marks a note resolved (or open again) and rewrites its file.
    // Returns false if there is no note with that id.
    bool setResolved(int id, bool resolved);

    // All notes in one Markdown text: a summary, then the open notes by
    // category, the worst first, then the resolved ones.
    std::string report() const;

    // Writes report() to `path` (default: report.md in the folder) and
    // returns where it went.
    std::filesystem::path writeReport(const std::filesystem::path& path = {}) const;

private:
    struct StoredNote {
        DefectNote note;
        std::filesystem::path file;
    };
    std::vector<StoredNote> load() const;
    void writeFile(const std::filesystem::path& file, const std::vector<DefectNote>& notes) const;
    std::filesystem::path fileFor(const DefectNote& note) const;

    std::filesystem::path folder_;
};

// The name of the notes file of a note: "<date>-<map>.md", the date being
// the first ten characters of `created` ("2026-11-29").
std::string noteFileName(const DefectNote& note);

} // namespace openhogs::debug
