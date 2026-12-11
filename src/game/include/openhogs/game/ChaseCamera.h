// ChaseCamera.h
//
// The camera of the game: it stays behind a target (the selected hog),
// follows it smoothly and never goes under the ground.
//
// The game swings it round behind the hog as the hog turns (the owner
// chose a camera fixed behind the hog, decision 15); the player only
// zooms. It glides towards a new target instead of jumping, so switching
// hog reads as a movement across the map.
//
// The result is a plain position and two angles, with the convention of
// render::Camera (yaw 0 looks towards -Z, positive pitch looks up), so this
// file needs no drawing code and can be unit tested.

#pragma once

#include "openhogs/game/TerrainHeightField.h"

#include <glm/glm.hpp>

namespace openhogs::game {

struct CameraPose {
    glm::vec3 position{0.0f};
    float yawDegrees = 0.0f;
    float pitchDegrees = 0.0f;
};

// How the camera trails the hog.
struct ChaseCameraStyle {
    float distance = 900.0f;      // from the point looked at, world units
    float pitchDegrees = -20.0f;  // negative: looking down
    double followRate = 6.0;      // the gap to the target shrinks to e^-rate each second
    double swingRate = 2.5;       // the same for the turn behind the hog
};

// The PlayStation's trail camera, logged in the emulator (block 32; camera
// object at 0x80103BB0 in the Boot Camp: target +0x7C, position +0xE0,
// pitch +0xA0, heading +0xA4): resting, it stands 1,250 units behind and
// 843 above the hog, looking down 19 degrees (216 of 4096) at a point 415
// units above the hog's feet, 1,322 units away; running at 1,300 units a
// second it falls about 350 units behind, and it follows the hog's turns
// about 0.2 s late.
inline constexpr float kPlayStationCameraLookHeight = 415.0f;
inline constexpr ChaseCameraStyle kPlayStationCamera{1322.0f, -19.0f, 3.7, 5.5};

class ChaseCamera {
public:
    ChaseCamera() = default;
    explicit ChaseCamera(const ChaseCameraStyle& style)
        : pitchDegrees_(style.pitchDegrees), distance_(style.distance), followRate_(style.followRate),
          swingRate_(style.swingRate) {}

    // Multiplies the distance to the target (below 1 = closer), within limits.
    void zoom(float factor);

    // Points the camera along a direction on the ground (e.g. the way a hog
    // faces), keeping the current pitch.
    void lookAlong(const glm::vec3& direction);

    // Swings the camera gradually round to look along a direction on the
    // ground (taking the shorter way round). Called every step while the
    // hog runs, it keeps the camera behind the hog without jerking.
    void turnTowards(const glm::vec3& direction, double seconds);

    // Jumps to the target at once (used when a map starts).
    void snapTo(const glm::vec3& target);

    // Glides towards the target; call once per simulation step.
    void update(double seconds, const glm::vec3& target);

    // Where the camera is and where it looks, kept above the terrain.
    CameraPose pose(const TerrainHeightField& terrain) const;

    float distance() const { return distance_; }
    const glm::vec3& focus() const { return focus_; }

private:
    glm::vec3 focus_{0.0f};       // the point looked at; trails the target
    float yawDegrees_ = 0.0f;     // direction the camera looks in
    float pitchDegrees_ = -20.0f; // negative: looking down at the target
    float distance_ = 900.0f;     // world units
    double followRate_ = 6.0;
    double swingRate_ = 2.5;
};

// The opening's camera: behind the hog and below it, looking up at it
// against the sky as the footage frames it (about 20 degrees up).
inline constexpr float kArrivalCameraDistance = 900.0f;
inline constexpr float kArrivalCameraDrop = 330.0f;

// The camera of a campaign mission's opening (World::beginArrival): as in
// the original's footage, it follows the hog down from behind and below,
// looking up at it, never under the ground.
CameraPose arrivalCameraPose(const glm::vec3& hogPosition, const glm::vec3& facing, const TerrainHeightField& terrain,
                             float distance = kArrivalCameraDistance);

} // namespace openhogs::game
