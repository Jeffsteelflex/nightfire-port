#include "engine/mini_vehicle.h"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "engine/bullet.h"
#include "engine/collide.h"
#include "engine/explode.h"
#include "engine/gameflow.h"
#include "engine/gamestate.h"
#include "engine/hashtable.h"
#include "engine/input.h"
#include "engine/modules.h"
#include "engine/object.h"
#include "engine/parsemap.h"
#include "engine/player.h"
#include "engine/player_weapon.h"
#include "engine/resetmap.h"
#include "engine/script.h"
#include "engine/solo_arena.h"
#include "engine/sound.h"
#include "engine/vecmath.h"
#include "engine/view.h"

namespace {

constexpr uint16_t kMiniVehicleState = 1;
constexpr uint32_t kHelicopterBody = 0x02000194;
constexpr uint32_t kTankTurret = 0x02000502;
constexpr uint32_t kHelicopterRotor = 0x02000b4d;
constexpr float kVehicleHealth = 100.0f;
constexpr float kMaxHeat = 100.0f;
constexpr int kVehicleGun = 96;
constexpr int kVehicleRocket = 46;
constexpr float kReturnTicks = 30.0f * 60.0f;

struct Vehicle {
    _VECTOR home;
    float home_yaw;
    bool helicopter;
    P32<obj_tag> operator_obj;
    int attacker_slot;
    P32<obj_tag> part;
    float heading;
    float aim_yaw;
    float pitch;
    float rotor;
    float health;
    float cooldown;
    float rocket_cooldown;
    float heat;
    int rockets;
    bool overheated;
    float respawn;
    uint32_t engine_sound;
};

Vehicle& vehicle(obj_tag* car) { return *static_cast<Vehicle*>(car->data); }

void place(obj_tag* obj, const _VECTOR& pos, float yaw, float pitch = 0.0f) {
    obj->pos = pos;
    Mat_IdentityT(&obj->matrix);
    RotMatrixXY(pitch, yaw, &obj->matrix);
    Mat_SetTrans(&obj->pos, &obj->matrix);
    obj->mode |= 0x20;
}

void display(obj_tag* car) {
    Vehicle& v = vehicle(car);
    place(car, car->pos, v.heading);
    if (v.part == nullptr) return;
    _VECTOR at = car->pos;
    at.y += v.helicopter ? 0.17f : 0.12f;
    place(v.part, at, v.helicopter ? v.rotor : v.aim_yaw, v.helicopter ? 0.0f : v.pitch);
}

void release(obj_tag* car, bool restoring_player) {
    Vehicle& v = vehicle(car);
    obj_tag* player = v.operator_obj;
    v.operator_obj = nullptr;
    if (v.engine_sound != 0) {
        Sound_Stop(v.engine_sound);
        v.engine_sound = 0;
    }
    View_SetDrawInAllViews(car);
    if (v.part != nullptr) View_SetDrawInAllViews(v.part);
    if (!nf::solo_arena::human_slot(nf::solo_arena::agent_slot(player))) return;
    BLData* b = bloke_of(player);
    if (b->ride != car) return;
    b->ride = nullptr;
    if (!restoring_player) return;
    Player_SetCamMode(b, 0);
    Player_ChangeSubState(player, b->prev_substate);
    Player_Enable(player, nullptr, 0);
    glb_viewer[b->player]->cel = nullptr;
    Camera_CalcViewAngles(b->player, 1.0471976f);
}

void reset(obj_tag* car) {
    Vehicle& v = vehicle(car);
    v.health = kVehicleHealth;
    v.attacker_slot = nf::solo_arena::kNoAgent;
    v.cooldown = v.rocket_cooldown = v.heat = 0.0f;
    v.rockets = v.helicopter ? 4 : 10;
    v.overheated = false;
    v.heading = v.aim_yaw = v.home_yaw;
    v.pitch = v.rotor = 0.0f;
    car->flags &= ~0x10u;
    if (v.part != nullptr) v.part->flags &= ~0x10u;
    car->pos = v.home;
    display(car);
    build_LinkToRoom(car, 0, glb_world);
    if (v.part != nullptr) build_LinkToRoom(v.part, 0, glb_world);
}

void destroy(obj_tag* car, obj_tag* source) {
    Vehicle& v = vehicle(car);
    release(car, true);
    Explode_Create(car, &car->pos, &CONSTANT_UP1, 2.0f, 3.0f, 0x06000052, 35.0f,
                   0xff, 0xff, 100, source, 0);
    v.attacker_slot = nf::solo_arena::kNoAgent;
    v.respawn = kReturnTicks;
    car->flags |= 0x10;
    if (v.part != nullptr) v.part->flags |= 0x10;
}

void move(obj_tag* car, float forward, float strafe, float rise) {
    const Vehicle& v = vehicle(car);
    if (forward == 0.0f && strafe == 0.0f && rise == 0.0f) return;
    constexpr float radius = 0.25f;
    const float s = std::sin(v.heading);
    const float c = std::cos(v.heading);
    _VECTOR next = car->pos;
    next.x += s * forward + c * strafe;
    next.z += c * forward - s * strafe;
    next.y += rise;
    if (!v.helicopter) {
        _VECTOR floor = next;
        floor.y += 0.3f;
        if (!build_PointOnFloor(car->cel, car, &floor, 0.65f, nullptr)) return;
        next.y = floor.y + 0.02f;
    }
    const float height = v.helicopter ? 0.0f : radius;
    _VECTOR from = car->pos;
    from.y += height;
    _VECTOR center = next;
    center.y += height;
    if (!Collide_LineOfSight(&from, &center, car->cel, car, v.part, 9)) return;

    P32<HITDATA_tag> hits = nullptr;
    Collide_SphereIntersect(&center, radius, car->cel, car, v.part, &hits, 0, 1, 0, 4);
    Collide_FreeHitList(&hits);
    if (!v.helicopter) center.y = next.y;
    if (build_FindCel(&center, glb_world) != nullptr) car->pos = center;
}

bool fire(obj_tag* car, int16_t player, int weapon) {
    const Vehicle& v = vehicle(car);
    const float yaw = v.helicopter ? v.heading : v.aim_yaw;
    _VECTOR dir{std::sin(yaw) * std::cos(v.pitch), -std::sin(v.pitch), std::cos(yaw) * std::cos(v.pitch), 0.0f};
    _VECTOR muzzle = car->pos;
    muzzle.y += 0.24f;
    muzzle.x += dir.x * 0.35f;
    muzzle.z += dir.z * 0.35f;
    if (Bullet_init(player, v.operator_obj, car, weapon_def(weapon), &muzzle, &dir, 0xffff) == nullptr) return false;
    Sound_Play3D(weapon == kVehicleRocket ? 0x10c : 0x5df, &muzzle, 100.0f, -1.0f, -1.0f, 0, 0, 0);
    return true;
}

}  // namespace

