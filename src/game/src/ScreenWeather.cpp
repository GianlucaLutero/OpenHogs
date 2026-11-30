// ScreenWeather.cpp - see ScreenWeather.h for an overview.

#include "openhogs/game/ScreenWeather.h"

#include <array>
#include <cmath>

namespace openhogs::game {

namespace {

// The four speeds, in the order they repeat along the game's list.
constexpr std::array<glm::vec2, 4> kSnowSpeeds{{{0, 3}, {3, 7}, {2, 7}, {1, 3}}};
constexpr std::array<glm::vec2, 4> kRainSpeeds{{{-10, 22}, {-21, 45}, {-17, 37}, {-14, 30}}};

// A small, fixed random sequence (xorshift), so a seed always gives the
// same pattern without touching the match's own random numbers.
std::uint32_t nextRandom(std::uint32_t& state) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

float wrap(float value, float size) {
    const float wrapped = std::fmod(value, size);
    return wrapped < 0.0f ? wrapped + size : wrapped;
}

} // namespace

ScreenWeather::ScreenWeather(Weather weather, std::uint32_t seed) : weather_(weather) {
    if (weather == Weather::None) return;
    const auto& speeds = weather == Weather::Snow ? kSnowSpeeds : kRainSpeeds;
    std::uint32_t state = seed == 0 ? 1 : seed;
    particles_.reserve(kWeatherParticles);
    for (int i = 0; i < kWeatherParticles; ++i) {
        const float x = static_cast<float>(nextRandom(state) % 512);
        const float y = static_cast<float>(nextRandom(state) % 256);
        particles_.push_back({{x, y}, speeds[static_cast<std::size_t>(i) % speeds.size()]});
    }
}

void ScreenWeather::advance(float seconds) {
    pendingSeconds_ += seconds;
    const float tick = 1.0f / kWeatherTicksPerSecond;
    while (pendingSeconds_ >= tick) {
        pendingSeconds_ -= tick;
        for (auto& particle : particles_) {
            particle.position.x = wrap(particle.position.x + particle.velocity.x, kWeatherScreenWidth);
            particle.position.y = wrap(particle.position.y + particle.velocity.y, kWeatherScreenHeight);
        }
    }
}

} // namespace openhogs::game
