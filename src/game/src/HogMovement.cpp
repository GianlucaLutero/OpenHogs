// HogMovement.cpp - see HogMovement.h for an overview.

#include "openhogs/game/HogMovement.h"

#include "openhogs/game/Ranks.h"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

namespace openhogs::game {

namespace {

using Repeat = AnimationPlayer::Repeat;

// The speeds of the executables' rank table, in gtext order from GRUNT
// (GRUNT, GUNNER, BOMBARDIER, PYROTECHNIC, COMMANDO, SAPPER, ENGINEER,
// SABOTEUR, SCOUT, SNIPER, SPY, ORDERLY, MEDIC, SURGEON, HERO, ACE,
// LEGEND, then the seven other classes).
constexpr std::array<int, 24> kRankSpeeds{13, 13, 13, 13, 15, 13, 13, 13, 13, 14, 14, 13,
                                          13, 13, 15, 15, 15, 13, 13, 14, 14, 15, 15, 13};
constexpr std::size_t kFirstRankText = 63;  // gtext GRUNT

// The executable compares health in 1/128 points: 0x500 is 10, 0xC80 25.
bool atMost(float health, float points) { return health <= points; }

// Seconds of `ticks` ticks.
constexpr float ticks(float count) { return count / kTicksPerSecond; }

// Two footsteps per walk or swim cycle: when it starts and halfway.
void countFootsteps(const Hog& hog, const std::vector<formats::Animation>& animations, MovementEvents& events) {
    const auto animation = hog.animation.animation();
    if (animation >= animations.size()) {
        return;
    }
    const auto frames = static_cast<float>(animations[animation].frames.size());
    if (hog.animation.passedFrame(0.0f)) ++events.footsteps;
    if (hog.animation.passedFrame(frames / 2.0f)) ++events.footsteps;
}

float horizontalDistance(const glm::vec3& a, const glm::vec3& b) {
    return glm::length(glm::vec2(a.x - b.x, a.z - b.z));
}

// True if moving the hog `self` to `feet` would push it into another hog.
// Moving away from a hog is always allowed: some multiplayer maps place
// hogs on top of each other, and they must be able to step apart.
bool hitsOtherHog(const std::vector<Hog>& hogs, std::size_t self, const glm::vec3& feet) {
    const glm::vec3& from = hogs[self].position;
    for (std::size_t i = 0; i < hogs.size(); ++i) {
        if (i == self || !hogs[i].alive) continue;  // the dead are no obstacle
        const glm::vec3& other = hogs[i].position;
        const bool sameLevel = std::abs(other.y - feet.y) < kHogHeight;
        // The closest the hog comes to the other on its way, so a fast step
        // cannot jump through it.
        const glm::vec2 a{from.x, from.z};
        const glm::vec2 b{feet.x, feet.z};
        const glm::vec2 o{other.x, other.z};
        const glm::vec2 path = b - a;
        const float length2 = glm::dot(path, path);
        const float along = length2 > 0.0f ? std::clamp(glm::dot(o - a, path) / length2, 0.0f, 1.0f) : 0.0f;
        const float closest = glm::length(a + path * along - o);
        if (sameLevel && closest < 2.0f * kHogRadius && closest < horizontalDistance(other, from) - 0.001f) {
            return true;
        }
    }
    return false;
}

// Where a hog walking from `from` by `step` (horizontal) ends up, or
// `from` if the way is blocked: a slope too steep, an obstacle, another
// hog. If the full step is blocked, each of its two components is tried
// alone, so a hog walking at an angle into a wall slides along it.
// Whether a point is inside the play area of the controlled hog
// (kPlayAreaHalfSize around the centre of the map).
bool insidePlayArea(const MapCollision& map, float x, float z) {
    const auto& terrain = map.terrain();
    const float centreX = (terrain.minX() + terrain.maxX()) / 2.0f;
    const float centreZ = (terrain.minZ() + terrain.maxZ()) / 2.0f;
    return std::abs(x - centreX) <= kPlayAreaHalfSize && std::abs(z - centreZ) <= kPlayAreaHalfSize;
}

glm::vec3 walk(const std::vector<Hog>& hogs, std::size_t self, const glm::vec3& from, const glm::vec3& step,
               const MapCollision& map, bool keepInPlayArea) {
    const auto tryStep = [&](const glm::vec3& move, glm::vec3& result) {
        glm::vec3 to = from + move;
        if (!map.terrain().contains(to.x, to.z)) {
            return false;  // the edge of the map
        }
        if (keepInPlayArea && !insidePlayArea(map, to.x, to.z)) {
            return false;
        }
        const float ground = map.groundHeight(to.x, to.z, from.y);
        if (ground > from.y + kMaxStepHeight) {
            return false;  // a step too high
        }
        // Walking on the terrain (not on a box): slopes and wall tiles.
        const bool onTerrainBefore = std::abs(from.y - map.terrain().heightAt(from.x, from.z)) < 1.0f;
        const bool onTerrainAfter = ground == map.terrain().heightAt(to.x, to.z);
        if (onTerrainBefore && onTerrainAfter && !map.canWalkTerrain(from, to)) {
            return false;
        }
        // Stepping down a small height follows the ground; a bigger drop
        // is left to the caller, who makes the hog fall.
        to.y = ground >= from.y - kMaxStepHeight ? ground : from.y;
        if (map.hitsObstacle(to) || hitsOtherHog(hogs, self, to)) {
            return false;
        }
        result = to;
        return true;
    };

    glm::vec3 result = from;
    if (tryStep(step, result)) return result;
    if (tryStep({step.x, 0.0f, 0.0f}, result)) return result;
    if (tryStep({0.0f, 0.0f, step.z}, result)) return result;
    return from;
}

void startFall(Hog& hog, const glm::vec3& horizontalVelocity) {
    hog.motion.state = MotionState::Airborne;
    hog.motion.velocity = horizontalVelocity;
    hog.motion.highestPoint = hog.position.y;
    hog.motion.jumped = false;
    hog.animation.play(hog.parachute ? kParachuteAnimation : kFallAnimation, Repeat::Loop);
}

void moveInAir(std::vector<Hog>& hogs, std::size_t self, double seconds, const MapCollision& map,
               bool keepInPlayArea, MovementEvents& events) {
    Hog& hog = hogs[self];
    const auto dt = static_cast<float>(seconds);
    const bool executableJump = hog.motion.jumped && !hog.parachute;

    // How far it moves this step: across, and up or down.
    glm::vec3 across{0.0f};
    float up = 0.0f;
    if (executableJump) {
        // The executable's jump moves once a tick, as the original: by the
        // rising speed, which is then slowed to 96.5 % and by 9.7 units,
        // and from the fourth tick forwards by a part that fades.
        const float before = hog.motion.secondsInJump * kTicksPerSecond;
        hog.motion.secondsInJump += dt;
        const float after = hog.motion.secondsInJump * kTicksPerSecond;
        const glm::vec3 way{std::cos(hog.motion.jumpYaw), 0.0f, -std::sin(hog.motion.jumpYaw)};  // as hogFacing()
        float rise = hog.motion.velocity.y / kTicksPerSecond;
        for (int tick = static_cast<int>(before + 1.0e-3f); tick < static_cast<int>(after + 1.0e-3f); ++tick) {
            up += rise;
            rise = rise * kJumpRiseKeep - kJumpGravityPerTick;
            if (tick >= kJumpForwardDelayTicks && !hog.motion.jumpBlocked) {
                across += way * (kJumpForwardSpeed * std::pow(kJumpForwardKeep, static_cast<float>(tick - kJumpForwardDelayTicks)));
            }
        }
        hog.motion.velocity.y = rise * kTicksPerSecond;
    } else {
        hog.motion.velocity.y -= kGravity * dt;
        if (hog.parachute) {
            // Under a parachute it sinks slowly and lands unhurt: the fall is
            // measured from where it is, not from where it started.
            hog.motion.velocity.y = std::max(hog.motion.velocity.y, -kParachuteSinkSpeed);
            hog.motion.highestPoint = hog.position.y;
        }
        across = glm::vec3(hog.motion.velocity.x, 0.0f, hog.motion.velocity.z) * dt;
        up = hog.motion.velocity.y * dt;
    }

    // Horizontal part first: a wall stops the forward motion, not the fall.
    glm::vec3 next = hog.position + across;
    // The player's own jump stays in the play area; a hog thrown by a blast
    // may fly anywhere (off the map, it falls to its death).
    const bool outOfBounds = keepInPlayArea && hog.motion.jumped && !insidePlayArea(map, next.x, next.z);
    if (!map.terrain().contains(next.x, next.z) || outOfBounds || map.hitsObstacle(next) ||
        hitsOtherHog(hogs, self, next)) {
        next = hog.position;
        hog.motion.velocity.x = 0.0f;
        hog.motion.velocity.z = 0.0f;
        hog.motion.jumpBlocked = true;
    }
    events.distanceMoved = glm::length(glm::vec2(next.x - hog.position.x, next.z - hog.position.z));

    next.y += up;
    hog.motion.highestPoint = std::max(hog.motion.highestPoint, next.y);

    if (hog.motion.jumped && hog.animation.animation() == kJumpStartAnimation && hog.animation.finished()) {
        hog.animation.play(kJumpMiddleAnimation, Repeat::Loop);
    }

    const float ground = map.groundHeight(next.x, next.z, hog.position.y);
    if (hog.motion.velocity.y <= 0.0f && next.y <= ground) {
        next.y = ground;
        events.landed = true;
        events.fallHeight = hog.motion.highestPoint - ground;
        hog.motion.velocity = glm::vec3(0.0f);
        if (hog.alive) {
            hog.motion.state = MotionState::Landing;
            hog.animation.play(kJumpEndAnimation, Repeat::Once);
        } else {
            // Killed in the air: it dies where it lands (sinking in water).
            hog.motion.state = MotionState::Dead;
            hog.position = next;
            const bool inWater = isInWater(hog, map);
            hog.animation.play(inWater ? kDrowningAnimation : randomDyingAnimation(), Repeat::Once);
        }
    }
    hog.position = next;
}

// How fast a movement cycle plays (1 = 25 frames a second) for a control
// amount: the executable steps it by amount / 64 frames a tick for the run
// cycle, /36 and /15 for the wounded ones, /16 walking back or swimming.
float cycleRate(std::size_t animation, int amount) {
    const auto units = static_cast<float>(std::abs(amount));
    switch (animation) {
    case kRunAnimation: return units / 64.0f;
    case kWoundedRunAnimation: return units / 36.0f;
    case kVeryWoundedRunAnimation: return units / 15.0f;
    default: return units / 16.0f;  // walking back, swimming
    }
}

// The fastest the turn may be this tick: 4 the first tick, 4 more each
// tick up to 32 units (of 4096 a turn).
int turnStep(float secondsTurning) {
    // (A hair added so a whole tick of float steps counts as one.)
    const int heldTicks = static_cast<int>(secondsTurning * kTicksPerSecond + 1.0e-3f);
    return std::min(kMaxTurnStep, kFirstTurnStep * (heldTicks + 1));
}

void takeOff(Hog& hog, MovementEvents& events) {
    hog.motion.state = MotionState::Airborne;
    hog.motion.jumped = true;
    hog.motion.jumpBlocked = false;
    hog.motion.secondsInJump = 0.0f;
    hog.motion.highestPoint = hog.position.y;
    hog.motion.velocity = glm::vec3(0.0f, hog.motion.jumpSpeed * kTicksPerSecond, 0.0f);
    hog.animation.play(kJumpMiddleAnimation, Repeat::Loop);
    events.tookOff = true;
}

// Pressing jump on the ground (FUN_800a5a90, FUN_800a5c54): running, the
// hog takes off at once; standing or walking back it crouches first.
void startJump(Hog& hog, int amount, MovementEvents& events) {
    hog.motion.secondsSinceJumpPress = 0.0f;
    const float health = hog.health;
    const int recovery = atMost(health, 10.0f) ? kJumpRecoveryTicks + 10
                                               : (atMost(health, 25.0f) ? kJumpRecoveryTicks + 5 : kJumpRecoveryTicks);
    hog.motion.jumpRecoverySeconds = ticks(static_cast<float>(recovery));
    hog.motion.jumpSpeed = static_cast<float>(std::abs(amount / 2)) + kJumpBaseSpeed;
    hog.motion.jumpYaw = hog.yawRadians + (amount < 0 ? glm::pi<float>() : 0.0f);
    if (amount > 0) {
        takeOff(hog, events);
    } else {
        hog.motion.state = MotionState::JumpStart;
        hog.animation.play(kJumpStartAnimation, Repeat::Once, true);
    }
}

// One step of a hog on the ground: turning, walking, swimming, jumping.
void groundStep(std::vector<Hog>& hogs, std::size_t hogIndex, const MovementInput& input, int turn, int direction,
                bool wantsJump, bool inWater, float dt, const MapCollision& map,
                const std::vector<formats::Animation>& animations, MovementEvents& events) {
    Hog& hog = hogs[hogIndex];

    // Turning is always allowed, faster the longer the key is held.
    int step = 0;
    if (turn != 0) {
        if (turn != hog.motion.turnDirection) hog.motion.secondsTurning = 0.0f;
        step = turnStep(hog.motion.secondsTurning);
        hog.motion.secondsTurning += dt;
        hog.yawRadians += static_cast<float>(turn * step) * kTicksPerSecond * dt * glm::two_pi<float>() / kTurnUnitsPerTurn;
        hog.yawRadians = std::remainder(hog.yawRadians, glm::two_pi<float>());
    } else {
        hog.motion.secondsTurning = 0.0f;
    }
    hog.motion.turnDirection = turn;

    int amount = direction > 0 ? forwardAmount(hog) : (direction < 0 ? backwardAmount(hog) : 0);
    if (inWater) amount = std::clamp(amount, -kSwimLimit, kSwimLimit);

    // No jump out of water, nor off a wall tile (the executable: "Can't
    // jump from this tile type"), nor too soon after the last.
    const bool onWall = map.terrain().tileAt(hog.position.x, hog.position.z).isWall;
    const bool rested = hog.motion.secondsSinceJumpPress >= hog.motion.jumpRecoverySeconds;
    if (wantsJump && !inWater && !onWall && rested) {
        startJump(hog, amount, events);
        return;
    }

    if (amount != 0) {
        const float speed = static_cast<float>(amount) * kTicksPerSecond;
        const glm::vec3 stepVector = hogFacing(hog) * (speed * dt);
        const glm::vec3 before = hog.position;
        hog.position = walk(hogs, hogIndex, before, stepVector, map, input.keepInPlayArea);
        events.distanceMoved = glm::length(glm::vec2(hog.position.x - before.x, hog.position.z - before.z));

        const bool blocked = events.distanceMoved < 0.01f;
        if (blocked && !inWater) {
            // Against a wall: stand instead of running on the spot.
            hog.motion.state = MotionState::Standing;
        } else {
            hog.motion.state = inWater ? MotionState::Swimming
                                       : (amount > 0 ? MotionState::Running : MotionState::WalkingBack);
            const std::size_t animation =
                inWater ? kSwimAnimation : (amount > 0 ? runAnimationFor(hog.health) : kWalkBackAnimation);
            hog.animation.play(animation, Repeat::Loop);
            hog.animation.setRate(cycleRate(animation, amount));
            countFootsteps(hog, animations, events);
        }

        // Walked off an edge: fall, keeping the walking speed.
        const float ground = map.groundHeight(hog.position.x, hog.position.z, hog.position.y);
        if (ground < hog.position.y - kMaxStepHeight) {
            const glm::vec3 moved = hog.position - before;
            startFall(hog, dt > 0.0f ? glm::vec3(moved.x, 0.0f, moved.z) / dt : glm::vec3(0.0f));
        }
    } else if (inWater) {
        hog.motion.state = MotionState::Swimming;
        hog.animation.play(kSwimAnimation, Repeat::Loop);
    } else if (turn != 0) {
        hog.motion.state = MotionState::Turning;
        hog.animation.play(kTurnAnimation, Repeat::Loop);
        // Turning right steps the cycle forwards, left backwards.
        hog.animation.setRate(static_cast<float>(-turn * step) / kMaxTurnStep);
    } else {
        hog.motion.state = MotionState::Standing;
    }
}

} // namespace

std::size_t hogSpeedIndex(const Hog& hog) {
    std::size_t index = 0;
    if (hog.rank) {
        index = rankSpec(*hog.rank).textEntry - kFirstRankText;
    } else if (hog.mapRank >= 0) {
        index = static_cast<std::size_t>(hog.mapRank);
    }
    return index < kRankSpeeds.size() ? index : 0;
}

int hogSpeed(const Hog& hog) { return kRankSpeeds[hogSpeedIndex(hog)]; }

int forwardAmount(const Hog& hog) {
    // FUN_800a5528: the control times the speed / 16, then slowed by wounds.
    const int amount = kForwardControl * hogSpeed(hog) / 16;
    if (atMost(hog.health, 10.0f)) return amount / 3;
    if (atMost(hog.health, 25.0f)) return amount * 2 / 3;
    return amount;
}

int backwardAmount(const Hog& hog) { return kBackwardControl * hogSpeed(hog) / 16; }

std::size_t randomDyingAnimation() {
    static std::minstd_rand generator(20261119);
    return kFirstDyingAnimation + generator() % kDyingAnimationCount;
}

std::size_t runAnimationFor(float health) {
    // Health 25 and 10, in the executable's 1/128 points: 0xC80 and 0x500.
    if (health <= 10.0f) return kVeryWoundedRunAnimation;
    if (health <= 25.0f) return kWoundedRunAnimation;
    return kRunAnimation;
}

bool isDyingAnimation(std::size_t animation) {
    return animation >= kFirstDyingAnimation && animation < kFirstDyingAnimation + kDyingAnimationCount;
}

std::string_view footstepSoundName(formats::SurfaceType surface) {
    using formats::SurfaceType;
    switch (surface) {
    case SurfaceType::Mud: return "FT_MUD";
    case SurfaceType::Grass: return "FT_GRASS";
    case SurfaceType::Metal: return "FT_METAL";
    case SurfaceType::Wood: return "FT_WOOD";
    case SurfaceType::Water: return "FT_WATER";
    case SurfaceType::Stone: return "FT_STONE";
    case SurfaceType::Rock: return "FT_ROCK";
    case SurfaceType::Sand: return "FT_SAND";
    case SurfaceType::Ice: return "FT_ICE";
    case SurfaceType::Snow: return "FT_SNOW";
    case SurfaceType::Quagmire: return "FT_QUAG";
    case SurfaceType::Lava: return "FT_LAVA";
    }
    return "FT_GRASS";  // unknown surface numbers in a replaced map
}

bool isInWater(const Hog& hog, const MapCollision& map) {
    return map.terrain().tileAt(hog.position.x, hog.position.z).isWater;
}

MovementEvents moveHog(std::vector<Hog>& hogs, std::size_t hogIndex, const MovementInput& input, bool canMove,
                       double seconds, const MapCollision& map, const std::vector<formats::Animation>& animations) {
    MovementEvents events;
    Hog& hog = hogs[hogIndex];
    const auto dt = static_cast<float>(seconds);
    const bool wasInWater = isInWater(hog, map);

    hog.animation.update(seconds, animations);
    hog.motion.secondsSinceJumpPress += dt;

    if (hog.motion.state == MotionState::Dead) {
        // Lies still once its dying animation has played.
    } else if (hog.motion.state == MotionState::Airborne) {
        moveInAir(hogs, hogIndex, seconds, map, input.keepInPlayArea, events);
    } else if (hog.motion.state == MotionState::JumpStart) {
        // Crouching: it takes off once animation 8 is over.
        if (hog.animation.finished()) takeOff(hog, events);
    } else {
        const bool landing = hog.motion.state == MotionState::Landing;
        const int turn = (input.turnLeft ? 1 : 0) - (input.turnRight ? 1 : 0);
        const bool inWater = wasInWater;
        const int direction = canMove ? (input.forward ? 1 : 0) - (input.backward ? 1 : 0) : 0;
        const bool wantsJump = canMove && input.jump;

        if (landing && turn == 0 && direction == 0 && !wantsJump) {
            // The landing animation plays out unless the player moves on.
            if (hog.animation.finished()) hog.motion.state = MotionState::Standing;
        } else {
            groundStep(hogs, hogIndex, input, turn, direction, wantsJump, inWater, dt, map, animations, events);
        }
    }

    // Tiredness (the executable's +0x114): a tick of running adds one,
    // swimming two, resting takes one off; walking back changes nothing.
    {
        const float tickCount = dt * kTicksPerSecond;
        switch (hog.motion.state) {
        case MotionState::Running: hog.fatigueTicks += tickCount; break;
        case MotionState::Swimming: hog.fatigueTicks += 2.0f * tickCount; break;
        case MotionState::WalkingBack: break;
        default: hog.fatigueTicks -= tickCount; break;
        }
        hog.fatigueTicks = std::clamp(hog.fatigueTicks, 0.0f, kMaxFatigueTicks);
    }

    // Standing still: the held animation (aiming, firing) if there is one,
    // otherwise the idle behaviour chooses.
    if (hog.motion.state == MotionState::Standing) {
        if (hog.held && hog.held->repeat == Repeat::Hold) {
            hog.animation.hold(hog.held->animation, hog.held->frame);
        } else if (hog.held) {
            hog.animation.play(hog.held->animation, hog.held->repeat);
        } else {
            IdleState idle;
            idle.weaponInHand = hog.drawnWeapon.has_value();
            idle.underEffect = hog.poisoned || hog.asleep || hog.madnessSecondsLeft > 0.0f || hog.controlsReversed;
            idle.health = hog.health;
            idle.fatigueTicks = hog.fatigueTicks;
            idle.officer = hogSpeedIndex(hog) >= kFirstOfficerIndex && hogSpeedIndex(hog) <= kLastOfficerIndex;
            hog.idle.update(hog.animation, animations, idle);
        }
    }

    const bool inWaterNow = isInWater(hog, map);
    events.enteredWater = inWaterNow && !wasInWater;
    events.surface = map.terrain().tileAt(hog.position.x, hog.position.z).surface;
    return events;
}

} // namespace openhogs::game
