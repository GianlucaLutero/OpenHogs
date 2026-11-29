// FreeCamera.h
//
// The debug environment's free camera: it flies anywhere, away from the
// hog in play, to look at a map's corners, under a bridge or at an object
// from close by. WASD fly, Q/E go down and up, Shift is faster, the mouse
// looks around.
//
// Angles follow render::Camera: yaw 0 looks towards -Z and grows turning
// right (towards +X); positive pitch looks up. The camera only knows its
// position and angles; the game converts them into a render::Camera.

#pragma once

#include <glm/glm.hpp>

namespace openhogs::debug {

struct FreeCameraInput {
    bool forward = false;
    bool backward = false;
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool fast = false;
    float turnRightDegrees = 0.0f;  // since the last update (the mouse)
    float lookUpDegrees = 0.0f;
};

class FreeCamera {
public:
    // Flying speed, world units per second (a map is some 16000 wide),
    // and how much faster with Shift.
    static constexpr float kSpeed = 1500.0f;
    static constexpr float kFastFactor = 4.0f;
    // Never straight up or down, where yaw would mean nothing.
    static constexpr float kMaxPitchDegrees = 89.0f;

    // Puts the camera where another one is (where the game camera was
    // when the free camera was switched on).
    void placeAt(const glm::vec3& position, float yawDegrees, float pitchDegrees);

    void update(const FreeCameraInput& input, double seconds);

    const glm::vec3& position() const { return position_; }
    float yawDegrees() const { return yawDegrees_; }
    float pitchDegrees() const { return pitchDegrees_; }
    glm::vec3 forward() const;  // where it looks (unit vector)
    glm::vec3 right() const;    // to its right, parallel to the ground

private:
    glm::vec3 position_{0.0f};
    float yawDegrees_ = 0.0f;
    float pitchDegrees_ = 0.0f;
};

} // namespace openhogs::debug
