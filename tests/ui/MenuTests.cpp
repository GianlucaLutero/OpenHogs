// Tests for the menus: ui::Menu, ui::FrontEnd, ui::PauseMenu, and the
// timed messages of ui::MessageBanner.
//
// These decide where every key press in a menu leads. A mistake can start
// the wrong level, quit the game by accident, lose a volume change, or
// leave the player stuck on a page with no way back.

#include "openhogs/ui/FrontEnd.h"
#include "openhogs/ui/Menu.h"
#include "openhogs/ui/MessageBanner.h"
#include "openhogs/ui/PauseMenu.h"

#include <catch2/catch_test_macros.hpp>

using namespace openhogs::ui;

namespace {

MenuItem action(int id, bool enabled = true) {
    MenuItem item;
    item.id = id;
    item.label = "ITEM " + std::to_string(id);
    item.enabled = enabled;
    return item;
}

MenuItem slider(int id, int value) {
    MenuItem item = action(id);
    item.kind = MenuItem::Kind::Slider;
    item.value = value;
    item.maxValue = 10;
    return item;
}

FrontEnd makeFrontEnd() {
    return FrontEnd(UiStrings{}, {"BOOM", "BRIDGE", "CAMP"}, VolumeLevels{});
}

FrontEndResult press(FrontEnd& frontEnd, std::initializer_list<MenuInput> inputs) {
    FrontEndResult last;
    for (const auto input : inputs) last = frontEnd.handle(input);
    return last;
}

} // namespace

TEST_CASE("The selection skips disabled items and wraps around", "[ui][menu]") {
    // ONE PLAYER is shown greyed out until the campaign exists: the cursor
    // must never land on it, and moving past either end must wrap like
    // the original's menus.
    Menu menu("TITLE", {action(0, false), action(1), action(2)});
    CHECK(menu.selectedItem().id == 1);  // starts on the first usable item

    CHECK(menu.handle(MenuInput::Down).type == MenuResponse::Type::Moved);
    CHECK(menu.selectedItem().id == 2);
    menu.handle(MenuInput::Down);
    CHECK(menu.selectedItem().id == 1);  // wrapped, skipping item 0
    menu.handle(MenuInput::Up);
    CHECK(menu.selectedItem().id == 2);
}

TEST_CASE("Confirm activates actions; left and right change sliders within limits", "[ui][menu]") {
    // Sliders must stop at 0 and at their maximum, and confirming a slider
    // must not count as picking an action.
    Menu menu("VOLUME", {slider(5, 9), action(6)});
    CHECK(menu.handle(MenuInput::Confirm).type == MenuResponse::Type::None);

    CHECK(menu.handle(MenuInput::Right).type == MenuResponse::Type::Changed);
    CHECK(menu.item(5).value == 10);
    CHECK(menu.handle(MenuInput::Right).type == MenuResponse::Type::None);  // already full

    menu.handle(MenuInput::Down);
    CHECK(menu.handle(MenuInput::Left).type == MenuResponse::Type::None);  // not a slider
    const auto response = menu.handle(MenuInput::Confirm);
    CHECK(response.type == MenuResponse::Type::Activated);
    CHECK(response.itemId == 6);
}

TEST_CASE("Long menus scroll so the selected item stays visible", "[ui][menu]") {
    // The level list can hold more maps than fit on screen.
    std::vector<MenuItem> items;
    for (int i = 0; i < 20; ++i) items.push_back(action(i));
    Menu menu("LEVELS", items);
    CHECK(menu.firstVisible(9) == 0);
    for (int i = 0; i < 15; ++i) menu.handle(MenuInput::Down);
    const auto first = menu.firstVisible(9);
    CHECK(first <= 15);
    CHECK(first + 9 > 15);
    for (int i = 0; i < 4; ++i) menu.handle(MenuInput::Down);  // the last item
    CHECK(menu.firstVisible(9) == 11);                         // the list ends at the bottom
}

