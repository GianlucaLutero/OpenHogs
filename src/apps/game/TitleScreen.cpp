// TitleScreen.cpp - see TitleScreen.h.

#include "TitleScreen.h"

#include "openhogs/formats/BitmapImage.h"
#include "openhogs/render/UiRenderer.h"
#include "openhogs/ui/TitleScreen.h"

#include <iostream>
#include <string>

namespace openhogs::gameapp {

namespace {

constexpr float kPictureWidth = 640.0f;  // title.bmp, drawn 480 canvas units tall
// The helmet's paper-white background, used to fill a wider screen.
const glm::vec4 kBackground{253.0f / 255.0f, 253.0f / 255.0f, 253.0f / 255.0f, 1.0f};
// Fesounds.srl entry 23 (ui::kTitleSound).
constexpr const char* kSoundName = "COINFLIP";

std::unique_ptr<render::UiImage> load(const core::VirtualFileSystem& vfs, const std::string& path) {
    try {
        return std::make_unique<render::UiImage>(formats::decodeBitmap(vfs.readFile(path)));
    } catch (const std::exception& error) {
        std::cerr << "Warning: " << path << ": " << error.what() << "\n";
        return nullptr;
    }
}

} // namespace

TitleScreen::TitleScreen(const core::VirtualFileSystem& vfs) {
    const std::string folder = "Language/Tims/Title/";
    picture_ = load(vfs, folder + "title.bmp");
    words_[ui::kTitlePress] = load(vfs, folder + "PRESS.bmp");
    words_[ui::kTitleAny] = load(vfs, folder + "ANY.bmp");
    words_[ui::kTitleKey] = load(vfs, folder + "KEY.bmp");
}

void TitleScreen::update(double seconds, SoundPlayer& sounds) {
    if (!soundPlayed_) {
        sounds.play(SoundBankId::FrontEnd, kSoundName);
        soundPlayed_ = true;
    }
    milliseconds_ += seconds * 1000.0;
}

void TitleScreen::draw(Interface& interface) const {
    auto& ui = interface.renderer();
    ui.drawRect(0.0f, 0.0f, ui.canvasWidth(), render::kCanvasHeight, kBackground);
    if (picture_) interface.drawPicture(*picture_);

    // The words are placed in the picture's pixels, which are canvas units
    // (the picture is drawn 480 units tall), centred like the picture.
    const float left = (ui.canvasWidth() - kPictureWidth) / 2.0f;
    std::array<int, 3> widths{};
    for (std::size_t word = 0; word < words_.size(); ++word) {
        widths[word] = words_[word] ? static_cast<int>(words_[word]->width()) : 0;
    }
    const auto places = ui::titleWordPlaces(widths, milliseconds_);
    for (std::size_t word = 0; word < words_.size(); ++word) {
        if (!words_[word]) continue;
        ui.drawImage(*words_[word], left + static_cast<float>(places[word].x), static_cast<float>(places[word].y), words_[word]->width(),
                     words_[word]->height());
    }
}

} // namespace openhogs::gameapp
