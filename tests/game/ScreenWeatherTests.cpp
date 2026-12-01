// Tests for game::ScreenWeather: the PlayStation's snow and rain drawn
// over the picture.
//
// The speeds come from the running game (block 29). Particles leaving the
// screen without wrapping would empty the sky after a few seconds; speeds
// tied to the frame rate would make the weather race on a fast computer.

#include "openhogs/game/GameVersion.h"
#include "openhogs/game/ScreenWeather.h"

#include <catch2/catch_test_macros.hpp>

using namespace openhogs::game;

TEST_CASE("The weather has the PlayStation's 128 particles and none when dry", "[game][weather]") {
    // The game's list holds 128 positions; a sky without weather draws
    // nothing at all.
    CHECK(ScreenWeather(Weather::Snow).particles().size() == 128);
    CHECK(ScreenWeather(Weather::Rain).particles().size() == 128);
    CHECK(ScreenWeather(Weather::None).particles().empty());
}

TEST_CASE("Rain falls faster than snow and slants the other way", "[game][weather]") {
    // Snow drifts down and to the right (at most 7 pixels a tick), rain
    // falls 22 to 45 pixels a tick and slants to the left, as measured.
    const ScreenWeather snow(Weather::Snow);
    for (const auto& flake : snow.particles()) {
        CHECK(flake.velocity.y >= 3.0f);
        CHECK(flake.velocity.y <= 7.0f);
        CHECK(flake.velocity.x >= 0.0f);
    }
    const ScreenWeather rain(Weather::Rain);
    for (const auto& drop : rain.particles()) {
        CHECK(drop.velocity.y >= 22.0f);
        CHECK(drop.velocity.x < 0.0f);
    }
}

TEST_CASE("Weather particles wrap around the screen and keep moving", "[game][weather]") {
    // After a minute every particle must still be on the 512 x 256 screen,
    // and the pattern must have changed.
    ScreenWeather rain(Weather::Rain);
    const auto before = rain.particles();
    for (int frame = 0; frame < 60 * 60; ++frame) rain.advance(1.0f / 60.0f);
    int moved = 0;
    for (std::size_t i = 0; i < rain.particles().size(); ++i) {
        const auto& at = rain.particles()[i].position;
        CHECK(at.x >= 0.0f);
        CHECK(at.x < kWeatherScreenWidth);
        CHECK(at.y >= 0.0f);
        CHECK(at.y < kWeatherScreenHeight);
        if (at != before[i].position) ++moved;
    }
    CHECK(moved > 100);
}

TEST_CASE("The weather moves by whole ticks whatever the frame rate", "[game][weather]") {
    // The PlayStation moves its particles once a logic tick (25 a second):
    // 150 frames at 144 Hz (26 ticks and a bit) must end where one step of
    // the same time does.
    ScreenWeather manyFrames(Weather::Snow, 7);
    ScreenWeather oneStep(Weather::Snow, 7);
    for (int frame = 0; frame < 150; ++frame) manyFrames.advance(1.0f / 144.0f);
    oneStep.advance(150.0f / 144.0f);
    for (std::size_t i = 0; i < oneStep.particles().size(); ++i) {
        CHECK(manyFrames.particles()[i].position == oneStep.particles()[i].position);
    }
}

TEST_CASE("Only the PlayStation rules draw weather and drop the fog", "[game][weather]") {
    // The PC has no weather and keeps its distance fog; the PlayStation
    // has no fog (its code never sets the far colour) and draws weather.
    const auto pc = versionRules(GameVersion::Pc);
    const auto ps1 = versionRules(GameVersion::PlayStation);
    CHECK(pc.distanceFog);
    CHECK_FALSE(pc.screenWeather);
    CHECK_FALSE(pc.playStationSkies);
    CHECK_FALSE(ps1.distanceFog);
    CHECK(ps1.screenWeather);
    CHECK(ps1.playStationSkies);
    CHECK(ps1.playStationWater);
    CHECK_FALSE(pc.playStationWater);
}

TEST_CASE("Only the PC shows the team strength tube; only the PlayStation the vibration line", "[game][hud]") {
    // The emulator shows no strength tube at the start of a round and a
    // VIBRATION line in the pause menu; the PC has the tube and no line.
    const auto pc = versionRules(GameVersion::Pc);
    const auto ps1 = versionRules(GameVersion::PlayStation);
    CHECK(pc.teamStrengthBox);
    CHECK_FALSE(pc.pauseVibration);
    CHECK_FALSE(ps1.teamStrengthBox);
    CHECK(ps1.pauseVibration);
}
