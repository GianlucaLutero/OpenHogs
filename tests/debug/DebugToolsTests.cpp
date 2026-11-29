// Tests for the tools of the debug environment: debug::TimeControl,
// debug::FreeCamera, debug::LookProbe, debug::DebugLauncher, and the
// world's debug changes (World::debugTeleport and the others).
//
// The debug environment is how every map gets checked and every defect
// found: a probe that names the wrong object, a camera that flies the
// wrong way or a launcher that starts the wrong mission sends the
// testing, and the notes, the wrong way.

#include "../game/GameTestSupport.h"

#include "openhogs/debug/DebugLauncher.h"
#include "openhogs/core/PathUtils.h"
#include "openhogs/game/Campaign.h"
#include "openhogs/game/Combat.h"
#include "openhogs/debug/FreeCamera.h"
#include "openhogs/debug/LookProbe.h"
#include "openhogs/debug/TimeControl.h"
#include "openhogs/game/World.h"

#include <cmath>

using namespace openhogs;
using namespace openhogs::tests;
using openhogs::ui::MenuInput;

namespace {

CollisionBox debugBox(glm::vec3 centre, glm::vec3 halfSize, std::size_t object, float yaw = 0.0f) {
    CollisionBox box;
    box.centre = centre;
    box.halfSize = halfSize;
    box.object = object;
    box.yawRadians = yaw;
    return box;
}

std::vector<debug::DebugMapInfo> someMaps() {
    return {{"BOOM", std::nullopt, "SUNNY", 10}, {"KEEP", 7, "COLD", 20}, {"TEST", std::nullopt, "", 0}};
}

} // namespace

// Slow motion and single steps are how an animation or an explosion is
// looked at closely: paused must mean no time at all, a step exactly one
// simulation step, and a step asked for while running must not linger.
TEST_CASE("The debug clock pauses, slows down and steps once", "[debug]") {
    debug::TimeControl time;
    CHECK(time.gameSeconds(0.1, kStep) == Approx(0.1));
    time.cycleSpeed();
    CHECK(time.gameSeconds(0.1, kStep) == Approx(0.05));
    time.cycleSpeed();
    CHECK(time.gameSeconds(0.1, kStep) == Approx(0.025));
    time.cycleSpeed();
    CHECK(time.speed() == debug::TimeSpeed::Normal);

    time.requestStep();  // while running: means nothing
    time.togglePause();
    CHECK(time.gameSeconds(0.1, kStep) == 0.0);
    time.requestStep();
    CHECK(time.gameSeconds(0.1, kStep) == Approx(kStep));
    CHECK(time.gameSeconds(0.1, kStep) == 0.0);  // one step, not one per frame
    CHECK(time.label() == "PAUSED");
}

// The free camera must move the way it looks, with the same angles as the
// game's camera (yaw 0 towards -Z, growing to the right), or the camera
// saved in a note would not show the same view again.
TEST_CASE("The free camera flies where it looks", "[debug]") {
    debug::FreeCamera camera;
    camera.placeAt({0.0f, 100.0f, 0.0f}, 0.0f, 0.0f);
    debug::FreeCameraInput forward;
    forward.forward = true;
    camera.update(forward, 1.0);
    checkClose(camera.position(), {0.0f, 100.0f, -debug::FreeCamera::kSpeed}, 0.01);

    camera.placeAt({0.0f, 0.0f, 0.0f}, 90.0f, 0.0f);  // turned right: looking towards +X
    camera.update(forward, 0.5);
    checkClose(camera.position(), {debug::FreeCamera::kSpeed * 0.5f, 0.0f, 0.0f}, 0.01);

    debug::FreeCameraInput fastUp;
    fastUp.up = true;
    fastUp.fast = true;
    fastUp.lookUpDegrees = 500.0f;  // never past straight up
    camera.placeAt({0.0f, 0.0f, 0.0f}, 0.0f, 0.0f);
    camera.update(fastUp, 1.0);
    CHECK(camera.position().y == Approx(debug::FreeCamera::kSpeed * debug::FreeCamera::kFastFactor));
    CHECK(camera.pitchDegrees() == Approx(debug::FreeCamera::kMaxPitchDegrees));
}

