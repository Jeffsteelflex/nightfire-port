#include "engine/arena_hill.h"

#include <cstdio>

#include "engine/collide.h"
#include "engine/object.h"
#include "engine/pc_text.h"
#include "engine/solo_arena.h"
#include "engine/sound.h"
#include "engine/text.h"
#include "engine/txt.h"

namespace nf::solo_arena::hill {
namespace {

obj_tag* zone;
unsigned occupants;

}  // namespace

void reset() {
    zone = nullptr;
    occupants = 0;
}

void register_marker(_VECTOR* pos, _VECTOR* rot, celglist_tag* model) {
    if (zone != nullptr || model == nullptr) return;
    constexpr uint32_t no_collision = 0x20;
    zone = Control_CreateObjEx(0, pos, rot, nullptr, model, nullptr, 1, 4, 1.0f, no_collision, 0xff, 0xff, 0xff);
}

const obj_tag* marker() { return zone; }

bool contains(const _VECTOR& point) {
    if (zone == nullptr) return false;
    // The disc uses the translated mesh bounds and the agent's world sphere center.
    const _VECTOR local{point.x - zone->pos.x, point.y - zone->pos.y, point.z - zone->pos.z, 0.0f};
    return Intersect_SphereBox(&local, 0.0f, &zone->glist->box_min, &zone->glist->box_max) != 0;
}

void update(Round& match, float ticks) {
    if (!match.hill_game() || zone == nullptr || match.finished()) return;

    unsigned next = 0;
    for (int slot = 0; slot < kAgentCount; ++slot) {
        if (const obj_tag* agent = live_agent(slot); agent != nullptr && contains(agent->sphere)) next |= 1u << slot;
    }
    const unsigned human = slot_bit(local_human());
    if ((next & human) != 0 && (occupants & human) == 0) {
        if (char* message = Txt_GetStringFromHeap(0)) {
            std::snprintf(message, kStringHeapSize, "%s", PcText_Get(PcText::ArenaHillEntered));
            Text_AddMsg(int8_t(local_human()), 0, 1, message, 0, 120);
        }
        Sound_Play(0x14c, 100.0f, 0, 0);
    }
    occupants = next;
    const int before = match.hill_points[local_human()];
    match.add_hill_time(occupants, ticks);
    if (match.hill_points[local_human()] > before) Sound_Play(0x5f8, 100.0f, 0, 0);
}

obj_tag* bot_goal(bool in_combat) { return in_combat ? nullptr : zone; }

}  // namespace nf::solo_arena::hill