void Car_Create(_VECTOR* pos, _VECTOR* rot, celglist_tag* model) {
    using nf::solo_arena::MiniVehicles;
    const auto choice = nf::solo_arena::rules().mini_vehicles;
    if (choice == MiniVehicles::Off || GameState.level_file == nf::solo_arena::kRavine) return;
    const bool helicopter = choice == MiniVehicles::Helicopters ||
                             (choice == MiniVehicles::Random && Rand_Rand(100) < 51);
    if (helicopter) model = hashtable_hashcode_to_celglist(kHelicopterBody);
    if (model == nullptr) return;
    obj_tag* car = Control_CreateObjEx(sizeof(Vehicle), pos, rot, nullptr, model, nullptr, 0, 4, 1.0f, 0,
                                      0xff, 0xff, 0xff);
    if (car == nullptr) return;
    car->type = 0x28;
    car->state = kMiniVehicleState;
    Vehicle& v = vehicle(car);
    v.home = *pos;
    v.home_yaw = rot->y;
    v.helicopter = helicopter;
    if (helicopter) v.home.y += 1.5f;

    if (celglist_tag* part = hashtable_hashcode_to_celglist(helicopter ? kHelicopterRotor : kTankTurret)) {
        v.part = Control_CreateObjEx(0, &v.home, nullptr, nullptr, part, nullptr, 0, 4, 1.0f, 0x1020,
                                    0xff, 0xff, 0xff);
    }
    View_SetDrawInAllViews(car);
    if (v.part != nullptr) View_SetDrawInAllViews(v.part);
    reset(car);
}

