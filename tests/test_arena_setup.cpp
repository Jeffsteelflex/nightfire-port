#include "test_framework.h"

#include "platform/keys.h"
#include "ui/arena_setup.h"

using namespace nf::ui;

namespace {
struct SetupInput {
    bool keys[256]{};
    UiInput input{};
    Canvas canvas = make_canvas(1280, 720);
    ArenaSetup setup;

    SetupInput() {
        input.keys = keys;
        setup.open({{0x07000024, L"Skyrail", {}}, {nf::solo_arena::kRavine, L"Ravine", {}}},
                   {{0, L"Quick Game", {}}, {1, L"Arena", {}}, {0x20000002, L"Team Arena", {}}, {0x20000004, L"Capture the Flag", {}},
                    {nf::solo_arena::kKingOfTheHillScenario, L"King of the Hill", {}},
                    {nf::solo_arena::kTeamKingOfTheHillScenario, L"Team King of the Hill", {}},
                    {nf::solo_arena::kTopAgentScenario, L"Top Agent", {}},
                    {nf::solo_arena::kUplinkScenario, L"Uplink", {}},
                    {nf::solo_arena::kIndustrialEspionageScenario, L"Industrial Espionage", {}}},
                   {{0, L"Bond", {}, 0, nf::solo_arena::kBondSkin}, {1, L"Drake", {}, 0, 0x50000a5, 0x21b}},
                   {{0, L"Normal", {}}, {1, L"Pistols", {}}, {2, L"Random", {}}},
                   {{{0, L"Near", {}}, {1, L"Far", {}}, {2, L"Random", {}}}});
    }

    nf::solo_arena::Launch frame() { return setup.frame(0.016f, input, canvas, default_tokens()); }

    nf::solo_arena::Launch press(int key) {
        frame();
        keys[key] = true;
        const auto result = frame();
        keys[key] = false;
        return result;
    }
};

}  // namespace

TEST(arena_setup_opens_playable_flow_and_launches_selected_rules) {
    using Page = ArenaSetup::Page;
    SetupInput ui;
    ui.keys[nf::key::Return] = true;
    CHECK(ui.frame().level == 0 && ui.setup.page() == Page::Players);
    ui.keys[nf::key::Return] = false;
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Players);
    ui.press(nf::key::Up);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Map);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Scenario);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Character);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Handicap);
    ui.press(nf::key::Right);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Options);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Bots);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::BotCharacter);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::BotSettings);
    ui.press(nf::key::Down);
    ui.press(nf::key::Left);
    ui.press(nf::key::Escape);
    ui.press(nf::key::Escape);
    ui.press(nf::key::Escape);
    CHECK(ui.setup.page() == Page::Options);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Rules);
    ui.press(nf::key::Right);
    ui.press(nf::key::Escape);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::PlayerMods);
    ui.press(nf::key::Down);
    ui.press(nf::key::Left);
    CHECK(ui.setup.describe().ends_with("weapon_set 2 spawn_mode 2"));
    ui.press(nf::key::Right);
    ui.press(nf::key::Right);
    for (int row = 0; row < 3; ++row) ui.press(nf::key::Down);
    ui.press(nf::key::Right);  // Team ID.
    ui.press(nf::key::Escape);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Environment);
    ui.press(nf::key::Right);
    CHECK(ui.setup.describe().ends_with("spawn_mode 0"));
    ui.press(nf::key::Right);
    for (int row = 0; row < 4; ++row) {
        ui.press(nf::key::Down);
        ui.press(nf::key::Right);
    }
    ui.press(nf::key::Right);
    ui.press(nf::key::Escape);
    for (int row = 0; row < 4; ++row) ui.press(nf::key::Up);
    const auto launch = ui.press(nf::key::Return);
    CHECK(launch.level == 0x07000024 && launch.rules.roster[nf::solo_arena::bot_participant(0)].enabled && launch.rules.roster[nf::solo_arena::bot_participant(0)].health == 75);
    CHECK(launch.rules.score_limit == 4 && launch.rules.roster[nf::solo_arena::kDefaultHuman].health == 125);
    CHECK(launch.rules.weapon_set == 1 && launch.rules.spawn_mode == nf::solo_arena::SpawnMode::Far);
    CHECK(!launch.rules.team_id);
    CHECK(launch.rules.fixed_gun_emplacements && launch.rules.explosive_scenery);
    CHECK(!launch.rules.grapple);
    CHECK(launch.rules.mini_vehicles == nf::solo_arena::MiniVehicles::Helicopters);
    CHECK(!ui.setup.active());
}