// The probe names what the tester sees in the middle of the screen: the
// nearest object in front, even a turned one, and the ground behind it
// only when nothing is in the way.
TEST_CASE("The look probe finds the nearest box, then the ground", "[debug]") {
    const auto map = flatMap({debugBox({0.0f, 100.0f, -1000.0f}, {100.0f, 100.0f, 100.0f}, 5),
                              debugBox({0.0f, 100.0f, -600.0f}, {300.0f, 100.0f, 20.0f}, 9, glm::radians(90.0f))});
    // A box turned by 90 degrees is long along Z: the probe going down
    // the X axis at z = -500 hits it, though unturned it would not.
    const auto turned = debug::probeLook(map, {-1500.0f, 100.0f, -500.0f}, {1.0f, 0.0f, 0.0f});
    REQUIRE(turned);
    CHECK(turned->kind == debug::LookTarget::Kind::Object);
    CHECK(turned->object == 9);
    CHECK(turned->distance == Approx(1480.0f).margin(0.5));

    const auto nearest = debug::probeLook(map, {0.0f, 100.0f, 0.0f}, {0.0f, 0.0f, -1.0f});
    REQUIRE(nearest);
    CHECK(nearest->object == 9);  // the nearer of the two in line

    const auto ground = debug::probeLook(map, {1500.0f, 500.0f, 0.0f}, {0.0f, -1.0f, 0.0f});
    REQUIRE(ground);
    CHECK(ground->kind == debug::LookTarget::Kind::Ground);
    CHECK(ground->point.y == Approx(0.0f).margin(1.0));

    CHECK_FALSE(debug::probeLook(map, {0.0f, 500.0f, 0.0f}, {0.0f, 1.0f, 0.0f}));  // the sky
}

// The tile description goes into notes about the terrain: it must name
// the tile under the point and its orientation flags, which the map
// audit (block 28) checks.
TEST_CASE("The tile under a point is described with its orientation", "[debug]") {
    auto terrain = makeTerrain([](int, int) { return 64; });
    auto& tile = terrain.blocks[0].tiles[5];  // column 1, row 1 of the first block
    tile.textureIndex = 41;
    tile.orientation = formats::TileOrientation::FlipX | formats::TileOrientation::Rotate90;
    const TerrainHeightField field(terrain);
    // Tile rows count from the block's far edge (row 0 at z = zOffset + kBlockSize).
    const float x = -2048.0f + 512.0f * 1.5f;
    const float z = -2048.0f + 2048.0f - 512.0f * 1.5f;
    const std::string text = debug::describeTile(field, {x, 64.0f, z});
    CHECK(text.find("texture 41") != std::string::npos);
    CHECK(text.find("flip-x rot90") != std::string::npos);
    CHECK(text.find("height 64") != std::string::npos);
    CHECK(debug::describeTile(field, {9000.0f, 0.0f, 0.0f}) == "off the map");
}

// The launcher must start what was chosen: the map, a campaign mission
// only on a map that has one, and its settings kept from map to map.
TEST_CASE("The debug launcher starts the chosen map with its settings", "[debug]") {
    debug::DebugLauncher launcher(someMaps(), game::GameVersion::Pc);
    CHECK(launcher.menu().items().size() == 3);
    CHECK(launcher.menu().items()[1].detail == "M07  COLD  20 OBJECTS");

    launcher.handle(MenuInput::Down);
    launcher.handle(MenuInput::Confirm);  // KEEP
    REQUIRE(launcher.page() == debug::DebugLauncher::Page::Settings);
    // The page opens on START: up to RULES, from PC to PS1; up to MODE,
    // the mission; then down to START, past HOGS (not for missions).
    launcher.handle(MenuInput::Up);
    launcher.handle(MenuInput::Up);
    launcher.handle(MenuInput::Left);
    launcher.handle(MenuInput::Up);
    launcher.handle(MenuInput::Up);
    launcher.handle(MenuInput::Right);
    for (int i = 0; i < 3; ++i) launcher.handle(MenuInput::Down);
    const auto started = launcher.handle(MenuInput::Confirm);
    REQUIRE(started.type == debug::DebugLauncher::Result::Type::Start);
    CHECK(started.settings.map == "KEEP");
    CHECK(started.settings.mission == 7);
    CHECK(started.settings.rules == game::GameVersion::PlayStation);  // changed from PC
    CHECK(started.settings.computer == debug::DebugComputer::Others);

    // Back on the list after the match, on the next map without a mission:
    // only a free match, the rules kept.
    launcher.showMaps("TEST");
    launcher.handle(MenuInput::Confirm);
    const auto free = launcher.handle(MenuInput::Confirm);
    REQUIRE(free.type == debug::DebugLauncher::Result::Type::Start);
    CHECK(free.settings.map == "TEST");
    CHECK_FALSE(free.settings.mission);
    CHECK(free.settings.rules == game::GameVersion::PlayStation);

    launcher.showMaps();
    CHECK(launcher.handle(MenuInput::Back).type == debug::DebugLauncher::Result::Type::Quit);
}

// A map belongs to the campaign mission played on it, so MODE offers the
// right mission and the notes say which one.
TEST_CASE("The campaign mission of a map is found by name", "[debug]") {
    const auto& mission = game::campaignMission(7);
    CHECK(debug::campaignMissionOn(mission.map) == 7);
    CHECK(debug::campaignMissionOn(core::toLower(mission.map)) == 7);
    CHECK(debug::campaignMissionOn(game::campaignMission(game::kBootCampMission).map) == game::kBootCampMission);
    CHECK_FALSE(debug::campaignMissionOn("NOT-A-MAP"));
}

