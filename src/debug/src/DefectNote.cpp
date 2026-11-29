// DefectNote.cpp - see DefectNote.h for an overview.

#include "openhogs/debug/DefectNote.h"

#include <algorithm>
#include <cstddef>
#include <locale>
#include <map>
#include <sstream>

namespace openhogs::debug {

namespace {

// The fence that opens a note's data block. The language name keeps it
// apart from any other code block someone might paste into a file.
constexpr std::string_view kBlockStart = "```openhogs-note";
constexpr std::string_view kBlockEnd = "```";

struct CategoryNames {
    DefectCategory category;
    std::string_view key;
    std::string_view label;
};
constexpr std::array kCategoryNames{
    CategoryNames{DefectCategory::Map, "map", "MAP / TERRAIN"},
    CategoryNames{DefectCategory::Object, "object", "OBJECT"},
    CategoryNames{DefectCategory::Graphics, "graphics", "GRAPHICS"},
    CategoryNames{DefectCategory::Animation, "animation", "ANIMATION"},
    CategoryNames{DefectCategory::Event, "event", "GAME EVENT"},
    CategoryNames{DefectCategory::Hud, "hud", "HUD / SCREENS"},
    CategoryNames{DefectCategory::Audio, "audio", "AUDIO"},
    CategoryNames{DefectCategory::Multiplayer, "multiplayer", "MULTIPLAYER"},
    CategoryNames{DefectCategory::Ai, "ai", "COMPUTER PLAYER"},
    CategoryNames{DefectCategory::Other, "other", "OTHER"},
};

struct SeverityNames {
    Severity severity;
    std::string_view key;
    std::string_view label;
};
constexpr std::array kSeverityNames{
    SeverityNames{Severity::Blocking, "blocking", "BLOCKING"},
    SeverityNames{Severity::Obvious, "obvious", "OBVIOUS"},
    SeverityNames{Severity::Minor, "minor", "MINOR"},
};

// Notes hold a single line of text: a line break would end the field.
std::string oneLine(std::string text) {
    std::replace(text.begin(), text.end(), '\n', ' ');
    std::replace(text.begin(), text.end(), '\r', ' ');
    return text;
}

// Numbers are written and read the same way whatever the user's locale
// (a comma as decimal point would break the files between computers).
std::ostringstream numberStream() {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out.setf(std::ios::fixed);
    out.precision(1);
    return out;
}

std::string formatVector(const glm::vec3& v) {
    auto out = numberStream();
    out << v.x << ' ' << v.y << ' ' << v.z;
    return out.str();
}

std::string formatNumber(float value) {
    auto out = numberStream();
    out << value;
    return out.str();
}

// Reads `count` numbers from `text`; std::nullopt if there are fewer.
std::optional<std::vector<float>> readNumbers(const std::string& text, std::size_t count) {
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    std::vector<float> numbers(count);
    for (auto& number : numbers) {
        if (!(in >> number)) return std::nullopt;
    }
    return numbers;
}

std::optional<int> readInt(const std::string& text) {
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    int value = 0;
    if (!(in >> value)) return std::nullopt;
    return value;
}

std::string trim(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) return {};
    const auto last = text.find_last_not_of(" \t\r");
    return std::string(text.substr(first, last - first + 1));
}

// The "key: value" lines of one data block.
using Fields = std::map<std::string, std::string, std::less<>>;

std::optional<DefectNote> noteFromFields(const Fields& fields) {
    const auto get = [&](std::string_view key) -> std::string {
        const auto found = fields.find(key);
        return found == fields.end() ? std::string() : found->second;
    };
    DefectNote note;
    const auto id = readInt(get("id"));
    const auto category = parseCategory(get("category"));
    const auto severity = parseSeverity(get("severity"));
    if (!id || !category || !severity) return std::nullopt;  // not a usable note
    note.id = *id;
    note.category = *category;
    note.severity = *severity;
    note.created = get("created");
    note.resolved = get("status") == "resolved";
    note.text = get("text");
    note.screenshot = get("screenshot");

    NoteContext& context = note.context;
    context.map = get("map");
    context.mission = readInt(get("mission"));
    context.rules = get("rules");
    if (const auto camera = readNumbers(get("camera"), 5)) {
        context.cameraPosition = {(*camera)[0], (*camera)[1], (*camera)[2]};
        context.cameraYawDegrees = (*camera)[3];
        context.cameraPitchDegrees = (*camera)[4];
    }
    context.freeCamera = get("camera-mode") == "free";
    context.turn = readInt(get("turn")).value_or(-1);
    context.team = readInt(get("team")).value_or(-1);
    context.hog = readInt(get("hog")).value_or(-1);
    context.hogClass = get("hog-class");
    if (const auto position = readNumbers(get("hog-position"), 3)) {
        context.hogPosition = {(*position)[0], (*position)[1], (*position)[2]};
    }
    context.weapon = get("weapon");
    context.lookedAt = get("looked-at");
    context.version = get("version");
    return note;
}

} // namespace