TEST(arena_setup_ravine_and_back_keep_the_expected_flow) {
    using Page = ArenaSetup::Page;
    SetupInput ui;
    ui.press(nf::key::Return);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Scenario);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Scenario);  // Ravine has no bot navigation.
    ui.press(nf::key::Escape);
    CHECK(ui.setup.page() == Page::Map);
    ui.press(nf::key::Return);
    ui.press(nf::key::Return);
    ui.press(nf::key::Return);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Options);
    ui.press(nf::key::Down);
    CHECK(ui.press(nf::key::Return).level == 0 && ui.setup.page() == Page::Options);
    ui.press(nf::key::Up);
    CHECK(ui.press(nf::key::Return).level == nf::solo_arena::kRavine);
}

TEST(arena_setup_enables_an_independent_bot_slot_and_character) {
    SetupInput ui;
    for (int page = 0; page < 4; ++page) ui.press(nf::key::Return);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    for (int row = 0; row < 3; ++row) ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    ui.press(nf::key::Right);
    for (int page = 0; page < 3; ++page) ui.press(nf::key::Escape);
    ui.press(nf::key::Up);
    const auto launch = ui.press(nf::key::Return);
    CHECK(launch.level == 0x07000024 && launch.rules.bot_count() == 2);
    CHECK(launch.rules.roster[nf::solo_arena::bot_participant(0)].skin == nf::solo_arena::kBondSkin);
    CHECK(launch.rules.roster[nf::solo_arena::bot_participant(3)].enabled && launch.rules.roster[nf::solo_arena::bot_participant(3)].skin == 0x50000a5);
    CHECK(launch.rules.roster[nf::solo_arena::bot_participant(3)].name_label == 0x21b);
}

TEST(arena_setup_launches_team_arena_with_both_sides) {
    using namespace nf::key;
    using namespace nf::solo_arena;
    using Page = ArenaSetup::Page;
    SetupInput ui;
    ui.press(Return);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    CHECK(ui.setup.page() == Page::Team);
    ui.press(Down);
    ui.press(Return);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    CHECK(ui.setup.page() == Page::Options);
    ui.press(Down);
    ui.press(Return);
    ui.press(Return);
    ui.press(Return);
    CHECK(ui.setup.page() == Page::BotSettings);
    ui.press(Down);
    ui.press(Right);  // The only enabled bot is now on the player's side.
    for (int page = 0; page < 3; ++page) ui.press(Escape);
    ui.press(Up);
    CHECK(ui.press(Return).level == 0 && ui.setup.page() == Page::Options);
    ui.press(Down);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    ui.press(Return);
    ui.press(Right);  // Enable a second bot.
    ui.press(Down);
    ui.press(Right);  // Put it on the opposing side.
    for (int page = 0; page < 3; ++page) ui.press(Escape);
    ui.press(Down);
    ui.press(Down);
    ui.press(Return);
    ui.press(Right);  // Friendly fire.
    ui.press(Escape);
    for (int row = 0; row < 3; ++row) ui.press(Up);
    const auto launch = ui.press(Return);
    CHECK(launch.level == 0x07000024 && launch.rules.team_game());
    CHECK(launch.rules.team_of(kDefaultHuman) == Team::Phoenix && launch.rules.team_of(kFirstBot) == Team::Phoenix);
    CHECK(launch.rules.team_of(kFirstBot + 1) == Team::MI6);
    CHECK(launch.rules.bot_count() == 2 && launch.rules.has_opponents() && launch.rules.friendly_fire);
    CHECK(launch.rules.team_id);
}