TEST_CASE("DEATH MATCH: picking a level starts a match against the computer", "[ui][frontend]") {
    // ONE PLAYER -> DEATH MATCH is a skirmish: the player has the team that
    // plays first, the computer all the others.
    auto frontEnd = makeFrontEnd();
    CHECK(frontEnd.screen() == FrontEndScreen::Main);
    press(frontEnd, {MenuInput::Confirm});  // ONE PLAYER
    CHECK(frontEnd.screen() == FrontEndScreen::OnePlayer);
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm});  // DEATH MATCH (LOAD GAME is greyed out: no save)
    CHECK(frontEnd.screen() == FrontEndScreen::SelectLevel);

    const auto chosen = press(frontEnd, {MenuInput::Down, MenuInput::Confirm});
    CHECK(chosen.request == FrontEndResult::Request::LevelChosen);
    CHECK(chosen.map == "BRIDGE");

    const auto start = frontEnd.setLevelTeams({2, 0, 5});
    CHECK(start.request == FrontEndResult::Request::StartMatch);
    CHECK(start.map == "BRIDGE");
    CHECK(start.settings.computerTeams == std::vector<int>{0, 5});
}

TEST_CASE("MULTI-PLAYER: each team gets a nation and a player, CPU or nobody", "[ui][frontend]") {
    // The PLAYERS page has two rows per team of the map: its nation, and who
    // plays it (PLAYER, CPU or OFF). START GAME passes the choices on.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm, MenuInput::Confirm});  // MULTI-PLAYER, BOOM
    REQUIRE(frontEnd.setLevelTeams({0, 1, 2}).request == FrontEndResult::Request::None);
    REQUIRE(frontEnd.screen() == FrontEndScreen::Players);
    CHECK(frontEnd.menu().selectedItem().label == "START GAME");  // ready to go: everybody human
    CHECK(frontEnd.menu().item(0).label == "TEAM A");
    CHECK(frontEnd.menu().item(0).choiceText() == "TOMMY'S TROTTERS");  // team 0's usual nation

    press(frontEnd, {MenuInput::Up, MenuInput::Left});  // the third team: who plays -> OFF (wraps round)
    CHECK(frontEnd.menu().selectedItem().choiceText() == "OFF");
    press(frontEnd, {MenuInput::Up, MenuInput::Up, MenuInput::Right});  // the second team -> CPU
    CHECK(frontEnd.menu().selectedItem().choiceText() == "CPU");
    press(frontEnd, {MenuInput::Up, MenuInput::Right, MenuInput::Right});  // its nation, two steps on
    CHECK(frontEnd.menu().selectedItem().choiceText() == "SOW-A-KRAUTS");

    for (int i = 0; i < 4; ++i) press(frontEnd, {MenuInput::Down});  // START GAME
    const auto start = press(frontEnd, {MenuInput::Confirm});
    CHECK(start.request == FrontEndResult::Request::StartMatch);
    CHECK(start.map == "BOOM");
    CHECK(start.settings.computerTeams == std::vector<int>{1});
    CHECK(start.settings.conditions.removedTeams == std::vector<int>{2});
    CHECK(start.settings.teamNations.at(1) == 3);
    CHECK(start.settings.teamNations.at(0) == 0);

    // Back from PLAYERS returns to the level list.
    frontEnd.setLevelTeams({0, 1});
    press(frontEnd, {MenuInput::Back});
    CHECK(frontEnd.screen() == FrontEndScreen::SelectLevel);
}

TEST_CASE("A match needs at least two teams in play", "[ui][frontend]") {
    // With every team but one switched off there is nobody to fight.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm, MenuInput::Confirm});
    frontEnd.setLevelTeams({0, 1});
    press(frontEnd, {MenuInput::Up, MenuInput::Left});  // the second team -> OFF
    const auto start = press(frontEnd, {MenuInput::Down, MenuInput::Confirm});
    CHECK(start.request == FrontEndResult::Request::None);
    CHECK(frontEnd.screen() == FrontEndScreen::Players);
}

