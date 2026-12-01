// TitleScreen.cpp - see TitleScreen.h.

#include "openhogs/ui/TitleScreen.h"

#include <cmath>
#include <cstddef>
#include <numbers>

namespace openhogs::ui {

namespace {

// The executable's sine table has 4096 steps a turn; the words move 5
// steps a millisecond and are a quarter turn (1024 steps) apart.
constexpr double kStepsPerTurn = 4096.0;
constexpr double kStepsPerMillisecond = 5.0;
constexpr double kStepsBetweenWords = 1024.0;

int bob(double milliseconds, int word) {
    const double steps = std::fmod(word * kStepsBetweenWords + milliseconds * kStepsPerMillisecond, kStepsPerTurn);
    const double sine = std::sin(steps * 2.0 * std::numbers::pi / kStepsPerTurn);
    // The executable truncates sine x -5 to an integer and subtracts it.
    return -static_cast<int>(sine * -kTitleBobPixels);
}

} // namespace

std::array<TitleWordPlace, 3> titleWordPlaces(const std::array<int, 3>& widths, double milliseconds, bool german) {
    const int anyX = german ? kTitleAnyXGerman : kTitleAnyX;
    std::array<TitleWordPlace, 3> places;
    places[kTitlePress].x = anyX - widths[kTitlePress] - kTitleWordGap;
    places[kTitleAny].x = anyX;
    places[kTitleKey].x = anyX + widths[kTitleAny] + kTitleWordGap;
    for (std::size_t word = 0; word < places.size(); ++word) {
        places[word].y = kTitleWordsY + bob(milliseconds, static_cast<int>(word));
    }
    return places;
}

} // namespace openhogs::ui
