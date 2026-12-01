// HogMovement.h
//
// How a hog walks, turns, jumps, falls and swims, one simulation step at a
// time.
//
// The player's controls arrive as a MovementInput; moveHog() turns them
// into a new position, the matching animation and the events the rest of
// the game reacts to (footsteps, landing, splashing into water).
//
// The animations of the original stay on the spot (the run cycle does not
// move the hips forward), so the game moves the hog itself, by the
// executable's rules: speeds, turning, jumps and how fast the movement
// cycles play come from the PlayStation's code and the emulator (block 32);
// the PC's code is the same.

#pragma once

#include "openhogs/formats/MapTerrain.h"
#include "openhogs/game/Hog.h"
#include "openhogs/game/MapCollision.h"

#include <glm/glm.hpp>

#include <string_view>
#include <vector>

namespace openhogs::game {

// Animation numbers used for movement (names in scene::animationName).
inline constexpr std::size_t kRunAnimation = 0;           // "Run cycle (normal)", 17 frames
inline constexpr std::size_t kWoundedRunAnimation = 1;    // "Run cycle (wounded)", 20 frames
inline constexpr std::size_t kVeryWoundedRunAnimation = 2;  // "Run cycle (more wounded)", 17 frames
inline constexpr std::size_t kWalkBackAnimation = 3;      // "Walk cycle (backwards)"
inline constexpr std::size_t kTurnAnimation = 4;          // "Turning on Spot"
inline constexpr std::size_t kSwimAnimation = 6;          // "Swimming like Rick": with nothing in hand (the executable uses 5 only with a weapon out)
inline constexpr std::size_t kJumpStartAnimation = 8;     // "Jumping - Start"
inline constexpr std::size_t kJumpMiddleAnimation = 9;    // "Jumping - Middle"
inline constexpr std::size_t kJumpEndAnimation = 10;      // "Jumping - End"
inline constexpr std::size_t kFallAnimation = 38;         // "Flying through air/falling"
inline constexpr std::size_t kParachuteAnimation = 58;    // "Parachuting"
// Dying on land: the executable picks one of 17 animations at random
// (FUN_0046cb50: rand % 17 + 57); some end with the hog still standing,
// and every one ends with the hog blowing up (World).
inline constexpr std::size_t kFirstDyingAnimation = 57;
inline constexpr std::size_t kDyingAnimationCount = 17;
inline constexpr std::size_t kDrowningAnimation = 74;     // sinking: the executable's death in water

// The run cycle a hog uses: the executable (FUN_0046b1e0) picks the
// wounded cycle at 25 health or less and the more wounded one at 10 or
// less. The hog moves as far either way: the executable moves it by the
// control's amount, whatever the cycle (decision 178).
std::size_t runAnimationFor(float health);

// One of the dying animations, at random (a fixed sequence, so matches
// can be replayed).
std::size_t randomDyingAnimation();
bool isDyingAnimation(std::size_t animation);

// Speeds. The original moves hogs once a tick, 25 ticks a second (logged
// in the PlayStation emulator, block 29), by the executable's rules (the
// PlayStation's FUN_800a5528 and FUN_800a5c54, the PC's FUN_0046a9b0 and
// FUN_0046b1e0 are the same code; block 32, docs/formats/executable-ps1.md):
//
//   - running: the forward control is worth 64, times the hog's speed
//     (13 to 15, from the rank table both executables share) / 16: 52
//     units a tick for a grunt, 1,300 units a second; two thirds of it at
//     25 health or less, a third at 10 or less;
//   - walking back: -32 times the speed / 16, 26 units a tick, unslowed
//     by wounds;
//   - in water at most 16 units a tick either way;
//   - turning: 4 units (of 4096 a turn) the first tick, 4 more each tick
//     up to 32 (70 degrees a second);
//   - the cycles step with the movement: the run cycle by amount / 64
//     frames a tick (/36 wounded, /15 more wounded), walking back and
//     swimming by amount / 16, turning by amount / 32.
inline constexpr float kTicksPerSecond = 25.0f;
inline constexpr int kForwardControl = 64;
inline constexpr int kBackwardControl = -32;
inline constexpr int kSwimLimit = 16;           // units a tick
inline constexpr int kFirstTurnStep = 4;        // units of 4096 a turn, a tick
inline constexpr int kMaxTurnStep = 32;
inline constexpr float kTurnUnitsPerTurn = 4096.0f;
// The fastest turn, in degrees a second (32 units a tick): 70.3.
inline constexpr float kTurnDegreesPerSecond = kMaxTurnStep * kTicksPerSecond * 360.0f / kTurnUnitsPerTurn;

// Falling (walking off an edge, thrown by a blast) keeps OpenHogs' simple
// physics; jumps follow the executable (below).
inline constexpr float kGravity = 2400.0f;        // units/s^2
inline constexpr float kParachuteSinkSpeed = 300.0f;  // falling under a parachute (Hog::parachute)

// Jumps, measured in the emulator (block 32): a standing or backward jump
// first crouches through animation 8 (14 frames), a running jump takes off
// at once. The take-off speed is half the control's amount plus 48 units a
// tick (48 standing, 61 backwards, 74 running, FUN_800a5c54); the hog
// rises at that speed, slowed each tick to 96.5 % and by 9.7 units (the
// engine's rigid body: a standing jump peaks 130 units up). The forward
// part, about 48 units a tick fading by 2.3 % a tick, only starts on the
// fourth tick. After pressing jump a hog waits 15 ticks before the next
// (20 at 25 health or less, 25 at 10 or less: FUN_800a5a90).
inline constexpr float kJumpBaseSpeed = 48.0f;          // units a tick
inline constexpr float kJumpRiseKeep = 0.965f;          // of the vertical speed, each tick
inline constexpr float kJumpGravityPerTick = 9.7f;      // units a tick, each tick
inline constexpr float kJumpForwardSpeed = 48.0f;       // units a tick
inline constexpr float kJumpForwardKeep = 0.977f;
inline constexpr int kJumpForwardDelayTicks = 3;
inline constexpr int kJumpRecoveryTicks = 15;

// The hog's speed (13 to 15): the rank table of the executables (PC VA
// 0x4D02E0, PlayStation 0x800F37B8, 0x80 bytes a rank in gtext order from
// GRUNT: health x 128, then speed). A hog without a known rank is a grunt.
int hogSpeed(const Hog& hog);
// The hog's place in that table (0 GRUNT ... 14 HERO, 15 ACE, 16 LEGEND).
std::size_t hogSpeedIndex(const Hog& hog);
inline constexpr std::size_t kFirstOfficerIndex = 14;  // HERO, ACE, LEGEND: the Lord Flash-Heart pose
inline constexpr std::size_t kLastOfficerIndex = 16;

// The control's amount for one tick of movement, in units a tick: positive
// forwards, negative backwards (see above).
int forwardAmount(const Hog& hog);
int backwardAmount(const Hog& hog);

// What the player asks the hog to do during one step.
struct MovementInput {
    bool forward = false;
    bool backward = false;
    bool turnLeft = false;
    bool turnRight = false;
    bool jump = false;  // only acted on when the hog stands on the ground
    // The hog the player controls stays inside the play area: the
    // executable stops it kPlayAreaHalfSize from the centre of the map,
    // one block short of the edge ("Blocked by world limits").
    bool keepInPlayArea = false;
};

// Half the side of the square the controlled hog may move in, centred on
// the map (world units; the map itself is 16 blocks of 2048 = 32768 wide).
inline constexpr float kPlayAreaHalfSize = 12288.0f;

// What happened during the step, for sounds and the turn rules.
struct MovementEvents {
    float distanceMoved = 0.0f;  // horizontal, world units
    int footsteps = 0;
    bool tookOff = false;        // a jump started
    bool landed = false;
    float fallHeight = 0.0f;     // when landed: from the highest point to the ground
    bool enteredWater = false;
    formats::SurfaceType surface = formats::SurfaceType::Grass;  // under the hog
};

// Advances the hog `hogIndex` of `hogs` by one step of `seconds`. Other
// hogs are obstacles. `canMove` is false when the hog has no movement left
// this turn: it can still turn on the spot, but not walk or jump.
MovementEvents moveHog(std::vector<Hog>& hogs, std::size_t hogIndex, const MovementInput& input, bool canMove,
                       double seconds, const MapCollision& map, const std::vector<formats::Animation>& animations);

// Name (without extension) of the footstep sound for a surface in the
// game's sound bank Audio/sfxday.srl: FT_GRASS, FT_SNOW, FT_WATER...
// The bank has one for each of the twelve surface types.
std::string_view footstepSoundName(formats::SurfaceType surface);

// True if the hog stands in water (the tile under it is a water tile).
bool isInWater(const Hog& hog, const MapCollision& map);

} // namespace openhogs::game