// Teleporting puts the hog on top of what is at the point (a roof, not
// inside it) and standing still, so it can be played from there at once.
TEST_CASE("A teleported hog stands on top of the object looked at", "[debug]") {
    const auto map = flatMap({debugBox({500.0f, 100.0f, 0.0f}, {200.0f, 100.0f, 200.0f}, 3)});
    std::vector<Hog> hogs{makeHog(map, -500.0f, 0.0f, 0), makeHog(map, -900.0f, 0.0f, 1)};
    World world(map, hogs);
    world.debugTeleport(0, {500.0f, 200.0f, 0.0f});
    checkClose(world.hogs()[0].position, {500.0f, 200.0f, 0.0f});
    CHECK(world.hogs()[0].motion.state == MotionState::Standing);
}

// Infinite health protects the chosen team only, and setting health never
// kills: the cheats are for trying things, not for deciding the match.
TEST_CASE("Debug health changes keep hogs alive", "[debug]") {
    const auto map = flatMap();
    std::vector<Hog> hogs{makeHog(map, -500.0f, 0.0f, 0), makeHog(map, 500.0f, 0.0f, 1)};
    World world(map, hogs);
    world.debugSetInvulnerable(0, true);
    std::vector<GameEvent> events;
    std::vector<Hog> copy = world.hogs();
    damageHog(copy, 0, 50.0f, events);
    damageHog(copy, 1, 50.0f, events);
    CHECK(copy[0].health == Approx(kMaxHealth));
    CHECK(copy[1].health == Approx(kMaxHealth - 50.0f));

    world.debugSetHealth(1, 0.0f);
    CHECK(world.hogs()[1].health == Approx(1.0f));
    CHECK(world.hogs()[1].alive);
}

// ALL WEAPONS gives every weapon as the hog's own, with the world's
// actions (SKIP TURN) once, at the end of the list where the weapon menu
// expects them.
TEST_CASE("All weapons gives every weapon with the actions last", "[debug]") {
    const auto map = flatMap();
    std::vector<Hog> hogs{makeHog(map, -500.0f, 0.0f, 0), makeHog(map, 500.0f, 0.0f, 1)};
    World world(map, hogs);
    world.debugGiveAllWeapons(0);
    const auto& hog = world.hogs()[0];
    CHECK(hog.weapons.back() == WeaponId::SkipTurn);
    CHECK(std::count(hog.weapons.begin(), hog.weapons.end(), WeaponId::SkipTurn) == 1);
    CHECK(std::find(hog.weapons.begin(), hog.weapons.end(), WeaponId::Airstrike) != hog.weapons.end());
    CHECK(hog.ownCount() + hog.footerActions == hog.weapons.size());
}

// WIN NOW and LOSE NOW end the match as if it had been played to the end,
// so the end-of-match events (results, music, campaign) can be tried.
TEST_CASE("Ending the match from the debug tools reports the winner", "[debug]") {
    const auto map = flatMap();
    std::vector<Hog> hogs{makeHog(map, -500.0f, 0.0f, 0), makeHog(map, 500.0f, 0.0f, 1)};
    World world(map, hogs);
    world.debugEndMatch(1);
    const auto events = world.update(kStep, {}, makeAnimations());
    CHECK(world.phase() == MatchPhase::Over);
    CHECK(world.winner() == 1);
    CHECK(std::any_of(events.begin(), events.end(),
                      [](const GameEvent& e) { return e.type == GameEventType::MatchOver && e.team == 1; }));
}

// A crate dropped from the debug menu comes down by parachute like an
// objective's reward and can be picked up once it has landed.
TEST_CASE("A debug crate falls where the camera looks", "[debug]") {
    const auto map = flatMap();
    std::vector<Hog> hogs{makeHog(map, -500.0f, 0.0f, 0), makeHog(map, 500.0f, 0.0f, 1)};
    World world(map, hogs);
    const std::size_t before = world.pickups().size();
    world.debugDropCrate({300.0f, 0.0f, 300.0f}, WeaponId::Bazooka);
    const auto events = world.update(kStep, {}, makeAnimations());
    REQUIRE(world.pickups().size() == before + 1);
    const auto& crate = world.pickups().back();
    CHECK(crate.weapon() == WeaponId::Bazooka);
    CHECK(crate.falling());
    CHECK(crate.centre.x == Approx(300.0f));
    CHECK(std::any_of(events.begin(), events.end(),
                      [](const GameEvent& e) { return e.type == GameEventType::ObjectiveDone && e.dropped; }));
}
