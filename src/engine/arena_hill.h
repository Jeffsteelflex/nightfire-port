#pragma once

#include <cstdint>

struct _VECTOR;
struct celglist_tag;
struct obj_tag;

namespace nf::solo_arena {
struct Round;

namespace hill {

void reset();
void register_marker(_VECTOR* pos, _VECTOR* rot, celglist_tag* model);
void update(Round& match, float ticks);
const obj_tag* marker();
bool contains(const _VECTOR& point);
obj_tag* bot_goal(bool in_combat);

}  // namespace hill
}  // namespace nf::solo_arena
