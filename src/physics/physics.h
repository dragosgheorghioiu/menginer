#ifndef MENG_COLLISIONS_
#define MENG_COLLISIONS_

#include "../entity/entity.h"

b32 physics_check_aabb(AABB a, AABB b);
void physics_get_penetration(vec3 dest, AABB a, AABB b);

#endif // MENG_COLLISIONS_