bool Car_IsMiniVehicle(const obj_tag* obj) {
    return obj->type == 0x28 && obj->state == kMiniVehicleState;
}

bool Car_TryActivate(obj_tag* player) {
    if (bloke_of(player)->ride != nullptr || nf::solo_arena::finished()) return false;
    obj_tag* nearest = nullptr;
    float distance = 4.0f;
    _VECTOR eyes;
    Player_GetHeadPos(&eyes, player, nullptr);
    for (obj_tag* car = control_first_object(); car != nullptr; car = car->next) {
        if (!Car_IsMiniVehicle(car) || vehicle(car).respawn > 0.0f || vehicle(car).operator_obj != nullptr) continue;
        const float candidate = Vec_SqDist3D(&player->pos, &car->sphere);
        if (candidate >= distance || !Collide_LineOfSight(&eyes, &car->sphere, player->cel, player, car, 9)) continue;
        nearest = car;
        distance = candidate;
    }
    if (nearest == nullptr) return false;
    Car_Activate(nearest, player);
    return true;
}

void Car_Activate(obj_tag* car, obj_tag* player) {
    if (!Car_IsMiniVehicle(car)) return;
    Vehicle& v = vehicle(car);
    BLData* b = bloke_of(player);
    if (v.operator_obj != nullptr || v.respawn > 0.0f || b->ride != nullptr || b->health <= 0.0f) return;
    b->prev_substate = Player_ChangeSubState(player, 0xb);
    b->ride = car;
    Player_SetCamMode(b, 0xd);
    Player_Disable(player, 1);
    Player_WeaponNone(player);
    Input_SetAction(b->player, kActUse, 1);
    v.operator_obj = player;
    v.engine_sound = Sound_Play3D(v.helicopter ? 0x10b : 0x60a, &car->pos, 65.0f, -1.0f, -1.0f, 0, 0, 0);
    Camera_CalcViewAngles(b->player, 1.0471976f);
    if (v.part != nullptr) View_SetDrawInOtherViewsOnly(v.part, b->player);
}

void Car_Deactivate(obj_tag* car) {
    if (!Car_IsMiniVehicle(car)) return;
    const Vehicle& v = vehicle(car);
    if (v.respawn <= 0.0f) destroy(car, v.operator_obj);
}

void Car_PlayerHasDied(obj_tag* player) {
    obj_tag* ride = bloke_of(player)->ride;
    if (ride != nullptr && ride->type == 0x28) Car_Deactivate(ride);
}

