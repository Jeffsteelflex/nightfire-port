#include "engine/arena_uplink.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <utility>

#include "engine/collide.h"
#include "engine/drone.h"
#include "engine/gameflow.h"
#include "engine/gamestate.h"
#include "engine/object.h"
#include "engine/pc_text.h"
#include "engine/solo_arena.h"
#include "engine/sound.h"
#include "engine/text.h"
#include "engine/txt.h"
#include "engine/vecmath.h"

namespace nf::solo_arena::uplink {
namespace {

struct Dish {
    obj_tag* object = nullptr;
    Team team = Team::None;
    int captured_by = kNoAgent;
};

struct BotGoal {
    int dish = -1;
    std::array<uint32_t, kUplinkDishCount> retry_after{};
};

std::array<Dish, kUplinkDishCount> dishes;
std::array<BotGoal, kMaxBots> goals;
int dish_count;

float touch_distance(obj_tag* agent, const obj_tag* dish) {
    _VECTOR feet{};
    NDrone2_FeetPos(agent, &feet);
    const float distance = Vec_SqDist2D(&feet, &dish->pos);
    constexpr float no_touch = std::numeric_limits<float>::infinity();
    constexpr float touch_height = 1.75f;
    if (distance > kTouchRadius * kTouchRadius || std::fabs(feet.y - dish->pos.y) > touch_height) return no_touch;
    _VECTOR center = dish->pos;
    center.y += 0.4f;
    feet.y += 0.4f;
    return Collide_LineOfSight(&feet, &center, agent->cel, agent, dish, 9) ? distance : no_touch;
}

int touching_agent(const Round& match, const Dish& dish) {
    int closest = kNoAgent;
    float distance = std::numeric_limits<float>::infinity();
    for (int slot = 0; slot < kAgentCount; ++slot) {
        obj_tag* agent = live_agent(slot);
        if (agent == nullptr) continue;
        const float touch = touch_distance(agent, dish.object);
        if (!std::isfinite(touch)) continue;
        // A team can hold a dish by staying in contact while an opponent tries to claim it.
        if (match.teams[slot] == dish.team) return kNoAgent;
        if (touch < distance) {
            closest = slot;
            distance = touch;
        }
    }
    return closest;
}

void claim(Dish& dish, int index, Team team, int slot) {
    const bool first_capture = dish.team == Team::None;
    dish.team = team;
    dish.captured_by = slot;
    const uint32_t tint = colour(team);
    dish.object->unknown_103[0] = uint8_t(tint >> 24);
    dish.object->unknown_103[1] = uint8_t(tint >> 16);
    dish.object->unknown_103[2] = uint8_t(tint >> 8);
    if (char* message = Txt_GetStringFromHeap(0)) {
        std::snprintf(message, kStringHeapSize, PcText_Get(PcText::ArenaUplinkCaptured), team_name(team), index + 1);
        Text_AddMsg(kHuman, 0, 1, message, 0, 180);
    }
    Sound_Play(first_capture ? 0x14c : 0x14f, 100.0f, 0, 0);
}

}  // namespace

void reset() {
    dishes = {};
    goals = {};
    dish_count = 0;
}

void register_dish(_VECTOR* pos, _VECTOR* rot, celglist_tag* model) {
    if (model == nullptr || dish_count == kUplinkDishCount) return;
    // Keep the dish model's collision flags. Contact is detected at its base.
    obj_tag* object = Control_CreateObjEx(0, pos, rot, nullptr, model, nullptr, 1, 4, 1.0f, 0, 0x7f, 0x7f, 0x7f);
    if (object == nullptr) return;
    // Placements hide the base mesh when they use a separate presentation object.
    // Use the available mesh directly so the dish can be seen and tinted in the arena.
    object->flags &= ~0x10u;
    dishes[dish_count++].object = object;
}

const obj_tag* dish_object(int index) {
    return unsigned(index) < unsigned(dish_count) ? dishes[index].object : nullptr;
}

Team owner(int index) { return dish_object(index) != nullptr ? dishes[index].team : Team::None; }

uint32_t colour(Team team) {
    switch (team) {
        case Team::Phoenix: return 0xd22d35ffu;
        case Team::MI6: return 0x2d61d2ffu;
        case Team::None: return 0x7f7f7fffu;
    }
    return 0x7f7f7fffu;
}

void update(Round& match, float ticks) {
    if (!match.uplink_game() || match.finished()) return;
    std::array<int, kUplinkDishCount> holders;
    holders.fill(kNoAgent);
    for (int index = 0; index < dish_count; ++index) {
        Dish& dish = dishes[index];
        const int slot = touching_agent(match, dish);
        if (slot != kNoAgent) claim(dish, index, match.teams[slot], slot);
        holders[index] = dish.captured_by;
    }
    match.add_uplink_time(holders, ticks);
}

bool can_touch_dish(obj_tag* agent, const obj_tag* dish) {
    return std::isfinite(touch_distance(agent, dish));
}

obj_tag* bot_goal(int slot, bool defend) {
    const obj_tag* agent = live_agent(slot);
    if (agent == nullptr || slot < kFirstBot) return nullptr;
    const Team team = round().teams[slot];
    BotGoal& goal = goals[slot - kFirstBot];
    const auto now = GameState.frame;
    const auto preferred = [&](const Dish& dish) { return (dish.team == team) == defend; };
    int best = -1;
    std::pair best_rank{2, std::numeric_limits<float>::infinity()};
    for (int index = 0; index < dish_count; ++index) {
        if (now < goal.retry_after[index]) continue;
        const Dish& dish = dishes[index];
        float cost = Vec_Dist3D(&agent->pos, &dish.object->pos);
        for (int ally = kFirstBot; ally < kAgentCount; ++ally) {
            if (ally == slot || round().teams[ally] != team || live_agent(ally) == nullptr) continue;
            if (goals[ally - kFirstBot].dish == index) cost += 14.0f;
        }
        if (index == goal.dish) cost *= 0.7f;
        const std::pair rank{preferred(dish) ? 0 : 1, cost};
        if (rank >= best_rank) continue;
        best = index;
        best_rank = rank;
    }
    goal.dish = best;
    return best >= 0 ? dishes[best].object : nullptr;
}

void bot_route_failed(int slot, const obj_tag* target) {
    BotGoal& goal = goals[slot - kFirstBot];
    if (goal.dish < 0 || dishes[goal.dish].object != target) return;
    goal.retry_after[goal.dish] = GameState.frame + uint32_t(14.0f * FRAME_RATE);
    goal.dish = -1;
}

}  // namespace nf::solo_arena::uplink
