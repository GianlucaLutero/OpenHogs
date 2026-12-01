// IdleAnimator.cpp - see IdleAnimator.h for an overview.

#include "openhogs/game/IdleAnimator.h"

#include <array>
#include <algorithm>

namespace openhogs::game {

namespace {

constexpr std::array<std::size_t, 10> kIdleAnimations{
    kStandingAnimation, kStandingAroundAnimation, kVeryWoundedAnimation, kFlashHeartAnimation, kLookAroundAnimation,
    kGormlessAnimation, kSneezeAnimation, kThinkingAnimation, kIdleColdAnimation, kIdleHotAnimation};

// Length of the standing cycle in the original data.
constexpr unsigned kStandingFrames = 36;

} // namespace

IdleAnimator::IdleAnimator(std::uint32_t seed) : random_(seed) {}

void IdleAnimator::start(AnimationPlayer& player) {
    player.play(kStandingAnimation, AnimationPlayer::Repeat::Loop);
    player.setFrame(static_cast<float>(random_() % kStandingFrames));
}

bool IdleAnimator::isIdleAnimation(std::size_t animation) {
    return std::find(kIdleAnimations.begin(), kIdleAnimations.end(), animation) != kIdleAnimations.end();
}

std::size_t IdleAnimator::choose(const IdleState& state) {
    // mt19937 gives the same numbers on every platform; the "% n" keeps it
    // that way (the standard distributions are not portable).
    if (state.weaponInHand) return kStandingAnimation;
    if (state.underEffect) return random_() % 16 < 3 ? kSneezeAnimation : kGormlessAnimation;
    if (state.health <= 10.0f || state.fatigueTicks > kTiredTicks) return kVeryWoundedAnimation;
    switch (random_() % 45) {
    case 0:
    case 1:
    case 2:
        if (state.officer) return kFlashHeartAnimation;
        return random_() % 2 != 0 ? kLookAroundAnimation : kStandingAroundAnimation;
    case 10: return cold_ ? kIdleColdAnimation : kIdleHotAnimation;
    case 15: return kThinkingAnimation;
    default: return kStandingAnimation;
    }
}

void IdleAnimator::update(AnimationPlayer& player, const std::vector<formats::Animation>& animations,
                          const IdleState& state) {
    if (!isIdleAnimation(player.animation())) {
        player.play(kStandingAnimation, AnimationPlayer::Repeat::Loop);
        return;
    }
    if (!player.completedCycle()) {
        return;
    }
    std::size_t next = choose(state);
    if (next >= animations.size()) next = kStandingAnimation;  // a replaced mcap with fewer animations
    if (next == kStandingAnimation) {
        player.play(kStandingAnimation, AnimationPlayer::Repeat::Loop);
    } else {
        player.play(next, AnimationPlayer::Repeat::Once, true);
    }
}

} // namespace openhogs::game
