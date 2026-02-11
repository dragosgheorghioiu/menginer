#include "physics.h"
#include <math.h> // for fminf, fmaxf

b32 physics_check_aabb(AABB a, AABB b) {
  return (a.min[0] <= b.max[0] && a.max[0] >= b.min[0]) &&
         (a.min[1] <= b.max[1] && a.max[1] >= b.min[1]) &&
         (a.min[2] <= b.max[2] && a.max[2] >= b.min[2]);
}

void physics_get_penetration(vec3 dest, AABB a, AABB b) {
  glm_vec3_zero(dest);

  if (!physics_check_aabb(a, b))
    return;

  f32 x_overlap = fminf(a.max[0], b.max[0]) - fmaxf(a.min[0], b.min[0]);
  f32 y_overlap = fminf(a.max[1], b.max[1]) - fmaxf(a.min[1], b.min[1]);
  f32 z_overlap = fminf(a.max[2], b.max[2]) - fmaxf(a.min[2], b.min[2]);

  if (x_overlap < y_overlap && x_overlap < z_overlap) {
    if (a.min[0] < b.min[0])
      dest[0] = -x_overlap;
    else
      dest[0] = x_overlap;
  } else if (y_overlap < x_overlap && y_overlap < z_overlap) {
    if (a.min[1] < b.min[1])
      dest[1] = -y_overlap;
    else
      dest[1] = y_overlap;
  } else {
    if (a.min[2] < b.min[2])
      dest[2] = -z_overlap;
    else
      dest[2] = z_overlap;
  }
}
