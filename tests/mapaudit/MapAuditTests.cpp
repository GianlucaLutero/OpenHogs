// Tests for the map audit (mapaudit/MapAudit.h).
//
// The audit decides which objects are reported as built wrongly; false
// alarms would bury the real defects (a crate on a roof is not floating),
// and missed ones would leave them unfixed.

#include "openhogs/mapaudit/MapAudit.h"

#include <catch2/catch_test_macros.hpp>

using namespace openhogs;

namespace {

// A flat map of one block at height 0 with a cube model: 400 model units
// across, 200 world units (scene::objectTransform halves model units).
scene::MapScene sceneWithCube() {
    scene::MapScene scene;
    scene.name = "TEST";
    scene::MeshPart part;
    for (const glm::vec3 p : {glm::vec3(-200, -200, -200), glm::vec3(200, 200, 200), glm::vec3(200, -200, 200)}) {
        part.vertices.push_back({p, {0.5f, 0.5f}, 1.0f});
    }
    scene.models["CUBE"] = {part};
    return scene;
}

formats::MapTerrain flatBlock() {
    formats::MapTerrain terrain;
    terrain.blocks.resize(1);
    terrain.blocks[0].xOffset = -1024;
    terrain.blocks[0].zOffset = -1024;
    return terrain;
}

formats::MapObject cubeAt(int x, int y, int z) {
    formats::MapObject object;
    object.modelName = "CUBE";
    object.x = static_cast<std::int16_t>(x);
    object.y = static_cast<std::int16_t>(y);
    object.z = static_cast<std::int16_t>(z);
    return object;
}

void place(scene::MapScene& scene, const std::vector<formats::MapObject>& objects) {
    for (std::size_t i = 0; i < objects.size(); ++i) {
        if (objects[i].modelName == "CUBE") scene.objects.push_back({"CUBE", scene::objectTransform(objects[i]), i});
    }
}

} // namespace

// The cube is 200 high, centred on its position: at y = 100 it stands on
// the ground, at y = 400 it floats 300 above it, at y = -150 it is all
// under ground. A cube resting on another is not floating, nor one joined
// to the side of a held-up cube (a bridge's middle, a windmill's sails).
TEST_CASE("The audit finds floating and sunk objects, not stacked or joined ones", "[mapaudit]") {
    auto scene = sceneWithCube();
    const std::vector<formats::MapObject> objects{cubeAt(0, 100, 0), cubeAt(500, 400, 500), cubeAt(-500, -150, -500),
                                                  cubeAt(0, 300, 0), cubeAt(200, 350, 0)};
    place(scene, objects);
    const auto audit = mapaudit::auditScene(scene, objects, flatBlock());
    REQUIRE(audit.floating.size() == 1);
    CHECK(audit.floating[0].object == 1);
    CHECK(audit.floating[0].amount == 300.0f);
    REQUIRE(audit.sunk.size() == 1);
    CHECK(audit.sunk[0].object == 2);
}

// Objects without a model are reported, except the hogs' starts, which
// are meant to have none; tilted and outside objects are listed too.
TEST_CASE("The audit lists missing models apart from hog starts", "[mapaudit]") {
    auto scene = sceneWithCube();
    auto missing = cubeAt(0, 0, 0);
    missing.modelName = "LOST_HUT";
    auto hog = cubeAt(10, 0, 10);
    hog.modelName = "GR_ME";
    auto tilted = cubeAt(0, 100, 300);
    tilted.angleX = 512;
    const std::vector<formats::MapObject> objects{missing, hog, tilted, cubeAt(5000, 100, 0)};
    place(scene, objects);
    const auto audit = mapaudit::auditScene(scene, objects, flatBlock());
    CHECK(audit.missingModels.at("LOST_HUT") == 1);
    CHECK(audit.hogStarts.at("GR_ME") == 1);
    CHECK_FALSE(audit.missingModels.contains("GR_ME"));
    REQUIRE(audit.tilted.size() == 1);
    CHECK(audit.tilted[0].object == 2);
    REQUIRE(audit.outside.size() == 1);
    CHECK(audit.outside[0].object == 3);
    CHECK(mapaudit::formatSummary({audit}).find("| TEST |") != std::string::npos);
}
