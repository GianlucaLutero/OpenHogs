// TitleScreen.h - the original title screen, shown once after the
// start-up videos: the helmet (Language/Tims/Title/title.bmp) and the
// words "press any key" bobbing under it, until a key, button or click.
//
// The layout and the ripple are ui::titleWordPlaces (from the executable's
// FUN_0045cfd0); this class loads the pictures and draws them. Under both
// rules the pictures are the PC's: the PlayStation's own title ("press
// START button") is not shown, as texts and pictures stay the PC's.

#pragma once

#include "Interface.h"
#include "SoundPlayer.h"

#include "openhogs/core/VirtualFileSystem.h"
#include "openhogs/render/UiRenderer.h"

#include <array>
#include <memory>

namespace openhogs::gameapp {

class TitleScreen {
public:
    explicit TitleScreen(const core::VirtualFileSystem& vfs);

    // False if the helmet picture is missing: then there is no title.
    bool available() const { return picture_ != nullptr; }

    // Advances the ripple; the first call plays the title's sound.
    void update(double seconds, SoundPlayer& sounds);
    void draw(Interface& interface) const;

private:
    std::unique_ptr<render::UiImage> picture_;
    std::array<std::unique_ptr<render::UiImage>, 3> words_;  // PRESS, ANY, KEY (null if missing)
    double milliseconds_ = 0.0;
    bool soundPlayed_ = false;
};

} // namespace openhogs::gameapp