std::string_view categoryKey(DefectCategory category) {
    for (const auto& names : kCategoryNames) {
        if (names.category == category) return names.key;
    }
    return "other";
}

std::string_view categoryLabel(DefectCategory category) {
    for (const auto& names : kCategoryNames) {
        if (names.category == category) return names.label;
    }
    return "OTHER";
}

std::optional<DefectCategory> parseCategory(std::string_view key) {
    for (const auto& names : kCategoryNames) {
        if (names.key == key) return names.category;
    }
    return std::nullopt;
}

std::string_view severityKey(Severity severity) {
    for (const auto& names : kSeverityNames) {
        if (names.severity == severity) return names.key;
    }
    return "obvious";
}

std::string_view severityLabel(Severity severity) {
    for (const auto& names : kSeverityNames) {
        if (names.severity == severity) return names.label;
    }
    return "OBVIOUS";
}

std::optional<Severity> parseSeverity(std::string_view key) {
    for (const auto& names : kSeverityNames) {
        if (names.key == key) return names.severity;
    }
    return std::nullopt;
}

std::string formatNote(const DefectNote& note) {
    const NoteContext& context = note.context;
    std::ostringstream out;
    // For people: the heading, the text, the picture.
    out << "## #" << note.id << " · " << (note.resolved ? "RESOLVED" : "OPEN") << " · "
        << severityLabel(note.severity) << " · " << categoryLabel(note.category) << " · " << context.map << "\n\n";
    out << (note.text.empty() ? "(no text)" : oneLine(note.text)) << "\n\n";
    if (!note.screenshot.empty()) out << "![screenshot](" << note.screenshot << ")\n\n";

    // For programs: every field, one per line.
    out << kBlockStart << "\n";
    out << "id: " << note.id << "\n";
    out << "created: " << note.created << "\n";
    out << "status: " << (note.resolved ? "resolved" : "open") << "\n";
    out << "category: " << categoryKey(note.category) << "\n";
    out << "severity: " << severityKey(note.severity) << "\n";
    out << "text: " << oneLine(note.text) << "\n";
    if (!note.screenshot.empty()) out << "screenshot: " << note.screenshot << "\n";
    out << "map: " << context.map << "\n";
    if (context.mission) out << "mission: " << *context.mission << "\n";
    if (!context.rules.empty()) out << "rules: " << context.rules << "\n";
    out << "camera: " << formatVector(context.cameraPosition) << ' ' << formatNumber(context.cameraYawDegrees) << ' '
        << formatNumber(context.cameraPitchDegrees) << "\n";
    out << "camera-mode: " << (context.freeCamera ? "free" : "game") << "\n";
    if (context.turn >= 0) out << "turn: " << context.turn << "\n";
    if (context.team >= 0) out << "team: " << context.team << "\n";
    if (context.hog >= 0) {
        out << "hog: " << context.hog << "\n";
        out << "hog-class: " << context.hogClass << "\n";
        out << "hog-position: " << formatVector(context.hogPosition) << "\n";
        out << "weapon: " << context.weapon << "\n";
    }
    if (!context.lookedAt.empty()) out << "looked-at: " << oneLine(context.lookedAt) << "\n";
    out << "version: " << context.version << "\n";
    out << kBlockEnd << "\n\n";
    return out.str();
}

std::vector<DefectNote> parseNotes(std::string_view markdown) {
    std::vector<DefectNote> notes;
    std::optional<Fields> block;  // inside a data block
    std::size_t start = 0;
    while (start < markdown.size()) {
        auto end = markdown.find('\n', start);
        if (end == std::string_view::npos) end = markdown.size();
        const std::string line = trim(markdown.substr(start, end - start));
        start = end + 1;

        if (!block) {
            if (line == kBlockStart) block.emplace();
            continue;
        }
        if (line == kBlockEnd) {
            if (auto note = noteFromFields(*block)) notes.push_back(std::move(*note));
            block.reset();
            continue;
        }
        const auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        (*block)[trim(std::string_view(line).substr(0, colon))] = trim(std::string_view(line).substr(colon + 1));
    }
    return notes;
}

} // namespace openhogs::debug
