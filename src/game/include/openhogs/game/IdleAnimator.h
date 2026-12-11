// IdleAnimator.h
//
// Decides what a hog does while it has nothing to do, so a waiting team
// looks alive instead of frozen.
//
// The hog repeats the "standing around" cycle. Each time an idle animation
// ends, the executable picks the next one (PlayStation FUN_800AC2D8, PC
// FUN_00472040: the same rule, block 32):
//
//   - a weapon in hand: standing (27);
//   - under a gas or dart: sneezing (37) 3 times in 16, else looking
//     gormless (32);
//   - 10 health or less, or tired (more than 249 ticks of running): very
//     wounded (29);
//   - otherwise one roll in 45: 0-2 a fidget (an officer strikes the Lord
//     Flash-Heart pose, 30; the others stand around (28) or look around
//     (31), one or the other), 10 shivering or fanning itself (idle cold,
//     75, on a cold or night level; idle hot, 76, elsewhere), 15 thinking
//     (56), anything else standing.
//
// The animation itself is played by an AnimationPlayer, which also
// cross-fades the changes.
//
// The choices come from a random generator seeded per hog: hogs do not
// fidget in unison, and the same seed always gives the same sequence, which
// keeps the game reproducible and testable.
//

#pragma once

#include "openhogs/game/AnimationPlayer.h"

#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace openhogs::game {

// Animation numbers (names in scene::animationName).
inline constexpr std::size_t kStandingAnimation = 27;  // "Standing around cycle 1"
inline constexpr std::size_t kStandingAroundAnimation = 28;  // "Standing around cycle 2"
inline constexpr std::size_t kVeryWoundedAnimation = 29;
inline constexpr std::size_t kFlashHeartAnimation = 30;    // "Lord Flash-Heart Pose"
inline constexpr std::size_t kLookAroundAnimation = 31;
inline constexpr std::size_t kGormlessAnimation = 32;      // "Looking gormless"
inline constexpr std::size_t kSneezeAnimation = 37;
inline constexpr std::size_t kThinkingAnimation = 56;      // the PC's number (PlayStation 46)
inline constexpr std::size_t kIdleColdAnimation = 75;      // the PC's number (PlayStation 51)
inline constexpr std::size_t kIdleHotAnimation = 76;       // the PC's number (PlayStation 52)

// Ticks of running after which a hog stands panting (the executable's
// +0x114 counter: +1 a tick running, +2 swimming, -1 resting, 0 to 300).
inline constexpr float kTiredTicks = 249.0f;
inline constexpr float kMaxFatigueTicks = 300.0f;

// What the choice depends on.
struct IdleState {
    bool weaponInHand = false;
    bool underEffect = false;   // poisoned, asleep, mad or confused
    float health = 100.0f;
    float fatigueTicks = 0.0f;
    bool officer = false;       // hero, ace or legend
};

class IdleAnimator {
public:
    explicit IdleAnimator(std::uint32_t seed = 0);

    // Starts standing at a random point of the cycle, so hogs created
    // together do not move in step.
    void start(AnimationPlayer& player);

    // Call after player.update(): chooses what comes next when the current
    // idle animation ends. If the player is playing something that is not
    // an idle animation (the hog just stopped running...), it goes back to
    // standing.
    void update(AnimationPlayer& player, const std::vector<formats::Animation>& animations,
                const IdleState& state = {});

    // A cold or night level: the idle shiver instead of the fanning.
    void setColdClimate(bool cold) { cold_ = cold; }

    // The executable's choice of the next idle animation.
    std::size_t choose(const IdleState& state);

    static bool isIdleAnimation(std::size_t animation);

private:
    std::mt19937 random_;
    bool cold_ = false;
};

} // namespace openhogs::game
