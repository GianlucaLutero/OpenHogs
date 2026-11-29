// NoteStore.cpp - see NoteStore.h for an overview.

#include "openhogs/debug/NoteStore.h"

#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace openhogs::debug {

namespace {

constexpr std::string_view kNotesExtension = ".md";
constexpr std::string_view kReportName = "report.md";

std::string readText(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

// A map name or date safe in a file name: letters, digits, '-' and '_'.
std::string safeName(std::string_view text) {
    std::string safe;
    for (const char c : text) {
        const bool plain = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' ||
                           c == '_';
        safe += plain ? c : '_';
    }
    return safe.empty() ? std::string("unknown") : safe;
}

} // namespace

std::string noteFileName(const DefectNote& note) {
    const std::string date = note.created.size() >= 10 ? note.created.substr(0, 10) : std::string("undated");
    return safeName(date) + "-" + safeName(note.context.map) + std::string(kNotesExtension);
}

NoteStore::NoteStore(std::filesystem::path folder) : folder_(std::move(folder)) {}

std::filesystem::path NoteStore::screenshotPath(std::string_view stamp, std::string_view map) const {
    const auto screens = folder_ / "screens";
    std::filesystem::create_directories(screens);
    return screens / (safeName(stamp) + "-" + safeName(map) + ".png");
}

std::filesystem::path NoteStore::fileFor(const DefectNote& note) const {
    return folder_ / noteFileName(note);
}

std::vector<NoteStore::StoredNote> NoteStore::load() const {
    std::vector<StoredNote> stored;
    std::error_code error;
    if (!std::filesystem::is_directory(folder_, error)) return stored;
    for (const auto& entry : std::filesystem::directory_iterator(folder_)) {
        const auto& path = entry.path();
        // The report repeats every note: reading it would count them twice.
        if (!entry.is_regular_file() || path.extension() != kNotesExtension || path.filename() == kReportName) continue;
        for (auto& note : parseNotes(readText(path))) stored.push_back({std::move(note), path});
    }
    std::sort(stored.begin(), stored.end(), [](const StoredNote& a, const StoredNote& b) { return a.note.id < b.note.id; });
    return stored;
}

void NoteStore::writeFile(const std::filesystem::path& file, const std::vector<DefectNote>& notes) const {
    std::filesystem::create_directories(file.parent_path());
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("cannot write " + file.string());
    out << "# OpenHogs defect notes: " << file.stem().string() << "\n\n";
    out << "Taken in the debug environment (openhogs --debug). Edit the text freely; the data blocks are read back.\n\n";
    for (const auto& note : notes) out << formatNote(note);
}

int NoteStore::add(DefectNote note) {
    const auto stored = load();
    note.id = stored.empty() ? 1 : stored.back().note.id + 1;
    const auto file = fileFor(note);
    std::vector<DefectNote> sameFile;
    for (const auto& existing : stored) {
        if (existing.file == file) sameFile.push_back(existing.note);
    }
    sameFile.push_back(note);
    writeFile(file, sameFile);
    return note.id;
}

std::vector<DefectNote> NoteStore::all() const {
    std::vector<DefectNote> notes;
    for (auto& stored : load()) notes.push_back(std::move(stored.note));
    return notes;
}

bool NoteStore::setResolved(int id, bool resolved) {
    const auto stored = load();
    const auto found = std::find_if(stored.begin(), stored.end(), [&](const StoredNote& s) { return s.note.id == id; });
    if (found == stored.end()) return false;
    std::vector<DefectNote> sameFile;
    for (const auto& other : stored) {
        if (other.file != found->file) continue;
        sameFile.push_back(other.note);
        if (other.note.id == id) sameFile.back().resolved = resolved;
    }
    writeFile(found->file, sameFile);
    return true;
}

std::string NoteStore::report() const {
    const auto notes = all();
    std::ostringstream out;
    out << "# OpenHogs defect report\n\n";

    // The summary: how many notes are open, by category and severity.
    std::size_t open = 0;
    std::map<DefectCategory, std::map<Severity, int>> counts;
    for (const auto& note : notes) {
        if (note.resolved) continue;
        ++open;
        ++counts[note.category][note.severity];
    }
    out << notes.size() << " notes, " << open << " open, " << notes.size() - open << " resolved.\n\n";
    if (open > 0) {
        out << "| Category | Blocking | Obvious | Minor |\n|---|---|---|---|\n";
        for (const auto category : kAllCategories) {
            const auto found = counts.find(category);
            if (found == counts.end()) continue;
            out << "| " << categoryLabel(category);
            for (const auto severity : kAllSeverities) {
                const auto count = found->second.find(severity);
                out << " | " << (count == found->second.end() ? 0 : count->second);
            }
            out << " |\n";
        }
        out << "\n";
    }

    // The open notes by category, the worst first (then the oldest).
    for (const auto category : kAllCategories) {
        std::vector<const DefectNote*> inCategory;
        for (const auto& note : notes) {
            if (!note.resolved && note.category == category) inCategory.push_back(&note);
        }
        if (inCategory.empty()) continue;
        std::stable_sort(inCategory.begin(), inCategory.end(),
                         [](const DefectNote* a, const DefectNote* b) { return a->severity < b->severity; });
        out << "# " << categoryLabel(category) << "\n\n";
        for (const auto* note : inCategory) out << formatNote(*note);
    }

    // The resolved ones last, so the report still says what was fixed.
    bool anyResolved = false;
    for (const auto& note : notes) {
        if (!note.resolved) continue;
        if (!anyResolved) out << "# RESOLVED\n\n";
        anyResolved = true;
        out << formatNote(note);
    }
    return out.str();
}

std::filesystem::path NoteStore::writeReport(const std::filesystem::path& path) const {
    const auto target = path.empty() ? folder_ / kReportName : path;
    if (target.has_parent_path()) std::filesystem::create_directories(target.parent_path());
    std::ofstream out(target, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("cannot write " + target.string());
    out << report();
    return target;
}

} // namespace openhogs::debug
