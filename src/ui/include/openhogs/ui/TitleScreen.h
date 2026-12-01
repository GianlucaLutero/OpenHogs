// TitleScreen.h - the original title screen: the helmet and "press any key".
//
// After the start-up videos the executable shows Language/Tims/Title/
// title.bmp (640 x 480) with three small pictures over it, the words
// PRESS.bmp, ANY.bmp and KEY.bmp, and waits for a key (FUN_0045cfd0,
// called from the front end's entry when it is entered the first time).
//
// The words sit on a line at y = 443. ANY is at x = 323 (513 when the
// language is German, whose words come in another order); PRESS ends 10
// pixels before it and KEY starts 10 pixels after it. Each word bobs up
// and down by 5 pixels on a sine wave of 4096 steps that advances 5 steps
// a millisecond (a wave every 0.82 seconds), the three a quarter of a wave
// apart, so the words ripple from left to right. The title also plays the
// menu sound 23 (COINFLIP) once when it appears.
//
// Positions are pixels of the 640 x 480 screen; nothing here draws.

#pragma once

#include <array>

namespace openhogs::ui {

inline constexpr int kTitleWordsY = 443;
inline constexpr int kTitleAnyX = 323;        // the middle word, ANY
inline constexpr int kTitleAnyXGerman = 513;  // ...in the German version
inline constexpr int kTitleWordGap = 10;      // pixels between two words
inline constexpr int kTitleBobPixels = 5;
inline constexpr int kTitleSound = 23;        // FESounds/Fesounds.srl: COINFLIP

enum TitleWord { kTitlePress, kTitleAny, kTitleKey };

struct TitleWordPlace {
    int x = 0;
    int y = 0;
};

// Where the three words are drawn `milliseconds` after the title appeared,
// given their pictures' widths (PRESS, ANY, KEY).
std::array<TitleWordPlace, 3> titleWordPlaces(const std::array<int, 3>& widths, double milliseconds,
                                              bool german = false);

} // namespace openhogs::ui
