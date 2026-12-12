#include "engine/arena_flags.h"

#include <array>
#include <cstdio>

#include "engine/arena_objective.h"
#include "engine/object.h"
#include "engine/pc_text.h"
#include "engine/solo_arena.h"
#include "engine/sound.h"
#include "engine/text.h"
#include "engine/txt.h"
#include "engine/vecmath.h"
#include "engine/view.h"

namespace nf::solo_arena::ctf {
namespace {

constexpr float kReturnTicks = 30.0f * 60.0f;
constexpr float kPickupRadius = 1.15f;
constexpr float kCaptureRadius = 1.4f;
constexpr uint32_t kFlagMarker = 0;
constexpr uint32_t kBaseMarker = 1;
constexpr uint32_t kNoCollision = 0x20;

enum class FlagState { AtBase, Carried, Dropped };

struct Flag {
    obj_tag* model = nullptr;
    obj_tag* base = nullptr;
    MATRIX home{};
    FlagState state = FlagState::AtBase;
    int carrier = kNoAgent;
    float return_ticks = 0.0f;
};

std::array<Flag, 2> flags;

Flag& flag_for(Team team) { return flags[int(team)]; }

bool ready() {
    return flags[0].model != nullptr && flags[0].base != nullptr && flags[1].model != nullptr && flags[1].base != nullptr;
}

void notice(PcText label, Team team, uint32_t sound) {
    if (char* message = Txt_GetStringFromHeap(0)) {
        std::snprintf(message, kStringHeapSize, PcText_Get(label), team_name(team));
        Text_AddMsg(int8_t(local_human()), 0, 1, message, 0, 180);
    }
    Sound_Play(sound, 100.0f, 0, 0);
}

void return_flag(Flag& flag) {
    flag.state = FlagState::AtBase;
    flag.carrier = kNoAgent;
    flag.return_ticks = 0.0f;
    View_SetDrawInAllViews(flag.model);
    objective::move(flag.model, flag.home);
}

void update_flag(Team team, Round& match, float ticks) {
    Flag& flag = flag_for(team);
    if (flag.state == FlagState::Carried) {
        obj_tag* carrier = live_agent(flag.carrier);
        if (carrier == nullptr) {
            return_flag(flag);
            notice(PcText::ArenaFlagReturned, team, 0x14f);
            return;
        }
        if (objective::touches(carrier, flag_for(opposing_team(team)).base, kCaptureRadius) && match.capture(flag.carrier)) {
            return_flag(flag);
            notice(PcText::ArenaFlagCaptured, team, 0x14f);
            return;
        }
        objective::carry(flag.model, carrier, flag.carrier);
        return;
    }

    if (flag.state == FlagState::Dropped) {
        flag.return_ticks -= ticks;
        if (flag.return_ticks <= 0.0f) {
            return_flag(flag);
            notice(PcText::ArenaFlagReturned, team, 0x14f);
            return;
        }
    }
    for (int slot = 0; slot < kAgentCount; ++slot) {
        const Team agent_team = match.teams[slot];
        if (agent_team == team && flag.state != FlagState::Dropped) continue;
        obj_tag* agent = live_agent(slot);
        if (agent == nullptr || !objective::touches(agent, flag.model, kPickupRadius)) continue;
        if (agent_team == team) {
            return_flag(flag);
            notice(PcText::ArenaFlagReturned, team, 0x14f);
        } else {
            flag.state = FlagState::Carried;
            flag.carrier = slot;
            notice(PcText::ArenaFlagTaken, team, 0x14c);
        }
        return;
    }
}

}  // namespace

obj_tag* bot_goal(int slot, bool in_combat) {
    if (!ready()) return nullptr;
    const Team side = round().teams[slot];
    Flag& home = flag_for(side);
    Flag& away = flag_for(opposing_team(side));
    if (away.carrier == slot) return home.base;
    if (in_combat) return nullptr;
    if (home.state == FlagState::Dropped) return home.model;
    if (away.state != FlagState::Carried) return away.model;
    if (home.state == FlagState::Carried) return live_agent(home.carrier);
    return home.base;
}

void reset() { flags = {}; }

void register_marker(uint32_t kind, uint32_t team, _VECTOR* pos, _VECTOR* rot, celglist_tag* model) {
    if (team >= flags.size() || model == nullptr || (kind != kFlagMarker && kind != kBaseMarker)) return;
    Flag& flag = flags[team];
    obj_tag*& object = kind == kFlagMarker ? flag.model : flag.base;
    if (object != nullptr) return;
    object = Control_CreateObjEx(0, pos, rot, nullptr, model, nullptr, 1, 4, 1.0f, kNoCollision, 0xff, 0xff, 0xff);
    if (object != nullptr && kind == kFlagMarker) flag.home = object->matrix;
}

void update(Round& match, float ticks) {
    if (!match.capture_the_flag() || match.finished() || !ready()) return;
    update_flag(Team::Phoenix, match, ticks);
    if (!match.finished()) update_flag(Team::MI6, match, ticks);
}

void drop_carried_flag(int slot, obj_tag* carrier) {
    if (!rules().capture_the_flag() || slot == kNoAgent || carrier == nullptr) return;
    const Team team = opposing_team(round().teams[slot]);
    Flag& flag = flag_for(team);
    if (flag.carrier != slot) return;

    _VECTOR floor = carrier->pos;
    if (carrier->cel == nullptr || !build_PointOnFloor(carrier->cel, carrier, &floor, 3.0f, nullptr)) {
        return_flag(flag);
        notice(PcText::ArenaFlagReturned, team, 0x14f);
        return;
    }
    MATRIX transform = flag.home;
    Mat_SetTrans(&floor, &transform);
    flag.state = FlagState::Dropped;
    flag.carrier = kNoAgent;
    flag.return_ticks = kReturnTicks;
    View_SetDrawInAllViews(flag.model);
    objective::move(flag.model, transform);
    notice(PcText::ArenaFlagDropped, team, 0x14f);
}

const obj_tag* flag_object(Team team) { return flag_for(team).model; }
int flag_carrier(Team team) { return flag_for(team).carrier; }

}  // namespace nf::solo_arena::ctf