void Car_Update(obj_tag* car) {
    if (!Car_IsMiniVehicle(car) || nf::solo_arena::finished()) return;
    Vehicle& v = vehicle(car);
    if (v.respawn > 0.0f) {
        v.respawn -= FRAME_RATE_MUL;
        if (v.respawn <= 0.0f) reset(car);
        return;
    }
    if (v.health <= 0.0f) {
        destroy(car, nf::solo_arena::live_agent(v.attacker_slot));
        return;
    }
    if (v.operator_obj == nullptr) return;
    const int16_t player = bloke_of(v.operator_obj)->player;
    if (Input_Action(player, kActUse, kActionPressed) != 0) {
        Car_Deactivate(car);
        return;
    }
    const float dt = FRAME_RATE_MUL;
    const float steer = Input_Actionf(player, kActStrafe, kActionDown);
    const float turn = Input_Actionf(player, kActTurn, kActionDown);
    const float look = Input_Actionf(player, kActLookY, kActionDown);
    constexpr float turn_period = 2.0f * std::numbers::pi_v<float>;
    v.heading = std::remainder(v.heading - (v.helicopter ? turn : steer) * (0.045f * dt), turn_period);
    v.aim_yaw = std::remainder(v.aim_yaw - turn * (0.032f * dt), turn_period);
    v.pitch = std::clamp(v.pitch - look * (0.024f * dt), -0.65f, 0.45f);
    v.rotor = std::remainder(v.rotor + dt * 0.75f, turn_period);
    const float forward = Input_Actionf(player, kActForward, kActionDown) * (v.helicopter ? 0.10f : 0.075f) * dt;
    const float strafe = v.helicopter ? steer * 0.08f * dt : 0.0f;
    const float climb = float(Input_Action(player, kActJump, kActionDown) != 0) -
                        float(Input_Action(player, kActCrouch, kActionDown) != 0);
    move(car, forward, strafe, v.helicopter ? climb * 0.065f * dt : 0.0f);
    display(car);
    if (v.engine_sound != 0) Sound_SetPosition(v.engine_sound, &car->pos);
    v.cooldown -= dt;
    v.rocket_cooldown -= dt;
    v.heat = std::max(0.0f, v.heat - 0.5f * dt);
    if (v.heat == 0.0f) v.overheated = false;
    if (!v.overheated && v.cooldown <= 0.0f && Input_Action(player, kActFire, kActionDown) != 0 &&
        fire(car, player, kVehicleGun)) {
        v.cooldown = 6.0f;
        v.heat = std::min(kMaxHeat, v.heat + 10.0f);
        v.overheated = v.heat == kMaxHeat;
    }
    if (v.rockets > 0 && v.rocket_cooldown <= 0.0f && Input_Action(player, kActFireMode, kActionDown) != 0 &&
        fire(car, player, kVehicleRocket)) {
        --v.rockets;
        v.rocket_cooldown = 120.0f;
    }
}

void Car_ApplyDamage(obj_tag* car, float damage, obj_tag* attacker) {
    Vehicle& v = vehicle(car);
    if (v.respawn > 0.0f || v.health <= 0.0f || damage <= 0.0f ||
        (v.operator_obj != nullptr && !nf::solo_arena::can_damage(v.operator_obj, attacker))) return;
    v.health -= damage;
    // A bot can be removed between the hit and the vehicle's update.
    if (v.health <= 0.0f) v.attacker_slot = nf::solo_arena::agent_slot(attacker);
}

void Car_CollisionHandler(obj_tag* car) {
    if (!Car_IsMiniVehicle(car)) return;
    Collide_FilterBullets(&car->hits, 0);
    for (HITDATA_tag* hit = car->hits; hit != nullptr; hit = hit->next) {
        if (hit->obj == nullptr || hit->obj->type != 5) continue;
        const BU_tag* bullet = bullet_of(hit->obj);
        Car_ApplyDamage(car, bullet->weapon->damage, bullet->from);
    }
}

void Car_Delete(obj_tag* car) {
    if (!Car_IsMiniVehicle(car)) return;
    release(car, false);
    if (vehicle(car).part != nullptr) vehicle(car).part->life |= 1;
}

void Car_PositionCamera(obj_tag* car, viewer_tag* view) {
    const Vehicle& v = vehicle(car);
    View_SetDrawInOtherViewsOnly(car, bloke_of(v.operator_obj)->player);
    Mat_IdentityT(&view->camera);
    RotMatrixXY(v.pitch, v.helicopter ? v.heading : v.aim_yaw, &view->camera);
    _VECTOR at = car->pos;
    at.y += v.helicopter ? 0.15f : 0.45f;
    Mat_SetTrans(&at, &view->camera);
    view->cel = car->cel;
}

CarAmmo Car_GetAmmo(const obj_tag* car) {
    const auto& v = *static_cast<const Vehicle*>(car->data);
    return {v.rockets, int(v.heat)};
}