TEST(arena_setup_launches_capture_the_flag_with_team_options) {
    using namespace nf::key;
    using namespace nf::solo_arena;
    SetupInput ui;
    ui.press(Return);
    ui.press(Return);
    ui.press(Down);
    ui.press(Down);
    ui.press(Return);
    CHECK(ui.setup.page() == ArenaSetup::Page::Team);
    ui.press(Return);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    const auto launch = ui.press(Return);
    CHECK(launch.level == 0x07000024 && launch.rules.capture_the_flag());
    CHECK(launch.rules.team_of(kDefaultHuman) == Team::MI6 && launch.rules.team_of(kFirstBot) == Team::Phoenix);
}

TEST(arena_setup_turns_on_both_hill_modes_and_uses_a_hill_score_limit) {
    using namespace nf::key;
    using namespace nf::solo_arena;
    for (const bool teams : {false, true}) {
        SetupInput ui;
        ui.press(Return);
        ui.press(Return);
        for (int row = 0; row < (teams ? 4 : 3); ++row) ui.press(Down);
        ui.press(Return);
        CHECK(ui.setup.page() == (teams ? ArenaSetup::Page::Team : ArenaSetup::Page::Character));
        if (teams) ui.press(Return);
        ui.press(Return);
        ui.press(Down);
        ui.press(Return);
        const auto launch = ui.press(Return);
        CHECK(launch.level == 0x07000024 && launch.rules.hill_game());
        CHECK(launch.rules.team_game() == teams && launch.rules.score_limit == kHillScoreLimit);
    }
}

TEST(arena_setup_applies_bot_traits_to_the_selected_slot) {
    using nf::key::Down, nf::key::Escape, nf::key::Left, nf::key::Return, nf::key::Right, nf::key::Up;
    using nf::solo_arena::BotPersonality;
    SetupInput ui;
    for (int i = 0; i < 4; ++i) ui.press(Return);
    ui.press(Down);
    ui.press(Return);  // Match options
    ui.press(Down);
    ui.press(Return);  // AI bots
    ui.press(Return);  // Bot 1 character
    ui.press(Return);  // Bot 1 settings
    CHECK(ui.setup.page() == ArenaSetup::Page::BotSettings);
    for (int i = 0; i < 7; ++i) {
        ui.press(Down);
        if (i != 0) ui.press(i == 4 ? Left : Right);
    }
    for (int i = 0; i < 3; ++i) ui.press(Escape);
    ui.press(Up);
    const auto launch = ui.press(Return);
    CHECK(launch.level == 0x07000024);
    const auto& bot = launch.rules.bots[0];
    CHECK(bot.move_speed == 3);
    CHECK(bot.personality == BotPersonality::Judge);
    CHECK(bot.aggression == 3);
    CHECK(bot.accuracy == 1);
    CHECK(bot.reaction == 125);
    CHECK(bot.recovery == 125);
    CHECK(launch.rules.bots[1].personality == BotPersonality::TeamPlayer);
    CHECK(launch.rules.bots[1].move_speed == 2);
}

TEST(arena_setup_applies_duration_and_lives_to_top_agent) {
    using nf::key::Down, nf::key::Escape, nf::key::Left, nf::key::Return, nf::key::Right, nf::key::Up;
    using namespace nf::solo_arena;
    SetupInput ui;
    ui.press(Return);
    ui.press(Return);
    for (int i = 0; i < 5; ++i) ui.press(Down);
    ui.press(Return);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    ui.press(Down);
    ui.press(Down);
    ui.press(Return);
    CHECK(ui.setup.page() == ArenaSetup::Page::Rules);
    ui.press(Left);
    ui.press(Down);
    ui.press(Right);
    ui.press(Escape);
    ui.press(Up);
    ui.press(Up);
    const auto launch = ui.press(Return);
    CHECK(launch.level == 0x07000024 && launch.rules.top_agent());
    CHECK(launch.rules.lives == kTopAgentLives - 1 && launch.rules.duration_minutes == 1);
}