TEST_CASE("Field conditions set hogs, turn time, deathmatch, health, sudden death and select pig", "[ui][frontend]") {
    // The original's FIELD CONDITIONS page, in its order; the defaults
    // leave the map as it is and play the usual last-team-standing match.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm, MenuInput::Confirm});
    frontEnd.setLevelTeams({0, 1});
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm});  // FIELD CONDITIONS
    REQUIRE(frontEnd.screen() == FrontEndScreen::FieldConditions);
    CHECK(frontEnd.menu().item(1).choiceText() == "60");  // turn time
    press(frontEnd, {MenuInput::Right, MenuInput::Right, MenuInput::Right});  // 3 hogs per team
    press(frontEnd, {MenuInput::Down, MenuInput::Left, MenuInput::Left});     // 30 s
    press(frontEnd, {MenuInput::Down, MenuInput::Right});                     // deathmatch to 3 points
    press(frontEnd, {MenuInput::Down, MenuInput::Right, MenuInput::Right});   // double health
    press(frontEnd, {MenuInput::Down, MenuInput::Right});                     // sudden death at 10
    press(frontEnd, {MenuInput::Down, MenuInput::Right});                     // select pig on
    press(frontEnd, {MenuInput::Back});
    REQUIRE(frontEnd.screen() == FrontEndScreen::Players);
    const auto start = press(frontEnd, {MenuInput::Up, MenuInput::Confirm});  // START GAME
    REQUIRE(start.request == FrontEndResult::Request::StartMatch);
    CHECK(start.settings.conditions.hogsPerTeam == 3);
    CHECK(start.settings.turnSeconds == 30.0);
    CHECK(start.settings.conditions.healthFactor == 2.0f);
    CHECK(start.settings.suddenDeathRound == 10);
    CHECK(start.settings.deathmatchLimit == 3);
    CHECK(start.settings.selectPig);
}

TEST_CASE("Two teams cannot fight for the same nation", "[ui][frontend]") {
    // The owner chose one nation per team (decision 60): changing a team's
    // nation passes over the ones other playing teams have, so the
    // uniforms and names of the teams always differ.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm, MenuInput::Confirm});  // MULTI-PLAYER, BOOM
    frontEnd.setLevelTeams({0, 1});                // teams start British and American
    frontEnd.handle(MenuInput::Down);              // FIELD CONDITIONS
    frontEnd.handle(MenuInput::Down);              // BACK
    frontEnd.handle(MenuInput::Down);              // team A's nation (wraps round)
    REQUIRE(frontEnd.menu().selectedItem().id == 0);
    frontEnd.handle(MenuInput::Right);             // American is team B's: skipped
    CHECK(frontEnd.menu().item(0).value == 2);
    frontEnd.handle(MenuInput::Left);              // back past American to British
    CHECK(frontEnd.menu().item(0).value == 0);
}

TEST_CASE("A level without teams cannot be started", "[ui][frontend]") {
    // Some maps are scenery only; picking one must not start an empty match.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm, MenuInput::Confirm});  // MULTI-PLAYER, BOOM
    CHECK(frontEnd.setLevelTeams({}).request == FrontEndResult::Request::None);
    CHECK(frontEnd.screen() == FrontEndScreen::SelectLevel);
}

TEST_CASE("ONE PLAYER: NEW GAME asks for a nation, LOAD GAME needs a saved campaign", "[ui][frontend]") {
    // A campaign is fought for one of the six nations; LOAD GAME must not be
    // offered when there is nothing to load.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Confirm});
    CHECK_FALSE(frontEnd.menu().item(1).enabled);  // LOAD GAME
    press(frontEnd, {MenuInput::Confirm});  // NEW GAME
    REQUIRE(frontEnd.screen() == FrontEndScreen::SelectTeam);
    CHECK(frontEnd.menu().items().size() == 7);  // six nations and BACK
    const auto chosen = press(frontEnd, {MenuInput::Down, MenuInput::Confirm});
    CHECK(chosen.request == FrontEndResult::Request::NewCampaign);
    CHECK(chosen.nation == 1);

    frontEnd.setSavedCampaign(true);
    CHECK(frontEnd.menu().selectedItem().id == 1);  // LOAD GAME first when there is a save
    CHECK(press(frontEnd, {MenuInput::Confirm}).request == FrontEndResult::Request::LoadCampaign);
}

