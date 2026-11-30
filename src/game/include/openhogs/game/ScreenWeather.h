// ScreenWeather.h
//
// The PlayStation's snow and rain: 128 flakes or drops drawn over the
// picture, not placed in the world. Read from the running game in the
// emulator (block 29, docs/formats/executable-ps1.md): a list of 128
// screen positions (x, y as 16-bit numbers on the 512 x 256 PlayStation
// screen) that move every logic tick (25 a second) and wrap around the
// screen's edges. Each particle has one of four speeds, in turn:
//
//   snow (Boot Camp, CAMP):  (0, 3) (3, 7) (2, 7) (1, 3) pixels a tick
//   rain (OVER THE TOP, MEDIX): (-10, 22) (-21, 45) (-17, 37) (-14, 30)
//
// so snow drifts down and a little to the right, rain falls fast and
// slants to the left. The PC has no weather (its routine is empty), so
// OpenHogs shows it under the PlayStation rules only (VersionRules).

#pragma once

#include "openhogs/game/Levels.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace openhogs::game {

// The PlayStation screen the positions are measured on.
inline constexpr float kWeatherScreenWidth = 512.0f;
inline constexpr float kWeatherScreenHeight = 256.0f;
inline constexpr int kWeatherParticles = 128;
inline constexpr float kWeatherTicksPerSecond = 25.0f;

struct WeatherParticle {
    glm::vec2 position;  // PlayStation screen pixels, 0..512 x 0..256
    glm::vec2 velocity;  // pixels a tick
};

class ScreenWeather {
public:
    // No particles for Weather::None. `seed` picks the starting places
    // (the same seed, the same pattern).
    explicit ScreenWeather(Weather weather, std::uint32_t seed = 1);

    Weather weather() const { return weather_; }

    // Moves the particles by the ticks that `seconds` complete (time left
    // over is kept for the next call, so the speed does not depend on the
    // frame rate).
    void advance(float seconds);

    const std::vector<WeatherParticle>& particles() const { return particles_; }

private:
    Weather weather_;
    std::vector<WeatherParticle> particles_;
    float pendingSeconds_ = 0.0f;
};

} // namespace openhogs::game
