#include "engine/arena_objective.h"

#include <cmath>

#include "engine/ainetwork.h"
#include "engine/anim.h"
#include "engine/collide.h"
#include "engine/object.h"
#include "engine/parsemap.h"
#include "engine/solo_arena.h"
#include "engine/vecmath.h"
#include "engine/view.h"

namespace nf::solo_arena::objective {

bool touches(obj_tag* agent, const obj_tag* marker, float radius, float height) {
    if (agent == nullptr || marker == nullptr || agent->cel == nullptr) return false;
    _VECTOR feet{};
    NDrone2_FeetPos(agent, &feet);
    if (Vec_SqDist2D(&feet, &marker->pos) > radius * radius || std::fabs(feet.y - marker->pos.y) > height) return false;
    _VECTOR center = marker->pos;
    center.y += 0.4f;
    feet.y += 0.4f;
    return Collide_LineOfSight(&feet, &center, agent->cel, agent, marker, 9);
}

void move(obj_tag* object, const MATRIX& transform) {
    object->matrix = transform;
    Mat_GetTrans(&object->pos, &object->matrix);
    object->mode |= 0x20;
    build_LinkToRoom(object, 0, glb_world);
}

void carry(obj_tag* item, obj_tag* agent, int slot) {
    constexpr uint32_t back_bone = 0x15;
    MATRIX pose = agent->matrix;
    _VECTOR back = agent->pos;
    const ANIMOBJ_tag* animation = anim_of(agent);
    if (animation != nullptr && (animation->anim_flags & 1) != 0 && skin_bone_count(animation->skin) > back_bone) {
        AnimGetBoneWorldTrans(agent, 0x80000000 | back_bone, 0, &back, &pose);
    } else {
        back.x -= pose.m[2][0] * 0.35f;
        back.y += 0.5f;
        back.z -= pose.m[2][2] * 0.35f;
    }
    Mat_SetTrans(&back, &pose);
    move(item, pose);
    if (human_slot(slot)) View_SetDrawInOtherViewsOnly(item, uint32_t(slot));
    else View_SetDrawInAllViews(item);
}

}  // namespace nf::solo_arena::objective
