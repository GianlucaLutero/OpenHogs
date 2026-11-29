// FreeCamera.cpp - see FreeCamera.h for an overview.

#include "openhogs/debug/FreeCamera.h"

#include <algorithm>
#include <cmath>

namespace openhogs::debug {

void FreeCamera::placeAt(const glm::vec3& position, float yawDegrees, float pitchDegrees) {
    position_ = position;
    yawDegrees_ = yawDegrees;
    pitchDegrees_ = std::clamp(pitchDegrees, -kMaxPitchDegrees, kMaxPitchDegrees);
}

glm::vec3 FreeCamera::forward() const {
    // The same formula as render::Camera::forward().
    const float yaw = glm::radians(yawDegrees_);
    const float pitch = glm::radians(pitchDegrees_);
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
}

glm::vec3 FreeCamera::right() const {
    const float yaw = glm::radians(yawDegrees_);
    return {std::cos(yaw), 0.0f, std::sin(yaw)};
}

void FreeCamera::update(const FreeCameraInput& input, double seconds) {
    yawDegrees_ = std::fmod(yawDegrees_ + input.turnRightDegrees, 360.0f);
    pitchDegrees_ = std::clamp(pitchDegrees_ + input.lookUpDegrees, -kMaxPitchDegrees, kMaxPitchDegrees);

    // Forward flies where the camera looks (up a slope too), as in the
    // map viewer; Q/E always go straight down and up.
    glm::vec3 way{0.0f};
    if (input.forward) way += forward();
    if (input.backward) way -= forward();
    if (input.right) way += right();
    if (input.left) way -= right();
    if (input.up) way.y += 1.0f;
    if (input.down) way.y -= 1.0f;
    if (glm::length(way) < 1e-6f) return;
    const float speed = kSpeed * (input.fast ? kFastFactor : 1.0f);
    position_ += glm::normalize(way) * speed * static_cast<float>(seconds);
}

} // namespace openhogs::debug
