// NoteForm.h
//
// The form the debug environment opens with F9 to write a defect note
// while playing: a category and a severity, chosen with the arrow keys,
// and a line of text typed on the keyboard.
//
//     CATEGORY   < OBJECT >       (up / down: which row; left / right: change it)
//     SEVERITY   < OBVIOUS >
//     TEXT       the tree floats_ (typing always goes into the text)
//     Enter saves, Esc throws the note away.
//
// The form only keeps what is chosen and typed; the game (DebugTools)
// draws it, collects the context and saves the note. It remembers the
// last category and severity between notes, because several notes in a
// row are often about the same kind of thing.

#pragma once

#include "openhogs/debug/DefectNote.h"
#include "openhogs/ui/Menu.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace openhogs::debug {

class NoteForm {
public:
    enum class Row { Category, Severity, Text };
    enum class Result { None, Save, Cancel };

    // The longest text accepted, in bytes: a note is a line, not a report.
    static constexpr std::size_t kMaxTextBytes = 300;

    // Opens the form with an empty text.
    void open();
    void close() { open_ = false; }
    bool isOpen() const { return open_; }

    // Up / down move between the rows, left / right change the category or
    // the severity, Confirm saves and Back cancels (both close the form).
    Result handle(ui::MenuInput input);

    // Typed text (UTF-8) goes into the note, up to kMaxTextBytes.
    void type(std::string_view text);
    // Backspace: takes away the last character (a whole UTF-8 sequence).
    void erase();

    Row row() const { return row_; }
    DefectCategory category() const { return category_; }
    Severity severity() const { return severity_; }
    const std::string& text() const { return text_; }

private:
    bool open_ = false;
    Row row_ = Row::Category;
    DefectCategory category_ = DefectCategory::Map;
    Severity severity_ = Severity::Obvious;
    std::string text_;
};

} // namespace openhogs::debug
