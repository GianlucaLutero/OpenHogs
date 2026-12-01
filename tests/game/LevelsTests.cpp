// Tests for game::Levels and game::Cutscenes: the level table and the
// videos' schedule taken from the executable.
//
// A level number off by one gives every later level the wrong map, name
// and sky (it happened: the first campaign table missed level 20, KEEP);
// a wrong schedule plays the island videos at the wrong moments.

#include "openhogs/game/Cutscenes.h"
#include "openhogs/game/Levels.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <set>

using namespace openhogs::game;

TEST_CASE("Levels keep the executable's numbering", "[game][levels]") {
    // Spot checks against the pointer array and the gtext names: level n's
    // name is gtext entry 11 + n.
    REQUIRE(allLevels().size() == 53);
    CHECK(level(0).map == "ROAD");
    CHECK(level(10).map == "CAMP");
    CHECK(level(20).map == "KEEP");
    CHECK(level(25).map == "ESTU");
    CHECK(level(25).nameEntry == 36);
    CHECK(level(52).map == "ONEWAY");
    std::set<std::string_view> maps;
    for (const auto& info : allLevels()) maps.insert(info.map);
    CHECK(maps.size() == allLevels().size());
    CHECK_THROWS_AS(level(53), std::out_of_range);
}

TEST_CASE("Skies match the levels' themes", "[game][levels]") {
    // The sky field decides the sky dome, the weather and the night sounds;
    // these levels' themes are obvious from their names.
    CHECK(findLevel("fjords")->sky == SkyType::Cold);   // GLACIER GUNS
    CHECK(findLevel("LUNAR1")->sky == SkyType::Space);  // PIGS IN SPACE
    CHECK(findLevel("BUTE")->sky == SkyType::Space);    // MOON BUTTES
    CHECK(findLevel("PLAY1")->sky == SkyType::Toy);     // PLAY PEN
    CHECK(findLevel("CREEPY2")->sky == SkyType::Night1);// GRAVEYARD SHIFT
    CHECK(findLevel("DESVAL")->sky == SkyType::Desert); // I SPY... (desert valley)
    CHECK_FALSE(findLevel("GENSNOW"));
    CHECK(isNightSky(SkyType::Sunset));
    CHECK_FALSE(isNightSky(SkyType::Sunny));
}

TEST_CASE("Videos follow the original's schedule", "[game][cutscenes]") {
    // Intro at start-up; one video per conquered island; two at the end.
    CHECK(introCutscenes().size() == 4);
    CHECK(campaignCutscenes(2).empty());
    CHECK(campaignCutscenes(6) == std::vector<std::string>{"Language/Streams/fmv 03.bik"});
    CHECK(campaignCutscenes(21) == std::vector<std::string>{"Language/Streams/fmv 06.bik"});
    CHECK(campaignCutscenes(25) == std::vector<std::string>{"Language/Streams/fmv 07.bik"});
    CHECK(campaignCutscenes(26).size() == 2);
    CHECK(campaignCutscenes(7).empty());
}

// Each level's look comes from its record: the sky picks the dome's
// pictures and the fog, fields 1-4 the recolouring. Spot checks against the
// table at 0x4D5210 and FUN_00485550: a shifted row would give a desert map
// the night's blue.
TEST_CASE("Levels carry their recolouring and sky look", "[game][levels]") {
    const auto bay = findLevel("BAY");
    REQUIRE(bay);
    CHECK(bay->sky == SkyType::Night1);
    CHECK(bay->grading.desaturation == 2);
    CHECK(bay->grading.brightness == 3);
    CHECK(bay->grading.tintPercent == 60);
    CHECK(bay->grading.tint == std::array<std::uint8_t, 3>{3, 3, 13});

    const auto devi = findLevel("DEVI");
    REQUIRE(devi);
    CHECK(devi->grading.brightness == -2);
    CHECK(devi->grading.tint == std::array<std::uint8_t, 3>{25, 0, 0});

    const auto night = skyLook(SkyType::Night1);
    CHECK(night.domePictures == "chars/night1.mad");
    CHECK(night.fogColour == std::array<std::uint8_t, 3>{0, 0, 0});
    CHECK(night.fogEnd == 2749 * kFogDistanceScale);
    const auto rain = skyLook(SkyType::Ominous);
    CHECK(rain.fogStart == 425 * kFogDistanceScale);
    CHECK(rain.domePictures == "chars/ominous.mad");
}

TEST_CASE("The PlayStation rules give the five toy and space levels its own skies", "[game][levels]") {
    // The PlayStation's level table has no toy or space sky (block 29):
    // under its rules PLAY1 and PLAY2 must be sunny, BUTE and LUNAR1 the
    // first night and CMASS the third, while the PC keeps toy and space.
    // Every other level must keep the PC's sky under both rules.
    CHECK(levelSky(level(44), true) == SkyType::Sunny);   // PLAY1
    CHECK(levelSky(level(45), true) == SkyType::Sunny);   // PLAY2
    CHECK(levelSky(level(32), true) == SkyType::Night1);  // BUTE
    CHECK(levelSky(level(42), true) == SkyType::Night1);  // LUNAR1
    CHECK(levelSky(level(37), true) == SkyType::Night3);  // CMASS
    CHECK(levelSky(level(44), false) == SkyType::Toy);
    CHECK(levelSky(level(37), false) == SkyType::Space);
    int changed = 0;
    for (const auto& info : allLevels()) {
        if (levelSky(info, true) != levelSky(info, false)) ++changed;
    }
    CHECK(changed == 5);
}

TEST_CASE("Snow falls under the cold sky and rain under the ominous one", "[game][levels]") {
    // The weather follows the sky as on the PlayStation: the Boot Camp
    // (CAMP, cold) snows, MEDIX (ominous) rains, a sunny map stays dry.
    CHECK(weatherOf(levelSky(level(10), true)) == Weather::Snow);
    CHECK(weatherOf(levelSky(level(12), true)) == Weather::Rain);
    CHECK(weatherOf(SkyType::Sunny) == Weather::None);
}

// Waiting hogs shiver on the executable's cold levels (coldsky, the nights,
// ominous) and fan themselves elsewhere (FUN_800850E4).
TEST_CASE("Levels: cold skies for the idle shiver", "[game][levels]") {
    CHECK(isColdSky(SkyType::Cold));
    CHECK(isColdSky(SkyType::Night2));
    CHECK(isColdSky(SkyType::Ominous));
    CHECK_FALSE(isColdSky(SkyType::Desert));
    CHECK_FALSE(isColdSky(SkyType::Sunset));
    CHECK_FALSE(isColdSky(SkyType::Toy));
}
