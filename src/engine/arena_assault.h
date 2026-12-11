#pragma once

#include <cstdint>

struct _VECTOR;
struct celglist_tag;
struct obj_tag;

namespace nf::solo_arena {
struct Round;
namespace assault {

void reset();
void register_target(uint32_t kind, uint32_t script, _VECTOR* pos, _VECTOR* rot, celglist_tag* model);
void start_round();
void update(Round& match, float ticks);
obj_tag* target();
void apply_damage(obj_tag* object, float amount, const obj_tag* attacker);
void bullet_hits(obj_tag* object);
obj_tag* bot_goal(int slot, bool fighting);
int target_percent();

}  // namespace assault
}  // namespace nf::solo_arena