TEST_CASE("Choices go round with left and right", "[ui][menu]") {
    // With two words (PLAYER / CPU) either key must swap them.
    MenuItem choice = action(1);
    choice.kind = MenuItem::Kind::Choice;
    choice.choices = {"PLAYER", "CPU"};
    Menu menu("PLAYERS", {choice});
    CHECK(menu.handle(MenuInput::Left).type == MenuResponse::Type::Changed);
    CHECK(menu.item(1).choiceText() == "CPU");
    menu.handle(MenuInput::Left);
    CHECK(menu.item(1).choiceText() == "PLAYER");
    CHECK(menu.handle(MenuInput::Confirm).type == MenuResponse::Type::None);  // not an action
}

TEST_CASE("Back always leads back to the main menu", "[ui][frontend]") {
    // Every page must have a way out, by Esc or by its BACK entry.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Confirm, MenuInput::Back});
    CHECK(frontEnd.screen() == FrontEndScreen::Main);

    press(frontEnd, {MenuInput::Down, MenuInput::Down, MenuInput::Confirm});  // OPTIONS
    CHECK(frontEnd.screen() == FrontEndScreen::Options);
    // AUDIO opens VOLUME CONTROL, which has no BACK entry: Esc returns.
    press(frontEnd, {MenuInput::Confirm});
    CHECK(frontEnd.screen() == FrontEndScreen::Volume);
    press(frontEnd, {MenuInput::Back});
    CHECK(frontEnd.screen() == FrontEndScreen::Options);
    // BACK is the last entry of OPTIONS (one step up from AUDIO).
    const auto result = press(frontEnd, {MenuInput::Up, MenuInput::Confirm});
    CHECK(frontEnd.screen() == FrontEndScreen::Main);
    CHECK(result.sound == MenuSound::Back);
}

TEST_CASE("Quitting asks first, and a hasty double Enter does not quit", "[ui][frontend]") {
    // Esc on the main menu, or QUIT, opens the quit question with NO selected:
    // the game must never close because a key was pressed twice.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Back});
    CHECK(frontEnd.screen() == FrontEndScreen::ConfirmQuit);
    CHECK(press(frontEnd, {MenuInput::Confirm}).request == FrontEndResult::Request::None);
    CHECK(frontEnd.screen() == FrontEndScreen::Main);

    press(frontEnd, {MenuInput::Back});
    CHECK(press(frontEnd, {MenuInput::Up, MenuInput::Confirm}).request == FrontEndResult::Request::Quit);
}

TEST_CASE("Volume sliders report every change", "[ui][frontend]") {
    // The application applies the new volumes at once, so the player hears
    // the difference while moving the slider.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Down, MenuInput::Confirm, MenuInput::Confirm});  // AUDIO
    press(frontEnd, {MenuInput::Down});  // from MODE to MASTER
    const auto result = press(frontEnd, {MenuInput::Left, MenuInput::Left});
    CHECK(result.request == FrontEndResult::Request::VolumesChanged);
    CHECK(frontEnd.volumes().master == kMaxVolumeLevel - 2);

    press(frontEnd, {MenuInput::Down, MenuInput::Left});  // SFX
    CHECK(frontEnd.volumes().effects == kMaxVolumeLevel - 1);
    CHECK(frontEnd.volumes().master == kMaxVolumeLevel - 2);
}

