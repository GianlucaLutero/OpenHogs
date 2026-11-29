// NoteForm.cpp - see NoteForm.h for an overview.

#include "openhogs/debug/NoteForm.h"

#include <algorithm>
#include <iterator>

namespace openhogs::debug {

namespace {

// The next (step +1) or previous (-1) value of a list, wrapping round.
template <typename List, typename Value>
Value stepThrough(const List& list, Value current, int step) {
    const auto at = std::find(std::begin(list), std::end(list), current);
    const auto count = static_cast<int>(std::size(list));
    const int index = static_cast<int>(at - std::begin(list));
    return list[static_cast<std::size_t>(((index + step) % count + count) % count)];
}

bool isContinuationByte(char c) {
    return (static_cast<unsigned char>(c) & 0xC0) == 0x80;  // 10xxxxxx
}

// A UTF-8 character cut by the length limit would be garbage in the file:
// if the last character is not whole, take its bytes away.
void dropIncompleteCharacter(std::string& text) {
    std::size_t lead = text.size();
    while (lead > 0 && isContinuationByte(text[lead - 1])) --lead;
    if (lead == 0) return;
    const auto first = static_cast<unsigned char>(text[lead - 1]);
    const std::size_t length = first < 0x80 ? 1 : first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : 2;
    if (text.size() - (lead - 1) < length) text.resize(lead - 1);
}

} // namespace

void NoteForm::open() {
    open_ = true;
    row_ = Row::Text;  // most notes only need the text: start there
    text_.clear();
}

NoteForm::Result NoteForm::handle(ui::MenuInput input) {
    if (!open_) return Result::None;
    switch (input) {
    case ui::MenuInput::Up:
        row_ = row_ == Row::Text ? Row::Severity : Row::Category;
        break;
    case ui::MenuInput::Down:
        row_ = row_ == Row::Category ? Row::Severity : Row::Text;
        break;
    case ui::MenuInput::Left:
    case ui::MenuInput::Right: {
        const int step = input == ui::MenuInput::Right ? 1 : -1;
        if (row_ == Row::Category) category_ = stepThrough(kAllCategories, category_, step);
        if (row_ == Row::Severity) severity_ = stepThrough(kAllSeverities, severity_, step);
        break;
    }
    case ui::MenuInput::Confirm:
        open_ = false;
        return Result::Save;
    case ui::MenuInput::Back:
        open_ = false;
        return Result::Cancel;
    }
    return Result::None;
}

void NoteForm::type(std::string_view text) {
    if (!open_) return;
    for (const char c : text) {
        if (c == '\n' || c == '\r' || c == '\t') continue;  // a note is one line
        if (text_.size() >= kMaxTextBytes) break;
        text_ += c;
    }
    dropIncompleteCharacter(text_);
}

void NoteForm::erase() {
    if (!open_ || text_.empty()) return;
    // Continuation bytes go with their lead byte: a whole character at once.
    while (!text_.empty() && isContinuationByte(text_.back())) text_.pop_back();
    if (!text_.empty()) text_.pop_back();
}

} // namespace openhogs::debug
