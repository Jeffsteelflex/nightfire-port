#pragma once

#include <cstdint>

struct _VECTOR;
struct celglist_tag;
struct obj_tag;

namespace nf::solo_arena {
enum class Team : uint16_t;
struct Round;

namespace uplink {

constexpr uint32_t kDishMarker = 2;
constexpr float kTouchRadius = 1.45f;

void reset();
void register_dish(_VECTOR* pos, _VECTOR* rot, celglist_tag* model);
void update(Round& match, float ticks);
const obj_tag* dish_object(int index);
Team owner(int index);
uint32_t colour(Team team);

obj_tag* bot_goal(int slot, bool defend);
bool can_touch_dish(obj_tag* agent, const obj_tag* dish);
void bot_route_failed(int slot, const obj_tag* target);

}  // namespace uplink
}  // namespace nf::solo_arena
