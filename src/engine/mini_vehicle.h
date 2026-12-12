#pragma once

struct _VECTOR;
struct obj_tag;
struct celglist_tag;
struct viewer_tag;

void Car_Create(_VECTOR* pos, _VECTOR* rot, celglist_tag* model);
bool Car_IsMiniVehicle(const obj_tag* obj);
void Car_Update(obj_tag* car);
void Car_CollisionHandler(obj_tag* car);
void Car_Delete(obj_tag* car);
void Car_ApplyDamage(obj_tag* car, float damage, obj_tag* attacker);
bool Car_TryActivate(obj_tag* player);
void Car_PositionCamera(obj_tag* car, viewer_tag* view);

struct CarAmmo {
    int rockets;
    int heat;
};

CarAmmo Car_GetAmmo(const obj_tag* car);
