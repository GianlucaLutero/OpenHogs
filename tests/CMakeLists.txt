# Unit test module.
#
# Uses Catch2 v3, downloaded automatically by CMake the first time you
# configure the project. Run the tests with:
#
#     ctest --test-dir build --output-on-failure
#
# See tests/README.md for the rules every test must follow.

include(FetchContent)

FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.7.1
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(Catch2)

add_executable(openhogs_tests
    support/IsoBuilder.cpp
    support/TempDirectory.cpp
    core/BinaryReaderTests.cpp
    core/IniFileTests.cpp
    core/PathUtilsTests.cpp
    core/VirtualFileSystemTests.cpp
    content/ContentConfigTests.cpp
    content/ContentPackTests.cpp
    content/ContentManagerTests.cpp
    content/ConfigLocationTests.cpp
    formats/MglPictureTests.cpp
    formats/GameTextTests.cpp
    formats/MapFormatsTests.cpp
    formats/ModelTests.cpp
    formats/PackageArchiveTests.cpp
    formats/PsxDiscTests.cpp
    formats/XaAudioTests.cpp
    formats/TextTableTests.cpp
    formats/TimImageTests.cpp
    formats/AudioFormatsTests.cpp
    formats/CharacterFormatsTests.cpp
    formats/FontFormatsTests.cpp
    audio/AudioTests.cpp
    extractor/AssetExtractorTests.cpp
    extractor/PngWriterTests.cpp
    scene/SceneTests.cpp
    scene/CharacterPoseTests.cpp
    scene/CharacterLibraryTests.cpp
    scene/CharacterExpressionsTests.cpp
    scene/ParticleTests.cpp
    scene/MapColoursTests.cpp
    game/GameTests.cpp
    game/ScreenWeatherTests.cpp
    game/MovementTests.cpp
    game/HogHandlingTests.cpp
    game/DestructibleTests.cpp
    game/ObjectiveTests.cpp
    game/PickupTests.cpp
    game/WeaponTests.cpp
    game/ComputerPlayerTests.cpp
    game/BattleAwardTests.cpp
    game/ArrivalTests.cpp
    game/CampaignTests.cpp
    game/LevelsTests.cpp
    game/DebriefTests.cpp
    game/NewspaperTests.cpp
    game/MatchSoundsTests.cpp
    game/MultiplayerTests.cpp
    game/TrainingTests.cpp
    game/WeaponActionTests.cpp
    game/WeaponEffectTests.cpp
    game/WeaponReachTests.cpp
    game/RifleSightTests.cpp
    game/MountTests.cpp
    ui/TextLayoutTests.cpp
    video/BinkTests.cpp
    ui/KeyBindingsTests.cpp
    ui/WeaponMenuTests.cpp
    ui/MenuTests.cpp
    ui/HudLayoutTests.cpp
    ui/OriginalMenuTests.cpp
    ui/CampaignMapTests.cpp
    ui/HudTests.cpp
    ui/HogLabelsTests.cpp
    ui/RifleSightTests.cpp
    ui/RadarTests.cpp
    ui/TextBoxTests.cpp
    ui/CampaignMenuTests.cpp
    ui/NameEntryTests.cpp
    ui/TitleScreenTests.cpp
    debug/DefectNoteTests.cpp
    debug/DebugToolsTests.cpp
    mapaudit/MapAuditTests.cpp
    scene/TerrainWaterTests.cpp
    langpack/LangpackTests.cpp)

target_include_directories(openhogs_tests PRIVATE support)
target_link_libraries(openhogs_tests PRIVATE
    OpenHogs::core
    OpenHogs::content
    OpenHogs::formats
    OpenHogs::extractor
    OpenHogs::scene
    OpenHogs::audio
    OpenHogs::game
    OpenHogs::ui
    OpenHogs::debug
    OpenHogs::mapaudit
    OpenHogs::video
    OpenHogs::langpack
    Catch2::Catch2WithMain)
openhogs_set_warnings(openhogs_tests)

# Lets tests check files shipped in the repository (e.g. translations).
target_compile_definitions(openhogs_tests PRIVATE OPENHOGS_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

# Register every TEST_CASE with CTest individually.
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(openhogs_tests)