TEST(arena_setup_launches_uplink_with_team_options_and_a_dish_score_limit) {
    using namespace nf::key;
    using namespace nf::solo_arena;
    SetupInput ui;
    ui.press(Return);
    ui.press(Return);
    for (int i = 0; i < 6; ++i) ui.press(Down);
    ui.press(Return);
    CHECK(ui.setup.page() == ArenaSetup::Page::Team);
    ui.press(Down);
    ui.press(Return);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    const auto launch = ui.press(Return);
    CHECK(launch.level == 0x07000024 && launch.rules.uplink_game());
    CHECK(launch.rules.score_limit == kUplinkScoreLimit && launch.rules.roster[nf::solo_arena::kDefaultHuman].team == Team::Phoenix);
    CHECK(launch.rules.has_opponents());
}

TEST(arena_setup_launches_industrial_espionage_on_supported_maps) {
    using namespace nf::key;
    using namespace nf::solo_arena;
    using Page = ArenaSetup::Page;
    SetupInput ui;
    ui.press(Return);
    ui.press(Return);
    for (int i = 0; i < 7; ++i) ui.press(Down);
    ui.press(Return);
    CHECK(ui.setup.page() == Page::Team);
    ui.press(Down);
    ui.press(Return);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    const auto launch = ui.press(Return);
    CHECK(launch.level == 0x07000024 && launch.rules.espionage_game());
    CHECK(launch.rules.score_limit == 3 && launch.rules.roster[nf::solo_arena::kDefaultHuman].team == Team::Phoenix);
    CHECK(launch.rules.has_opponents());

    SetupInput ravine;
    ravine.press(Return);
    ravine.press(Down);
    ravine.press(Return);
    for (int i = 0; i < 7; ++i) ravine.press(Down);
    CHECK(ravine.press(Return).level == 0 && ravine.setup.page() == Page::Scenario);
}

TEST(arena_weapon_set_preview_confirms_or_discards_the_browsed_preset) {
    using namespace nf::key;
    using namespace nf::solo_arena;
    using Page = ArenaSetup::Page;
    SetupInput ui;
    std::vector<ArenaSetup::WeaponSet> details(3);
    details[0][0] = {L"Wolfram P2K", 0x30000f2};
    details[1][0] = {L"Wolfram PP7", 0x30000f3};
    ui.setup.open({{0x07000024, L"Skyrail", {}, 0, 0, 0, ArenaSetup::PickupCounts{5, 8, 4, 4, 2}}},
                  {{kArenaScenario, L"Arena", {}}}, {}, {{0, L"Normal", {}}, {1, L"Pistols", {}}, {kRandomPickupSet, L"Random", {}}},
                  {}, {.level = 0x07000024}, {.sets = std::move(details)});
    for (int row = 0; row < 3; ++row) ui.press(Down);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    CHECK(ui.setup.page() == Page::WeaponSets);

    const auto tokens = default_tokens();
    const Frame frame{tokens, ui.canvas, estimate_width};
    DrawList fixed_set;
    ui.setup.draw(fixed_set, frame);
    CHECK(fixed_set.find_text(L"Starting") && fixed_set.find_text(L"Wolfram P2K") && fixed_set.find_text(L"8"));
    ImageList images;
    ui.setup.images(images, frame);
    CHECK(images.size() == 1);
    if (!images.empty()) CHECK(images.front().hash == 0x30000f2 && images.front().port);

    ui.press(Left);
    DrawList random_set;
    ui.setup.draw(random_set, frame);
    CHECK(random_set.find_text(L"Five weapons are drawn when the round starts."));
    CHECK(!random_set.find_text(L"Wolfram P2K"));
    ui.press(Escape);
    CHECK(ui.setup.page() == Page::PlayerMods);
    CHECK(ui.setup.describe().ends_with("weapon_set 0 spawn_mode 2"));

    ui.press(Return);
    ui.press(Right);
    ui.press(Return);
    CHECK(ui.setup.page() == Page::PlayerMods);
    CHECK(ui.setup.describe().ends_with("weapon_set 1 spawn_mode 2"));
    ui.press(Escape);
    for (int row = 0; row < 3; ++row) ui.press(Up);
    CHECK(ui.press(Return).rules.weapon_set == 1);
}

