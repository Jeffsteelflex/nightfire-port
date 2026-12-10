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
                   {{0, L"Quick Game", {}}, {1, L"Arena", {}}, {0x20000002, L"Team Arena", {}}},
                   {{0, L"Bond", {}}, {1, L"Alura", {}}},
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
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Scenario);
    ui.press(nf::key::Up);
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
    ui.press(nf::key::Escape);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Environment);
    ui.press(nf::key::Right);
    CHECK(ui.setup.describe().ends_with("spawn_mode 0"));
    ui.press(nf::key::Right);
    ui.press(nf::key::Escape);
    for (int row = 0; row < 4; ++row) ui.press(nf::key::Up);
    const auto launch = ui.press(nf::key::Return);
    CHECK(launch.level == 0x07000024 && launch.rules.bot && launch.rules.bot_health == 75);
    CHECK(launch.rules.score_limit == 5 && launch.rules.player_health == 125);
    CHECK(launch.rules.weapon_set == 1 && launch.rules.spawn_mode == nf::solo_arena::SpawnMode::Far);
    CHECK(!ui.setup.active());
}

TEST(arena_setup_ravine_and_back_keep_the_expected_flow) {
    using Page = ArenaSetup::Page;
    SetupInput ui;
    ui.press(nf::key::Return);
    ui.press(nf::key::Down);
    ui.press(nf::key::Return);
    CHECK(ui.setup.page() == Page::Scenario);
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
