#include "engine/arena_assault.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "engine/arena_objective.h"
#include "engine/bullet.h"
#include "engine/collide.h"
#include "engine/explode.h"
#include "engine/hashtable.h"
#include "engine/object.h"
#include "engine/pc_text.h"
#include "engine/player_weapon.h"
#include "engine/script.h"
#include "engine/solo_arena.h"
#include "engine/sound.h"
#include "engine/text.h"
#include "engine/txt.h"
#include "engine/vecmath.h"

namespace nf::solo_arena::assault {
namespace {

constexpr float kTargetHealth = 2000.0f;
constexpr float kPlantRadius = 5.0f;
constexpr float kChargeTicks = 90.0f;
constexpr uint8_t kTargetType = 0x35;
constexpr uint32_t kHidden = 0x10;
constexpr uint32_t kNoCollision = 0x20;
obj_tag* dish;
obj_tag* dish_visual;
uint32_t dish_script;
obj_tag* charge;
float health;
float charge_ticks;
int planter;
int last_attacker;

void notice(PcText label, const char* name = nullptr) {
    char* message = Txt_GetStringFromHeap(0);
    if (message == nullptr) return;
    if (name == nullptr) std::snprintf(message, kStringHeapSize, "%s", PcText_Get(label));
    else std::snprintf(message, kStringHeapSize, PcText_Get(label), name);
    Text_AddMsg(int8_t(local_human()), 0, 1, message, 0, 180);
}

bool show_dish_visual(bool show) {
    if (dish_visual == nullptr) return false;
    SP_HideObj(dish_visual, !show);
    auto* script = static_cast<SCRIPTINFO*>(SP_getScriptInfo(dish_visual));
    if (script == nullptr) return false;
    bool has_mesh = false;
    for (uint16_t i = 0; i < script->stream_count; ++i) {
        obj_tag* part = Script_GetObj(script, i);
        if (part == nullptr || part->glist == nullptr) continue;
        part->flags |= kNoCollision;
        has_mesh = true;
    }
    return has_mesh;
}

void clear_charge() {
    if (charge != nullptr) charge->life |= 1;
    charge = nullptr;
    charge_ticks = 0.0f;
    planter = kNoAgent;
}

}  // namespace

void reset() {
    dish = nullptr;
    dish_visual = nullptr;
    dish_script = 0;
    charge = nullptr;
    health = kTargetHealth;
    charge_ticks = 0.0f;
    planter = last_attacker = kNoAgent;
}

void register_target(uint32_t kind, uint32_t script, _VECTOR* pos, _VECTOR* rot, celglist_tag* model) {
    const uint32_t wanted = rules().scenario == kDemolitionScenario ? 3 : 8;
    if (kind != wanted || dish != nullptr || model == nullptr) return;
    dish = Control_CreateObjEx(0, pos, rot, nullptr, model, nullptr, 1, 4, 1.0f, 0, 0xff, 0xff, 0xff);
    if (dish != nullptr) {
        dish_script = script;
        dish->type = kTargetType;
        dish->flags &= ~(kHidden | kNoCollision);
    }
}

void start_round() {
    if (dish == nullptr) return;
    clear_charge();
    health = kTargetHealth;
    last_attacker = kNoAgent;
    if (dish_visual == nullptr && dish_script != 0) {
        dish_visual = SP_Create(&dish->pos, &dish->rot, dish_script, 0, 2, 0, dish, nullptr, nullptr, 0);
    }
    dish->flags &= ~(kHidden | kNoCollision);
    if (show_dish_visual(true)) dish->flags |= kHidden;
    notice(rules().team_of(local_human()) == rules().defenders() ? PcText::ArenaAssaultDefend : PcText::ArenaAssaultAttack);
}

obj_tag* target() { return dish; }

int target_percent() {
    return health > 0.0f ? std::max(1, int(100.0f * health / kTargetHealth)) : 0;
}

void apply_damage(obj_tag* object, float amount, const obj_tag* attacker) {
    if (object != dish || health <= 0.0f || amount <= 0.0f || round().finished() || round().between_assault_rounds()) return;
    const int slot = agent_slot(attacker);
    if (slot == kNoAgent || round().teams[slot] == round().defenders()) return;
    health = std::max(0.0f, health - amount);
    last_attacker = slot;
}

void bullet_hits(obj_tag* object) {
    for (const HITDATA_tag* hit = object->hits; hit != nullptr; hit = hit->next) {
        if (hit->obj == nullptr || hit->obj->type != 5) continue;
        float amount;
        std::memcpy(&amount, &hit->unknown_08, sizeof(amount));
        apply_damage(object, amount, bullet_of(hit->obj)->from);
    }
}

obj_tag* bot_goal(int slot, bool fighting) {
    const Round& match = round();
    if (dish == nullptr || match.between_assault_rounds() || health <= 0.0f) return nullptr;
    if (match.teams[slot] == match.defenders()) return fighting ? nullptr : dish;
    return charge_ticks > 0.0f ? nullptr : dish;
}

void update(Round& match, float ticks) {
    if (dish == nullptr || match.finished() || match.between_assault_rounds()) return;
    const Team attackers = opposing_team(match.defenders());
    if (charge_ticks > 0.0f) {
        charge_ticks -= ticks;
        if (charge_ticks <= 0.0f) {
            health = 0.0f;
            last_attacker = planter;
            clear_charge();
        }
    }
    if (health <= 0.0f) {
        match.resolve_assault(attackers, last_attacker);
        notice(PcText::ArenaTargetDestroyed, team_name(attackers));
        _VECTOR center = dish->sphere;
        Explode_Create(dish, &center, &CONSTANT_UP1, 5.0f, 5.0f, 0x600004f, 500.0f, 255, 255, 100, nullptr, 0);
        show_dish_visual(false);
        dish->flags |= kHidden | kNoCollision;
        return;
    }
    if (charge_ticks > 0.0f) return;
    for (int slot = kFirstBot; slot < kAgentCount; ++slot) {
        obj_tag* bot = live_agent(slot);
        if (match.teams[slot] != attackers || !objective::touches(bot, dish, kPlantRadius, 2.5f)) continue;
        planter = slot;
        charge_ticks = kChargeTicks;
        _VECTOR position = dish->pos;
        position.y += 0.3f;
        auto* model = hashtable_hashcode_to_celglist(weapon_def(0x3b)->pickup_model);
        if (model != nullptr) {
            charge = Control_CreateObjEx(0, &position, nullptr, nullptr, model, nullptr, 1, 4, 1.0f,
                                         kNoCollision, 0xff, 0xff, 0xff);
        }
        Sound_Play(0x14c, 100.0f, 0, 0);
        break;
    }
}

}  // namespace nf::solo_arena::assault