TEST(custom_weapon_set_edits_each_slot_and_commits_the_draft_only_on_confirm) {
    using namespace nf::key;
    using namespace nf::solo_arena;
    using Page = ArenaSetup::Page;
    SetupInput ui;
    const CustomWeaponSet original{6, 28, 30, 25, 44};
    ArenaSetup::WeaponPreview preview{
        .sets = std::vector<ArenaSetup::WeaponSet>(kPickupSets + 1),
        .catalog = {{L"Frinesi Auto 12", 1, 28, true}, {L"Phoenix Ronin", 2, 82, false},
                    {L"Wolfram P2K", 3, 6, true}, {L"Winter Tactical Sniper", 4, 30, true},
                    {L"SG5 Commando", 5, 25, true}, {L"AT-420 Sentinel", 6, 44, true}},
        .saved = original,
    };
    std::vector<ArenaSetup::Entry> presets(kPickupSets + 1);
    for (int i = 0; i <= kCustomPickupSet; ++i) presets[i].id = uint32_t(i);
    ui.setup.open({{0x07000024, L"Skyrail", {}}}, {{kArenaScenario, L"Arena", {}}}, {},
                  std::move(presets), {}, {.level = 0x07000024}, std::move(preview));
    for (int row = 0; row < 3; ++row) ui.press(Down);
    ui.press(Return);
    ui.press(Down);
    ui.press(Return);
    ui.press(Left);
    ui.press(Return);
    CHECK(ui.setup.page() == Page::WeaponCatalog && ui.setup.describe().ends_with("slot 0 choices 5"));
    ui.press(Up);
    ui.press(Return);
    CHECK(ui.setup.page() == Page::WeaponSets);
    CHECK(!ui.setup.take_custom_set().has_value());
    ui.press(Escape);
    ui.press(Return);
    ui.press(Left);
    ui.press(Return);
    CHECK(ui.setup.describe().find("focus 1 ") != std::string::npos);  // P2K was restored.
    ui.press(Escape);
    ui.press(Down);
    ui.press(Return);
    CHECK(ui.setup.describe().ends_with("slot 1 choices 6"));
    ui.press(Down);
    ui.press(Return);
    ui.press(Down);
    ui.press(Down);
    ui.press(Down);
    ui.press(Down);
    ui.press(Return);
    const auto saved = ui.setup.take_custom_set();
    const CustomWeaponSet expected{6, 82, 30, 25, 44};
    CHECK(saved == expected && ui.setup.page() == Page::PlayerMods);
    ui.press(Escape);
    for (int row = 0; row < 3; ++row) ui.press(Up);
    const auto launch = ui.press(Return);
    CHECK(launch.level == 0x07000024 && launch.rules.weapon_set == kCustomPickupSet);
    CHECK(launch.rules.custom_weapons == expected);
}

TEST(quick_game_starts_timed_arena_with_three_bots_on_a_supported_map) {
    using namespace nf::key;
    using namespace nf::solo_arena;
    SetupInput ui;
    ui.press(Return);
    ui.press(Down);  // Quick Game picks a bot-enabled arena even after Ravine was highlighted.
    ui.press(Return);
    ui.press(Up);
    const auto launch = ui.press(Return);
    CHECK(launch.level == 0x07000024 && launch.rules.scenario == kArenaScenario);
    CHECK(launch.rules.duration_minutes == 10 && launch.rules.score_limit == 10 && launch.rules.bot_count() == 3);
}
