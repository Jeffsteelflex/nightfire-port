#include "test_framework.h"

#include "platform/keys.h"
#include "ui/arena_picker.h"

using namespace nf::ui;

TEST(arena_picker_uses_a_new_press_to_select_an_arena) {
    ArenaPicker picker;
    picker.open({{0x07000024, L"First"}, {0x07000027, L"Second"}});
    bool keys[256]{};
    UiInput in;
    in.keys = keys;
    const Canvas cv = make_canvas(1280, 720);
    const Tokens& tk = default_tokens();
    keys[nf::key::Return] = true;
    CHECK(picker.frame(0.016f, in, cv, tk) == 0);
    keys[nf::key::Return] = false;
    picker.frame(0.016f, in, cv, tk);
    keys[nf::key::Down] = true;
    picker.frame(0.016f, in, cv, tk);
    keys[nf::key::Return] = true;
    CHECK(picker.frame(0.016f, in, cv, tk) == 0x07000027);
    CHECK(!picker.active());
}

TEST(arena_picker_back_does_not_select_a_level) {
    ArenaPicker picker;
    picker.open({{0x07000024, L"First"}});
    bool keys[256]{};
    UiInput in;
    in.keys = keys;
    const Canvas cv = make_canvas(1280, 720);
    const Tokens& tk = default_tokens();
    picker.frame(0.016f, in, cv, tk);
    keys[nf::key::Escape] = true;
    CHECK(picker.frame(0.016f, in, cv, tk) == 0);
    CHECK(!picker.active());
}