TEST_CASE("VOICES switches speech off and back to its level; MODE picks mono", "[ui][frontend]") {
    // The original's VOICES is on or off: switching it on again must give
    // back the speech level of the configuration, not full volume.
    VolumeLevels start;
    start.speech = 6;
    FrontEnd frontEnd(UiStrings{}, {"ROAD"}, start);
    press(frontEnd, {MenuInput::Down, MenuInput::Down, MenuInput::Confirm, MenuInput::Confirm});  // AUDIO
    press(frontEnd, {MenuInput::Left});  // MODE: STEREO -> MONO
    CHECK(frontEnd.volumes().mode == SoundModeChoice::Mono);
    press(frontEnd, {MenuInput::Up, MenuInput::Left});  // VOICES (up wraps from MODE): ON -> OFF
    CHECK(frontEnd.volumes().speech == 0);
    press(frontEnd, {MenuInput::Right});
    CHECK(frontEnd.volumes().speech == 6);
}

TEST_CASE("The pause menu resumes, or aborts only after confirmation", "[ui][pause]") {
    // Aborting throws the match away, so it needs a YES; Esc and CONTINUE
    // must both get back into the match.
    PauseMenu pause{UiStrings{}, false};
    CHECK(pause.handle(MenuInput::Back).request == PauseResult::Request::Resume);

    pause.reset(VolumeLevels{});
    CHECK(pause.handle(MenuInput::Confirm).request == PauseResult::Request::Resume);

    pause.reset(VolumeLevels{});
    pause.handle(MenuInput::Up);  // ABORT SKIRMISH, the last item
    CHECK(pause.menu().selectedItem().label == "ABORT SKIRMISH");
    CHECK(pause.handle(MenuInput::Confirm).request == PauseResult::Request::None);
    CHECK(pause.confirming());
    CHECK(pause.handle(MenuInput::Confirm).request == PauseResult::Request::None);  // NO is selected
    CHECK_FALSE(pause.confirming());

    pause.handle(MenuInput::Confirm);  // ABORT SKIRMISH again
    pause.handle(MenuInput::Up);       // YES
    CHECK(pause.handle(MenuInput::Confirm).request == PauseResult::Request::Abort);

    // In the campaign the same item leaves the mission.
    PauseMenu campaign{UiStrings{}, true};
    campaign.handle(MenuInput::Up);
    CHECK(campaign.menu().selectedItem().label == "ABORT MISSION");
}

TEST_CASE("The pause menu changes the volumes as the original's does", "[ui][pause]") {
    // The executable's pause menu has the two volume bars and the speech
    // switch (FUN_0045a9b0): changing them must be heard at once, and a
    // bar shows volume / 5 notches of 20.
    PauseMenu pause{UiStrings{}, false};
    VolumeLevels levels;
    levels.master = 6;
    levels.effects = 10;
    levels.speech = 7;
    pause.reset(levels);
    CHECK(pause.litNotches(PauseMenu::kMasterVolume) == 12);

    pause.handle(MenuInput::Down);  // MASTER VOLUME
    auto result = pause.handle(MenuInput::Left);
    CHECK(result.request == PauseResult::Request::VolumesChanged);
    CHECK(result.volumes.master == 5);
    CHECK(pause.litNotches(PauseMenu::kMasterVolume) == 10);

    pause.handle(MenuInput::Down);  // SFX VOLUME
    pause.handle(MenuInput::Down);  // SPEECH
    result = pause.handle(MenuInput::Right);  // ON -> OFF
    CHECK(result.volumes.speech == 0);
    result = pause.handle(MenuInput::Left);   // back ON, at the level it had
    CHECK(result.volumes.speech == 7);
}

TEST_CASE("Messages disappear after their time; a new one replaces the old", "[ui][banner]") {
    // "GET READY ..." must not stay over the next turn, and the end of the
    // match message must stay until the players leave.
    MessageBanner banner;
    banner.show("GET READY", 2.0);
    banner.update(1.0);
    REQUIRE(banner.current());
    CHECK(banner.progress() == 0.5);
    banner.show("VICTORY", -1.0);
    CHECK(*banner.current() == "VICTORY");
    banner.update(100.0);
    CHECK(banner.current());

    banner.show("GET READY", 2.0);
    banner.update(2.5);
    CHECK_FALSE(banner.current());
}

