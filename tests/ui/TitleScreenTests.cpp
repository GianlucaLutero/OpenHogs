// Tests for ui::titleWordPlaces (where "press any key" is drawn on the
// title screen).
//
// The three words are separate pictures laid over the helmet: placed
// wrongly they overlap or drift away from each other, and the ripple that
// makes the title look alive would be lost.

#include "openhogs/ui/TitleScreen.h"

#include <catch2/catch_test_macros.hpp>

using namespace openhogs::ui;

namespace {
// The widths of the PC's PRESS.bmp, ANY.bmp and KEY.bmp.
constexpr std::array<int, 3> kWidths{62, 40, 39};
} // namespace

TEST_CASE("The title's words are laid around ANY, ten pixels apart", "[ui][title]") {
    // As FUN_0045cfd0: ANY at x 323, PRESS ending 10 pixels before it and
    // KEY starting 10 pixels after it, so pictures of any width (a
    // language pack's) still read as one line.
    const auto places = titleWordPlaces(kWidths, 0.0);
    CHECK(places[kTitleAny].x == 323);
    CHECK(places[kTitlePress].x == 323 - 10 - 62);
    CHECK(places[kTitleKey].x == 323 + 40 + 10);
    CHECK(titleWordPlaces(kWidths, 0.0, true)[kTitleAny].x == 513);
}

TEST_CASE("The title's words bob five pixels, a quarter of a wave apart", "[ui][title]") {
    // At the start PRESS is at the middle of its wave, ANY a quarter wave
    // ahead (lowest) and KEY half a wave ahead (back to the middle); the
    // wave repeats every 4096 / 5 milliseconds.
    const auto start = titleWordPlaces(kWidths, 0.0);
    CHECK(start[kTitlePress].y == 443);
    CHECK(start[kTitleAny].y == 448);
    CHECK(start[kTitleKey].y == 443);

    const auto quarter = titleWordPlaces(kWidths, 1024.0 / 5.0);
    CHECK(quarter[kTitlePress].y == 448);
    CHECK(quarter[kTitleAny].y == 443);

    const auto again = titleWordPlaces(kWidths, 4096.0 / 5.0);
    CHECK(again[kTitleAny].y == start[kTitleAny].y);
}
