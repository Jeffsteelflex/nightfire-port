#pragma once

#include "engine/map_types.h"

struct obj_tag;

namespace nf::solo_arena::objective {

bool touches(obj_tag* agent, const obj_tag* marker, float radius, float height = 1.25f);
void move(obj_tag* object, const MATRIX& transform);
void carry(obj_tag* item, obj_tag* agent, int slot);

}  // namespace nf::solo_arena::objective
