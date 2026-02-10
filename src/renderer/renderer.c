#include "renderer.h"

#include "vulkan/vk.c"

b32 entity_is_in_frustum(Entity *entity, Frustum *cam_frustum) {
  for (int i = 0; i < 6; i++) {
    Plane *p = &cam_frustum->planes[i];

    vec3 p_vertex;
    p_vertex[0] = (p->normal[0] >= 0) ? entity->world_aabb.max[0]
                                      : entity->world_aabb.min[0];
    p_vertex[1] = (p->normal[1] >= 0) ? entity->world_aabb.max[1]
                                      : entity->world_aabb.min[1];
    p_vertex[2] = (p->normal[2] >= 0) ? entity->world_aabb.max[2]
                                      : entity->world_aabb.min[2];

    float dist = (p->normal[0] * p_vertex[0]) + (p->normal[1] * p_vertex[1]) +
                 (p->normal[2] * p_vertex[2]) + p->distance;

    if (dist < 0.0f) {
      return 0;
    }
  }
  return 1;
}
