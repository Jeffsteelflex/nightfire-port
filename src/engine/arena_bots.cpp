#include "engine/arena_bots.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

#include "engine/anim.h"
#include "engine/arena_flags.h"
#include "engine/arena_assault.h"
#include "engine/arena_espionage.h"
#include "engine/arena_goldeneye.h"
#include "engine/arena_hill.h"
#include "engine/arena_uplink.h"
#include "engine/drone.h"
#include "engine/gameflow.h"
#include "engine/gamestate.h"
#include "engine/object.h"
#include "engine/pickup.h"
#include "engine/player.h"
#include "engine/player_weapon.h"
#include "engine/solo_arena.h"
#include "engine/vecmath.h"

namespace nf::solo_arena::bots {

bool can_use_weapon(int weapon) {
    if (weapon <= 1 || weapon >= kWeaponSlots) return false;
    const auto& def = *weapon_def(weapon);
    // Weapons requiring manual deployment or remote control use different action paths.
    return def.id == weapon && def.bullets != 0 && def.clip > 0 && def.ammo_type > 0 &&
           def.ammo_type < kAmmoTypes && def.range > 0.0f && def.damage > 0.0f;
}

namespace {

constexpr int kFallbackPistol = 2;
constexpr float kMaxArmour = 50.0f;

struct BotState {
    std::array<bool, kWeaponSlots> owned{};
    std::array<int16_t, kWeaponSlots> magazine{};
    std::array<int16_t, kAmmoTypes> reserve{};
    float armour = 0.0f;
    int last_killer = kNoAgent;
    int weapon = 0;
    uint32_t ready_at = 0;
    uint32_t stunned_until = 0;
    obj_tag* pickup = nullptr;
    obj_tag* rejected_pickup = nullptr;
    uint32_t reconsider_at = 0;
    uint32_t pickup_deadline = 0;
};

std::array<BotState, kMaxBots> states;

BotState& state(int slot) { return states[slot - kFirstBot]; }
const BotSettings& settings(int slot) { return rules().bots[slot - kFirstBot]; }
int level(int value) { return std::clamp(value, 0, 4); }
uint32_t frames(float seconds) { return uint32_t(seconds * FRAME_RATE + 0.5f); }

int weapon_class(int item) {
    return item > 0 && item < kWeaponSlots ? weapon_def(item)->klass : 0;
}

uint16_t animation_class(const Drone_tag* drone, int weapon) {
    if (weapon == 1) return 0xc;
    if (weapon < 0x12 || (weapon >= 0x3b && weapon <= 0x42)) return drone->klass == 0xc ? 8 : 4;
    if (weapon <= 0x15 || weapon >= 0x2e) return 6;
    if (weapon <= 0x1b) return 5;
    if (weapon == 0x1e || weapon == 0x24) return 0x13;
    return 9;
}

int shot_cost(const weapon_definition_tag& weapon) { return std::max(1, int(weapon.rounds_per_shot)); }

int ammo_room(const BotState& bot, const weapon_definition_tag& def) {
    return std::max(0, int(ammo_max(def.ammo_type)) - bot.reserve[def.ammo_type]);
}

void load_magazine(BotState& bot, int weapon) {
    const auto& def = *weapon_def(weapon);
    auto& reserve = bot.reserve[def.ammo_type];
    const int load = std::min(int(reserve), int(def.clip) - bot.magazine[weapon]);
    reserve -= load;
    bot.magazine[weapon] += load;
}

void switch_weapon(Drone_tag* drone, BotState& bot, int weapon) {
    auto* animation = anim_of(drone->obj);
    if (animation == nullptr) return;
    bot.weapon = weapon;
    animation->weapon = int8_t(weapon);
    drone->subclass = animation_class(drone, weapon);
    drone->clip = bot.magazine[weapon];
    drone->clip_size = uint16_t(weapon_def(weapon)->clip);
    drone->firing = 0;
    drone->burst = 0;
    drone->burst_over = 0;
    bot.ready_at = GameState.frame + frames(0.35f);
    drone->next_shot = bot.ready_at;
}

float weapon_value(const weapon_definition_tag& def, float distance) {
    if (distance > def.range || (def.blast_radius > 0.0f && distance < 1.5f * def.blast_radius)) return 0.0f;
    const float delay = float(uint16_t(def.fire_delay));
    const float power = std::min(def.damage * def.bullets, 150.0f);
    const float spread = 1.0f + std::max(0.0f, def.spread) * distance * 0.0015f;
    const float reach = std::clamp(def.range / (40.0f + 5.0f * distance), 0.65f, 1.45f);
    const float close_range = def.bullets > 1 && distance < 8.0f ? 2.0f : 1.0f;
    return power * reach * close_range / ((8.0f + delay) * spread);
}

bool fighting(const Drone_tag* drone, float distance) {
    return drone->opponent != nullptr && drone->opp_dist < distance && drone->seen_ticks > 0 && drone->lost_ticks < 15;
}

obj_tag* teammate(const Drone_tag* drone, int slot) {
    if (!round().team_game()) return nullptr;
    const Team team = round().teams[slot];
    const int carrier = rules().capture_the_flag() ? ctf::flag_carrier(opposing_team(team)) : kNoAgent;
    if (carrier != slot && carrier != kNoAgent) return live_agent(carrier);
    obj_tag* closest = nullptr;
    float distance = std::numeric_limits<float>::infinity();
    for (int other = 0; other < kAgentCount; ++other) {
        if (other == slot || round().teams[other] != team) continue;
        obj_tag* agent = live_agent(other);
        if (agent == nullptr) continue;
        const float candidate = Vec_SqDist3D(&agent->pos, &drone->obj->pos);
        if (candidate >= distance) continue;
        closest = agent;
        distance = candidate;
    }
    return closest;
}

float health(obj_tag* agent) {
    return agent->type == 3 ? bloke_of(agent)->health : static_cast<const Drone_tag*>(agent->data.get())->health;
}

bool visible_pickup(obj_tag* obj) {
    return obj->type == kPickupObjectType && (obj->life & 1) == 0 &&
           pickup_of(obj)->state == kPickupResting;
}

}  // namespace

void reset() { states = {}; }

void spawn(Drone_tag* drone, int slot) {
    BotState& bot = state(slot);
    const int killer = bot.last_killer;
    bot = {};
    bot.last_killer = killer;
    int weapon = weapon_class(Pickup_WeaponForSet(rules().weapon_set, 0));
    if (!can_use_weapon(weapon)) {
        for (int index = 1; index < kPickupSlotsPerSet && !can_use_weapon(weapon); ++index) {
            weapon = weapon_class(Pickup_WeaponForSet(rules().weapon_set, index));
        }
    }
    if (!can_use_weapon(weapon)) weapon = kFallbackPistol;
    const auto& def = *weapon_def(weapon);
    bot.owned[weapon] = true;
    bot.magazine[weapon] = def.clip;
    bot.reserve[def.ammo_type] = int16_t(std::min(int(def.clip), int(ammo_max(def.ammo_type))));
    switch_weapon(drone, bot, weapon);
    drone->stats[1] = uint8_t(level(settings(slot).aggression));
}

void record_death(int slot, int killer) {
    if (slot >= kFirstBot && killer != kNoAgent && round().opponents(slot, killer)) state(slot).last_killer = killer;
}

obj_tag* choose_opponent(Drone_tag* drone, int slot) {
    if (round().assassination_game()) {
        const int role = slot == round().assassin ? round().target : round().assassin;
        if (role != slot) {
            if (obj_tag* opponent = live_agent(role)) return opponent;
        }
    }
    if (round().goldeneye_game()) {
        for (int half = 0; half < 2; ++half) {
            const int holder = goldeneye::carrier(half);
            if (round().opponents(slot, holder)) {
                if (obj_tag* carrier = live_agent(holder)) return carrier;
            }
        }
    }
    const auto personality = settings(slot).personality;
    const obj_tag* guard = personality == BotPersonality::Guardian ? teammate(drone, slot) : nullptr;
    const int disc_carrier = rules().espionage_game() ? espionage::carrier() : kNoAgent;
    if (round().opponents(slot, disc_carrier)) {
        if (obj_tag* carrier = live_agent(disc_carrier)) return carrier;
    }
    obj_tag* best = nullptr;
    float best_priority = -std::numeric_limits<float>::infinity();
    float best_cost = std::numeric_limits<float>::infinity();
    for (int other = 0; other < kAgentCount; ++other) {
        if (!round().opponents(slot, other)) continue;
        obj_tag* agent = live_agent(other);
        if (agent == nullptr) continue;
        float cost = 4.0f + Vec_SqDist3D(&agent->pos, &drone->obj->pos);
        float priority = 0.0f;
        switch (personality) {
            case BotPersonality::Guardian:
                if (guard != nullptr) cost += 2.0f * Vec_SqDist3D(&agent->pos, &guard->pos);
                break;
            case BotPersonality::Judge:
                priority = float((round().hill_game() || round().uplink_game()) ? round().standing_score(other)
                                                                                 : round().score[other]);
                break;
            case BotPersonality::Vengeful:
                priority = other == state(slot).last_killer ? 1.0f : 0.0f;
                break;
            case BotPersonality::Assassin:
                priority = -health(agent);
                break;
            default: break;
        }
        if (agent == drone->opponent && drone->lost_ticks < 15) cost *= 0.8f;
        if (priority < best_priority || (priority == best_priority && cost >= best_cost)) continue;
        best = agent;
        best_priority = priority;
        best_cost = cost;
    }
    return best;
}

obj_tag* objective(Drone_tag* drone, int slot) {
    const auto& config = settings(slot);
    const bool busy = fighting(drone, 7.0f + level(config.aggression));
    const bool berserker = config.personality == BotPersonality::Berserker;
    if (rules().assault_game()) return assault::bot_goal(slot, busy);
    if (rules().goldeneye_game()) return goldeneye::bot_goal(slot, busy);
    if (rules().espionage_game()) return espionage::bot_goal(slot, busy || berserker);
    if (rules().uplink_game()) {
        return busy || berserker ? nullptr : uplink::bot_goal(slot, config.personality == BotPersonality::Guardian);
    }
    if (rules().capture_the_flag() && ctf::flag_carrier(opposing_team(round().teams[slot])) == slot) {
        return ctf::bot_goal(slot, true);
    }
    if (config.personality == BotPersonality::Guardian && !busy) {
        obj_tag* ally = teammate(drone, slot);
        if (ally != nullptr && Vec_SqDist3D(&drone->obj->pos, &ally->pos) > 36.0f) return ally;
    }
    if (rules().capture_the_flag()) return ctf::bot_goal(slot, busy || berserker);
    if (rules().hill_game() && !berserker) return hill::bot_goal(busy);
    return nullptr;
}

bool wants_pickup(int slot, const PICKUPINFO& pickup) {
    const BotState& bot = state(slot);
    if (pickup.kind == kPickupArmour) return bot.armour < kMaxArmour;
    if (pickup.kind != kPickupWeapon && pickup.kind != kPickupAmmo) return false;
    const int weapon = weapon_class(pickup.item);
    if (!can_use_weapon(weapon) || pickup.count == 0) return false;
    const auto& def = *weapon_def(weapon);
    return (pickup.kind == kPickupWeapon && !bot.owned[weapon]) ||
           (bot.owned[weapon] && ammo_room(bot, def) > 0);
}

bool take_pickup(obj_tag* agent, const PICKUPINFO& pickup) {
    const int slot = agent_slot(agent);
    if (slot < kFirstBot || finished() || !wants_pickup(slot, pickup)) return false;
    BotState& bot = state(slot);
    if (pickup.kind == kPickupArmour) {
        bot.armour = kMaxArmour;
        return true;
    }
    const int weapon = weapon_class(pickup.item);
    const auto& def = *weapon_def(weapon);
    int rounds = pickup.count;
    if (!bot.owned[weapon]) {
        bot.owned[weapon] = true;
        bot.magazine[weapon] = int16_t(std::min(rounds, int(def.clip)));
        rounds -= bot.magazine[weapon];
    }
    bot.reserve[def.ammo_type] += std::min(rounds, ammo_room(bot, def));
    return true;
}

void grant_set_weapon(int slot, int set) {
    if (slot < kFirstBot || slot >= kAgentCount) return;
    auto* agent = live_agent(slot);
    if (agent == nullptr) return;
    for (int index = 1; index < kPickupSlotsPerSet; ++index) {
        const int16_t item = Pickup_WeaponForSet(set, index);
        const int weapon = weapon_class(item);
        if (!can_use_weapon(weapon) || state(slot).owned[weapon]) continue;
        PICKUPINFO reward{};
        reward.kind = kPickupWeapon;
        reward.item = uint16_t(item);
        reward.count = 999;
        if (take_pickup(agent, reward)) return;
    }
}

obj_tag* pickup_goal(Drone_tag* drone, int slot, bool has_objective) {
    BotState& bot = state(slot);
    const auto personality = settings(slot).personality;
    const bool unarmed = bot.weapon == 1;
    if ((rules().capture_the_flag() && ctf::flag_carrier(opposing_team(round().teams[slot])) == slot) ||
        (rules().espionage_game() && espionage::carrier() == slot)) return nullptr;
    const bool greedy = personality == BotPersonality::Greedy;
    const bool collector = personality == BotPersonality::Collector;
    if (!unarmed && (personality == BotPersonality::Berserker || (has_objective && !collector && !greedy))) return nullptr;
    if (!unarmed && fighting(drone, greedy ? 3.0f : 9.0f)) return nullptr;
    const uint32_t now = GameState.frame;
    if (bot.pickup != nullptr && now >= bot.pickup_deadline) abandon_pickup(slot);
    if (bot.pickup != nullptr && visible_pickup(bot.pickup) && wants_pickup(slot, *pickup_of(bot.pickup))) return bot.pickup;
    bot.pickup = nullptr;
    if (now < bot.reconsider_at) return nullptr;
    bot.reconsider_at = now + frames(0.5f);
    float cost = greedy || unarmed ? 1600.0f : (collector ? 576.0f : 144.0f);
    for (obj_tag* item = control_first_object(); item != nullptr; item = item->next) {
        if (item == bot.rejected_pickup || !visible_pickup(item) || !wants_pickup(slot, *pickup_of(item))) continue;
        const auto& pickup = *pickup_of(item);
        if (!collector && !greedy && !unarmed) {
            if (pickup.kind == kPickupArmour) {
                if (bot.armour >= 25.0f) continue;
            } else {
                const int weapon = weapon_class(pickup.item);
                const auto& def = *weapon_def(weapon);
                if (bot.owned[weapon] && bot.reserve[def.ammo_type] >= def.clip) continue;
                if (!bot.owned[weapon] && weapon_value(def, 12.0f) < weapon_value(*weapon_def(bot.weapon), 12.0f)) continue;
            }
        }
        const float candidate = Vec_SqDist3D(&item->pos, &drone->obj->pos);
        if (candidate >= cost) continue;
        cost = candidate;
        bot.pickup = item;
    }
    bot.rejected_pickup = nullptr;
    bot.pickup_deadline = now + frames(5.0f);
    return bot.pickup;
}

void abandon_pickup(int slot) {
    BotState& bot = state(slot);
    bot.rejected_pickup = bot.pickup;
    bot.pickup = nullptr;
    bot.reconsider_at = GameState.frame + frames(2.0f);
}

void pickup_removed(obj_tag* pickup) {
    for (auto& bot : states) {
        if (bot.pickup == pickup) bot.pickup = nullptr;
        if (bot.rejected_pickup == pickup) bot.rejected_pickup = nullptr;
    }
}

float movement_speed(const Drone_tag* drone) {
    const int slot = agent_slot(drone->obj);
    if (slot < kFirstBot) return 1.0f;
    return 0.6f + 0.2f * level(settings(slot).move_speed);
}

float accuracy(int slot, float distance, bool moving_target) {
    const float rating = 25.0f + 17.5f * level(settings(slot).accuracy);
    return std::clamp(rating + std::max(0.0f, 12.0f - distance) * 2.0f - (moving_target ? 12.0f : 0.0f),
                      5.0f, 98.0f);
}

uint32_t reaction_ticks(int slot) {
    return frames(0.17f * 100.0f / std::clamp(settings(slot).reaction, 25, 200));
}

void stun(obj_tag* agent) {
    const int slot = agent_slot(agent);
    if (slot < kFirstBot) return;
    state(slot).stunned_until = GameState.frame + frames(1.5f * 100.0f / std::clamp(settings(slot).recovery, 25, 200));
}

bool stunned(const Drone_tag* drone) {
    const int slot = agent_slot(drone->obj);
    return slot >= kFirstBot && GameState.frame < state(slot).stunned_until;
}

float absorb_damage(int slot, float damage) {
    BotState& bot = state(slot);
    const float absorbed = std::min(bot.armour, damage * 0.5f);
    bot.armour -= absorbed;
    return damage - absorbed;
}

bool prepare_weapon(Drone_tag* drone, int slot) {
    BotState& bot = state(slot);
    if (GameState.frame < bot.ready_at || stunned(drone)) return false;
    const float distance = drone->opponent != nullptr && drone->seen_ticks > 0 ? drone->opp_dist : 12.0f;
    int best = 1;
    float value = -1.0f;
    for (int weapon = 2; weapon < kWeaponSlots; ++weapon) {
        if (!bot.owned[weapon]) continue;
        const auto& def = *weapon_def(weapon);
        if (bot.magazine[weapon] + bot.reserve[def.ammo_type] < shot_cost(def)) continue;
        const float candidate = weapon_value(def, distance) * (weapon == bot.weapon ? 1.2f : 1.0f);
        if (candidate <= value) continue;
        best = weapon;
        value = candidate;
    }
    if (best != bot.weapon) switch_weapon(drone, bot, best);
    if (best == 1) {
        drone->clip = 0;
        return false;
    }
    const auto& def = *weapon_def(best);
    if (bot.magazine[best] < shot_cost(def)) {
        load_magazine(bot, best);
        bot.ready_at = GameState.frame + frames(1.0f);
    }
    drone->clip = bot.magazine[best];
    return GameState.frame >= bot.ready_at;
}

bool can_fire(const Drone_tag* drone, int slot) {
    const BotState& bot = state(slot);
    if (bot.weapon <= 1 || GameState.frame < bot.ready_at || stunned(drone) ||
        drone->opponent == nullptr || drone->seen_ticks < reaction_ticks(slot) || drone->seen_ticks == 0) return false;
    const auto& def = *weapon_def(bot.weapon);
    return bot.magazine[bot.weapon] >= shot_cost(def) && weapon_value(def, drone->opp_dist) > 0.0f;
}

void spend_round(Drone_tag* drone, int slot) {
    BotState& bot = state(slot);
    bot.magazine[bot.weapon] -= shot_cost(*weapon_def(bot.weapon));
    drone->clip = bot.magazine[bot.weapon];
}

}  // namespace nf::solo_arena::bots