TEST_CASE("CONTROLS and CREDITS open from OPTIONS and lead back to it", "[ui][frontend]") {
    // The original's OPTIONS has three pages; each must return to OPTIONS
    // with Esc, as the original, and CONTROLS must list the keys.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Down, MenuInput::Confirm});  // OPTIONS
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm});                   // CONTROLS
    CHECK(frontEnd.screen() == FrontEndScreen::Controls);
    CHECK(frontEnd.menu().items().front().detail == "W / UP");
    press(frontEnd, {MenuInput::Back});
    CHECK(frontEnd.screen() == FrontEndScreen::Options);
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm});                   // CREDITS
    CHECK(frontEnd.screen() == FrontEndScreen::Credits);
    press(frontEnd, {MenuInput::Back});
    CHECK(frontEnd.screen() == FrontEndScreen::Options);
}

TEST_CASE("CONTROLS gives a control the next key pressed, and Escape cancels", "[ui][frontend]") {
    // The original lets every key be changed on CONTROLS: the chosen row
    // waits for a key. The change must show at once and be reported for
    // saving; Escape must leave the keys as they were, never bind itself.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Down, MenuInput::Confirm});  // OPTIONS
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm});                   // CONTROLS
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm});                   // BACK (walk back)
    REQUIRE(frontEnd.waitingForKey() == Control::Backward);

    const auto result = frontEnd.keyPressed("K");
    CHECK(result.request == FrontEndResult::Request::ControlsChanged);
    CHECK_FALSE(frontEnd.waitingForKey());
    CHECK(frontEnd.menu().items()[1].detail == "K");
    CHECK(frontEnd.menu().selectedIndex() == 1);  // still on its row

    press(frontEnd, {MenuInput::Confirm});
    CHECK(frontEnd.keyPressed("Escape").request == FrontEndResult::Request::None);
    CHECK(frontEnd.keyBindings().keys(Control::Backward) == std::vector<std::string>{"K"});
}

TEST_CASE("FIELD CONDITIONS is shown over the level list and the team holders follow the choices", "[ui][frontend]") {
    // The original writes FIELD CONDITIONS on the level panel, so the level
    // list must be known while it is open; the MULTI-PLAYER page reports
    // who plays each team for its holders.
    auto frontEnd = makeFrontEnd();
    press(frontEnd, {MenuInput::Down, MenuInput::Confirm, MenuInput::Confirm});  // MULTI-PLAYER, first map
    frontEnd.setLevelTeams({0, 1});
    CHECK(frontEnd.screen() == FrontEndScreen::Players);
    CHECK(frontEnd.teamControls() == std::vector<int>{0, 0});
    press(frontEnd, {MenuInput::Up, MenuInput::Right});  // the second team's control: CPU
    CHECK(frontEnd.teamControls() == std::vector<int>{0, 1});
    press(frontEnd, {MenuInput::Down, MenuInput::Down, MenuInput::Confirm});  // FIELD CONDITIONS
    CHECK(frontEnd.screen() == FrontEndScreen::FieldConditions);
    REQUIRE(frontEnd.menuUnder() != nullptr);
    CHECK(frontEnd.menuUnder()->title() == UiStrings{}.selectLevel);
}

TEST_CASE("The PlayStation's pause menu shows a greyed VIBRATION line that is skipped", "[ui][menu]") {
    // Under the PlayStation rules the pause menu has VIBRATION ON between
    // the voices and ABORT, greyed out: moving down from the voices must
    // land on ABORT, never on the line nobody can change.
    PauseMenu pause{UiStrings{}, true, true};
    REQUIRE(pause.menu().items().size() == 6);
    CHECK(pause.menu().items()[4].label == "VIBRATION ON");
    CHECK_FALSE(pause.menu().items()[4].enabled);
    for (int i = 0; i < 3; ++i) pause.handle(MenuInput::Down);  // to SPEECH
    pause.handle(MenuInput::Down);
    CHECK(pause.menu().selectedItem().id == PauseMenu::kAbort);
    // The PC's menu keeps its five lines.
    CHECK(PauseMenu(UiStrings{}, true).menu().items().size() == 5);
}
