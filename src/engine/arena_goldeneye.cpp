#include "engine/arena_goldeneye.h"

#include <array>
#include <cstdio>

#include "engine/arena_objective.h"
#include "engine/hashtable.h"
#include "engine/object.h"
#include "engine/pc_text.h"
#include "engine/script.h"
#include "engine/solo_arena.h"
#include "engine/sound.h"
#include "engine/text.h"
#include "engine/txt.h"
#include "engine/vecmath.h"
#include "engine/view.h"

namespace nf::solo_arena::goldeneye {
namespace {

constexpr uint32_t kFirstKeyMarker = 6;
constexpr uint32_t kHidden = 0x10;
constexpr uint32_t kNoCollision = 0x20;
struct Location {
    MATRIX transform{};
    celglist_tag* model = nullptr;
};

struct Key {
    std::array<Location, 8> locations{};
    unsigned count = 0;
    obj_tag* object = nullptr;
    int holder = kNoAgent;
};

std::array<Key, 2> keys;
int strike_target;
Team strike_team;
float strike_ticks;
obj_tag* strike_effect;

void notice(PcText label, uint32_t sound, const char* name = nullptr) {
    if (char* message = Txt_GetStringFromHeap(0)) {
        if (name != nullptr) std::snprintf(message, kStringHeapSize, PcText_Get(label), name);
        else std::snprintf(message, kStringHeapSize, "%s", PcText_Get(label));
        Text_AddMsg(int8_t(local_human()), 0, 1, message, 0, 180);
    }
    Sound_Play(sound, 100.0f, 0, 0);
}

void respawn_key(Key& key) {
    if (key.count == 0) return;
    Location& location = key.locations[Rand_Rand(key.count)];
    key.holder = kNoAgent;
    if (key.object == nullptr) {
        key.object = Control_CreateObjEx(0, nullptr, nullptr, &location.transform, location.model, nullptr, 1, 4,
                                        1.0f, kNoCollision, 0xff, 0xff, 0xff);
        if (key.object == nullptr) return;
    } else {
        Control_SetGList(key.object, location.model);
        objective::move(key.object, location.transform);
    }
    key.object->flags = (key.object->flags & ~kHidden) | kNoCollision;
    View_SetDrawInAllViews(key.object);
}

void begin_strike(Team team, int target) {
    obj_tag* agent = live_agent(target);
    _VECTOR position = agent->pos;
    position.y -= 1.0f;
    if (hashtable_getitem(0x600003e) != nullptr) {
        strike_effect = SP_Create(&position, nullptr, 0x600003e, 0, 1, 1, nullptr, nullptr, nullptr, 0);
    }
    strike_team = team;
    strike_target = target;
    strike_ticks = 150.0f;
    for (Key& key : keys) key.object->flags |= kHidden;
    notice(PcText::ArenaGoldenStrike, 0x14a, team_name(team));
}

}  // namespace

void reset() {
    keys = {};
    strike_target = kNoAgent;
    strike_team = Team::None;
    strike_ticks = 0.0f;
    strike_effect = nullptr;
}

void register_key(uint32_t kind, _VECTOR* pos, _VECTOR* rot, celglist_tag* model) {
    if (kind < kFirstKeyMarker || kind - kFirstKeyMarker >= keys.size() || model == nullptr) return;
    auto& key = keys[kind - kFirstKeyMarker];
    if (key.count >= key.locations.size()) return;
    auto& location = key.locations[key.count++];
    RotMatrix(rot, &location.transform);
    Mat_SetTrans(pos, &location.transform);
    location.model = model;
}

void start() {
    for (Key& key : keys) respawn_key(key);
}

void update(Round& match, float ticks) {
    if (match.finished() || keys[0].object == nullptr || keys[1].object == nullptr) return;
    if (strike_target != kNoAgent) {
        strike_ticks -= ticks;
        if (strike_effect != nullptr) {
            if (const obj_tag* agent = live_agent(strike_target)) {
                _VECTOR position = agent->pos;
                position.y -= 1.0f;
                SP_SetPos(strike_effect, &position);
            }
            if (SP_GetState(strike_effect) == 2) strike_ticks = 0.0f;
        }
        if (strike_ticks > 0.0f) return;
        kill_agent(strike_target, keys[0].holder);
        match.score_strike(strike_team, {keys[0].holder, keys[1].holder});
        strike_target = kNoAgent;
        strike_team = Team::None;
        if (strike_effect != nullptr) SP_Delete(strike_effect);
        strike_effect = nullptr;
        for (Key& key : keys) respawn_key(key);
        return;
    }

    for (Key& key : keys) {
        if (key.holder != kNoAgent) {
            if (obj_tag* agent = live_agent(key.holder)) objective::carry(key.object, agent, key.holder);
            else respawn_key(key);
            continue;
        }
        for (int slot = 0; slot < kAgentCount; ++slot) {
            obj_tag* agent = live_agent(slot);
            if (!objective::touches(agent, key.object, 1.15f, 1.75f)) continue;
            key.holder = slot;
            objective::carry(key.object, agent, slot);
            notice(PcText::ArenaGoldenKeyTaken, 0x14c, agent_name(slot));
            break;
        }
    }
    if (keys[0].holder == kNoAgent || keys[1].holder == kNoAgent) return;
    const Team team = match.teams[keys[0].holder];
    if (match.teams[keys[1].holder] != team) return;
    std::array<int, kAgentCount> targets{};
    unsigned count = 0;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if (match.teams[slot] == opposing_team(team) && live_agent(slot) != nullptr) targets[count++] = slot;
    }
    if (count != 0) begin_strike(team, targets[Rand_Rand(count)]);
}

void on_death(int slot) {
    if (strike_target != kNoAgent) return;
    for (Key& key : keys) {
        if (key.holder != slot) continue;
        respawn_key(key);
        notice(PcText::ArenaGoldenKeyReturned, 0x14f);
    }
}

const obj_tag* key_object(int half) { return strike_target == kNoAgent ? keys[half].object : nullptr; }
int carrier(int half) { return keys[half].holder; }
bool team_holds(Team team, int half) {
    return keys[half].holder != kNoAgent && round().teams[keys[half].holder] == team;
}

obj_tag* bot_goal(int slot, bool fighting) {
    if (fighting || strike_target != kNoAgent) return nullptr;
    const obj_tag* bot = live_agent(slot);
    if (bot == nullptr) return nullptr;
    obj_tag* closest = nullptr;
    for (const Key& key : keys) {
        if (key.holder != kNoAgent || key.object == nullptr) continue;
        if (closest == nullptr || Vec_SqDist3D(&bot->pos, &key.object->pos) < Vec_SqDist3D(&bot->pos, &closest->pos)) {
            closest = key.object;
        }
    }
    return closest;
}

}  // namespace nf::solo_arena::goldeneye
