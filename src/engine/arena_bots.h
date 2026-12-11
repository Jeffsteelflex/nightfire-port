#pragma once

#include <cstdint>

struct Drone_tag;
struct PICKUPINFO;
struct obj_tag;

namespace nf::solo_arena::bots {

bool can_use_weapon(int weapon);
void reset();
void spawn(Drone_tag* drone, int slot);
void record_death(int slot, int killer);
obj_tag* choose_opponent(Drone_tag* drone, int slot);
obj_tag* objective(Drone_tag* drone, int slot);
obj_tag* pickup_goal(Drone_tag* drone, int slot, bool has_objective);
void abandon_pickup(int slot);
void pickup_removed(obj_tag* pickup);
bool wants_pickup(int slot, const PICKUPINFO& pickup);
bool take_pickup(obj_tag* agent, const PICKUPINFO& pickup);
void grant_set_weapon(int slot, int set);

float movement_speed(const Drone_tag* drone);
float accuracy(int slot, float distance, bool moving_target);
uint32_t reaction_ticks(int slot);
void stun(obj_tag* agent);
bool stunned(const Drone_tag* drone);
float absorb_damage(int slot, float damage);

bool prepare_weapon(Drone_tag* drone, int slot);
bool can_fire(const Drone_tag* drone, int slot);
void spend_round(Drone_tag* drone, int slot);

}  // namespace nf::solo_arena::bots
