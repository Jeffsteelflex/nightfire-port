#include "engine/arena_espionage.h"

#include <array>
#include <cstdio>

#include "engine/arena_bots.h"
#include "engine/arena_objective.h"
#include "engine/object.h"
#include "engine/pc_text.h"
#include "engine/pickup.h"
#include "engine/player.h"
#include "engine/player_weapon.h"
#include "engine/solo_arena.h"
#include "engine/sound.h"
#include "engine/text.h"
#include "engine/txt.h"
#include "engine/vecmath.h"
#include "engine/view.h"

namespace nf::solo_arena::espionage {
namespace {

constexpr uint32_t kTerminalMarker = 4;
constexpr uint32_t kDiscMarker = 5;
constexpr uint32_t kHidden = 0x10;
constexpr uint32_t kNoCollision = 0x20;
constexpr float kReturnTicks = 30.0f * 60.0f;
constexpr float kPickupRadius = 1.15f;
constexpr float kDeliveryRadius = 2.5f;

struct Location {
    MATRIX transform{};
    celglist_tag* model = nullptr;
};

std::array<Location, 8> locations;
std::array<obj_tag*, 2> terminals;
obj_tag* disc;
int location_count;
int current_location;
int holder;
float return_ticks;

void notice(PcText label, uint32_t sound, const char* name = nullptr) {
    if (char* message = Txt_GetStringFromHeap(0)) {
        const char* format = PcText_Get(label);
        if (name != nullptr) std::snprintf(message, kStringHeapSize, format, name);
        else std::snprintf(message, kStringHeapSize, "%s", format);
        Text_AddMsg(int8_t(local_human()), 0, 1, message, 0, 180);
    }
    Sound_Play(sound, 100.0f, 0, 0);
}

void return_disc() {
    holder = kNoAgent;
    return_ticks = 0.0f;
    View_SetDrawInAllViews(disc);
    const auto& location = locations[current_location];
    Control_SetGList(disc, location.model);
    disc->flags = (disc->flags & ~kHidden) | kNoCollision;
    objective::move(disc, location.transform);
}

void respawn_disc() {
    current_location = int(Rand_Rand(uint32_t(location_count)));
    return_disc();
}

void grant_weapon(int slot, obj_tag* agent) {
    const int set = rules().weapon_set;
    if (bot_slot(slot)) {
        bots::grant_set_weapon(slot, set);
        return;
    }
    BLData* player = bloke_of(agent);
    for (int index = 1; index < kPickupSlotsPerSet; ++index) {
        const int16_t item = Pickup_WeaponForSet(set, index);
        if (item == 0) continue;
        const int16_t weapon = weapon_def(item)->klass;
        if (weapon <= 0 || weapon >= kWeaponSlots || player->weapons[weapon].have != 0) continue;
        if (Player_EquipWeapon(player, weapon, 999) == 0) continue;
        if (slot == local_human()) notice(PcText::ArenaEspionageReward, 0xf5);
        return;
    }
}

}  // namespace

void reset() {
    locations = {};
    terminals = {};
    disc = nullptr;
    holder = kNoAgent;
    current_location = -1;
    location_count = 0;
    return_ticks = 0.0f;
}

void register_marker(uint32_t kind, uint32_t team, _VECTOR* pos, _VECTOR* rot, celglist_tag* model) {
    if (model == nullptr) return;
    if (kind == kDiscMarker && location_count < int(locations.size())) {
        Location& location = locations[location_count++];
        RotMatrix(rot, &location.transform);
        Mat_SetTrans(pos, &location.transform);
        location.model = model;
    } else if (kind == kTerminalMarker && team < terminals.size() && terminals[team] == nullptr) {
        terminals[team] = Control_CreateObjEx(0, pos, rot, nullptr, model, nullptr, 1, 4, 1.0f, 0, 0xff, 0xff, 0xff);
        if (terminals[team] != nullptr) terminals[team]->flags &= ~kHidden;
    }
}

void start() {
    if (!rules().espionage_game() || location_count == 0 || !terminals[0] || !terminals[1]) return;
    current_location = int(Rand_Rand(uint32_t(location_count)));
    const auto& location = locations[current_location];
    MATRIX transform = location.transform;
    disc = Control_CreateObjEx(0, nullptr, nullptr, &transform, location.model, nullptr, 1, 4, 1.0f,
                               kNoCollision, 0xff, 0xff, 0xff);
    if (disc != nullptr) disc->flags &= ~kHidden;
}

void update(Round& match, float ticks) {
    if (disc == nullptr || match.finished()) return;
    if (holder != kNoAgent) {
        obj_tag* agent = live_agent(holder);
        if (agent == nullptr) {
            return_disc();
            return;
        }
        const Team team = match.teams[holder];
        const auto* terminal = terminal_object(team);
        if (objective::touches(agent, terminal, kDeliveryRadius, 1.75f) && match.capture(holder)) {
            const int delivered_by = holder;
            notice(PcText::ArenaDiscDelivered, 0x14b, team_name(team));
            respawn_disc();
            if (!match.finished()) grant_weapon(delivered_by, agent);
            return;
        }
        objective::carry(disc, agent, holder);
        return;
    }
    if (return_ticks > 0.0f) {
        return_ticks -= ticks;
        if (return_ticks <= 0.0f) {
            return_disc();
            notice(PcText::ArenaDiscReturned, 0x14f);
            return;
        }
    }
    for (int slot = 0; slot < kAgentCount; ++slot) {
        obj_tag* agent = live_agent(slot);
        if (agent == nullptr || !objective::touches(agent, disc, kPickupRadius, 1.75f)) continue;
        holder = slot;
        return_ticks = 0.0f;
        objective::carry(disc, agent, holder);
        notice(PcText::ArenaDiscTaken, 0x14c, agent_name(slot));
        return;
    }
}

void drop_disc(int slot, obj_tag* agent) {
    if (disc == nullptr || holder != slot || agent == nullptr) return;
    _VECTOR floor = agent->pos;
    if (agent->cel == nullptr || !build_PointOnFloor(agent->cel, agent, &floor, 3.0f, nullptr)) {
        return_disc();
        notice(PcText::ArenaDiscReturned, 0x14f);
        return;
    }
    MATRIX transform = locations[current_location].transform;
    Mat_SetTrans(&floor, &transform);
    holder = kNoAgent;
    return_ticks = kReturnTicks;
    View_SetDrawInAllViews(disc);
    objective::move(disc, transform);
    notice(PcText::ArenaDiscDropped, 0x14f);
}

int carrier() { return holder; }
int spawn_index() { return current_location; }
const obj_tag* disc_object() { return disc; }
const obj_tag* terminal_object(Team team) { return team == Team::None ? nullptr : terminals[int(team)]; }

obj_tag* bot_goal(int slot, bool in_combat) {
    if (disc == nullptr) return nullptr;
    const Team team = round().teams[slot];
    if (holder == slot) return terminals[int(team)];
    if (in_combat) return nullptr;
    if (holder == kNoAgent) return disc;
    if (round().opponents(slot, holder)) return nullptr;  // Combat targets the opposing carrier.
    obj_tag* ally = live_agent(holder);
    const obj_tag* agent = live_agent(slot);
    return ally != nullptr && agent != nullptr && Vec_SqDist3D(&ally->pos, &agent->pos) > 25.0f ? ally : nullptr;
}

}  // namespace nf::solo_arena::espionage
