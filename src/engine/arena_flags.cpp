#include "engine/arena_flags.h"

#include <array>
#include <cmath>
#include <cstdio>

#include "engine/anim.h"
#include "engine/collide.h"
#include "engine/drone.h"
#include "engine/object.h"
#include "engine/parsemap.h"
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
constexpr uint32_t kFlagCarryBone = 0x15;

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
        Text_AddMsg(kHuman, 0, 1, message, 0, 180);
    }
    Sound_Play(sound, 100.0f, 0, 0);
}

void move_flag(obj_tag* model, const MATRIX& transform) {
    model->matrix = transform;
    Mat_GetTrans(&model->pos, &model->matrix);
    model->mode |= 0x20;
    build_LinkToRoom(model, 0, glb_world);
}

void return_flag(Flag& flag) {
    flag.state = FlagState::AtBase;
    flag.carrier = kNoAgent;
    flag.return_ticks = 0.0f;
    View_SetDrawInAllViews(flag.model);
    move_flag(flag.model, flag.home);
}

bool touches(obj_tag* agent, const obj_tag* marker, float radius) {
    _VECTOR feet;
    NDrone2_FeetPos(agent, &feet);
    if (Vec_SqDist2D(&feet, &marker->pos) > radius * radius || std::fabs(feet.y - marker->pos.y) > 1.25f) return false;
    _VECTOR to = marker->pos;
    to.y += 0.4f;
    feet.y += 0.4f;
    return Collide_LineOfSight(&feet, &to, agent->cel, agent, marker, 9);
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
        if (touches(carrier, flag_for(opposing_team(team)).base, kCaptureRadius) && match.capture(flag.carrier)) {
            return_flag(flag);
            notice(PcText::ArenaFlagCaptured, team, 0x14f);
            return;
        }
        MATRIX pose = carrier->matrix;
        _VECTOR back = carrier->pos;
        const ANIMOBJ_tag* animation = anim_of(carrier);
        if (animation != nullptr && (animation->anim_flags & 1) != 0 &&
            skin_bone_count(animation->skin) > kFlagCarryBone) {
            AnimGetBoneWorldTrans(carrier, 0x80000000 | kFlagCarryBone, 0, &back, &pose);
        } else {
            back.x -= pose.m[2][0] * 0.35f;
            back.y += 0.5f;
            back.z -= pose.m[2][2] * 0.35f;
        }
        Mat_SetTrans(&back, &pose);
        move_flag(flag.model, pose);
        if (flag.carrier == kHuman) View_SetDrawInOtherViewsOnly(flag.model, 0);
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
        if (agent == nullptr || !touches(agent, flag.model, kPickupRadius)) continue;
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

obj_tag* bot_goal(int slot, bool in_combat) {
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

}  // namespace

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
    if (!match.capture_the_flag || match.finished() || !ready()) return;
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
    move_flag(flag.model, transform);
    notice(PcText::ArenaFlagDropped, team, 0x14f);
}

const obj_tag* flag_object(Team team) { return flag_for(team).model; }
int flag_carrier(Team team) { return flag_for(team).carrier; }

bool steer_bot(DCVars_tag* dcv) {
    if (!rules().capture_the_flag() || !ready()) return false;
    const int slot = agent_slot(dcv->obj);
    if (slot < kFirstBot || live_agent(slot) == nullptr) return false;
    Drone_tag* d = dcv->drone;
    switch (d->sm.state) {
        case 0x58: case 0x5a: case 0x5c: case 0x5e: case 0x5f: case 0x60: case 0x68: case 0x70:
            break;
        default: return false;
    }
    const bool in_combat = d->opponent != nullptr && d->opp_dist < 9.0f && d->seen_ticks > 0 && d->lost_ticks < 15;
    obj_tag* target = bot_goal(slot, in_combat);
    if (target == nullptr) return false;
    const float combat_arrival = d->route.arrive;
    d->route.arrive = 0.45f;
    const uint32_t route = NDrone2_MoveToObject(dcv, target, d->route.arrive, 1);
    d->route.arrive = combat_arrival;
    if (route > kRouteArrived) return route == 10;  // The route requested a door-opening state.
    if (route == kRouteArrived && Vec_SqDist2D(&target->pos, &d->goal_target.pos.pos) > 0.25f) {
        AINetwork_InvalidateRoute(&d->route);
    }
    NDrone2_SeenAndAttacking(dcv);
    d->firing = 0;
    const uint32_t anim = route == kRouteArrived ? 0x21 : 0x1e;
    DroneAnim_CallAnim(0.0f, anim, 0, 0, 0, 0, dcv);
    return true;
}

}  // namespace nf::solo_arena::ctf
