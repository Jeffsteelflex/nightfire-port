#pragma once

#include <cstdint>

struct _VECTOR;
struct celglist_tag;
struct obj_tag;

namespace nf::solo_arena {
enum class Team : uint16_t;
struct Round;

namespace espionage {

void reset();
void register_marker(uint32_t kind, uint32_t team, _VECTOR* pos, _VECTOR* rot, celglist_tag* model);
void start();
void update(Round& match, float ticks);
void drop_disc(int slot, obj_tag* agent);
int carrier();
int spawn_index();
const obj_tag* disc_object();
const obj_tag* terminal_object(Team team);
obj_tag* bot_goal(int slot, bool in_combat);

}  // namespace espionage
}  // namespace nf::solo_arena
