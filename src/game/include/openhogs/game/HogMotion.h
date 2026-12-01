// HogMotion.h
//
// The movement state of a hog: on the ground, in the air, swimming...
// Kept apart from HogMovement.h so that Hog can hold it without the
// movement code (see HogMovement.h for how it changes).

#pragma once

#include <glm/glm.hpp>

namespace openhogs::game {

enum class MotionState {
    Standing,     // on the ground, not moving
    Running,      // forwards
    WalkingBack,
    Turning,      // on the spot
    Swimming,     // in water, moving or not
    JumpStart,    // crouching before a standing or backward jump (animation 8)
    Airborne,     // jumping or falling
    Landing,      // the short recovery after a jump or a fall
    Dead,         // killed: plays its dying animation, then lies still
};

struct HogMotion {
    MotionState state = MotionState::Standing;
    glm::vec3 velocity{0.0f};  // used while airborne
    float highestPoint = 0.0f; // feet height at the top of a jump or fall
    bool jumped = false;       // airborne because of a jump (not a fall)

    // The executable's jump (block 32, docs/formats/executable-ps1.md):
    float jumpSpeed = 0.0f;           // take-off speed, units a tick (48 standing, 74 running)
    float jumpYaw = 0.0f;             // the way the jump goes (backwards for a backward jump)
    float secondsInJump = 0.0f;       // since take-off: the forward part starts after 3 ticks
    bool jumpBlocked = false;         // a wall stopped its forward part
    float secondsSinceJumpPress = 1.0e9f;  // a hog may only jump again 15 ticks later (more when hurt)
    float jumpRecoverySeconds = 0.0f;

    // Turning: the executable starts at 4 units (of 4096 a turn) a tick and
    // adds 4 each tick up to 32; this is how long the key has been held,
    // and which way (1 left, -1 right, 0 not turning).
    float secondsTurning = 0.0f;
    int turnDirection = 0;
};

} // namespace openhogs::game
