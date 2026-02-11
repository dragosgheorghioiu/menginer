#include "entity.h"

inline internal void _aabb_expand(AABB *dest, AABB *src) {
  glm_vec3_minv(dest->min, src->min, dest->min);
  glm_vec3_maxv(dest->max, src->max, dest->max);
}

internal void _entity_update_aabb_upwards(Entity *entity) {
  if (!entity)
    return;

  _aabb_transform(entity->local_aabb, entity->model, &entity->world_aabb);

  Entity *child = entity->first_child;
  while (child != NULL) {
    _aabb_expand(&entity->world_aabb, &child->world_aabb);
    child = child->next_sibling;
  }

  if (entity->parent) {
    _entity_update_aabb_upwards(entity->parent);
  }
}

inline internal void _get_local_matrix(Entity *entity, mat4 dest) {
  glm_mat4_identity(dest);

  glm_translate(dest, entity->position);

  glm_rotate(dest, glm_rad(entity->rotation[0]), (vec3){1.0f, 0.0f, 0.0f});
  glm_rotate(dest, glm_rad(entity->rotation[1]), (vec3){0.0f, 1.0f, 0.0f});
  glm_rotate(dest, glm_rad(entity->rotation[2]), (vec3){0.0f, 0.0f, 1.0f});

  glm_scale(dest, entity->scale);
}

inline internal void _entity_update_matrix(Entity *entity) {
  mat4 local_matrix;
  _get_local_matrix(entity, local_matrix);

  if (entity->parent) {
    glm_mat4_mul(entity->parent->model, local_matrix, entity->model);
  } else {
    glm_mat4_copy(local_matrix, entity->model);
  }

  mat3 n_mat3;
  glm_mat4_pick3(entity->model, n_mat3);
  glm_mat3_inv(n_mat3, n_mat3);
  glm_mat3_transpose(n_mat3);
  glm_mat4_identity(entity->normal);
  glm_mat4_ins3(n_mat3, entity->normal);

  _aabb_transform(entity->local_aabb, entity->model, &entity->world_aabb);

  Entity *child = entity->first_child;
  while (child != NULL) {
    _entity_update_matrix(child);

    _aabb_expand(&entity->world_aabb, &child->world_aabb);

    child = child->next_sibling;
  }
}

internal void entity_init(Entity *entity, vec3 position, vec3 rotation,
                          vec3 scale) {
  glm_vec3_copy(position, entity->position);
  glm_vec3_copy(rotation, entity->rotation);
  glm_vec3_copy(scale, entity->scale);

  entity->parent       = NULL;
  entity->first_child  = NULL;
  entity->next_sibling = NULL;

  _entity_update_matrix(entity);
}

internal void entity_remove_parent(Entity *child) {
  if (!child->parent)
    return;

  Entity *parent = child->parent;
  Entity *prev   = NULL;
  Entity *curr   = parent->first_child;

  while (curr != NULL) {
    if (curr == child) {
      if (prev) {
        prev->next_sibling = child->next_sibling;
      } else {
        parent->first_child = child->next_sibling;
      }
      break;
    }
    prev = curr;
    curr = curr->next_sibling;
  }

  child->parent       = NULL;
  child->next_sibling = NULL;

  _entity_update_matrix(child);
}

internal void entity_add_child(Entity *parent, Entity *child) {
  if (child->parent == parent)
    return;
  if (child == parent)
    return;

  if (child->parent) {
    entity_remove_parent(child);
  }

  child->parent       = parent;
  child->next_sibling = parent->first_child;
  parent->first_child = child;

  _entity_update_matrix(child);

  _entity_update_aabb_upwards(parent);
}

internal void entity_update_global(Entity *entity) {
  _entity_update_matrix(entity);
}

internal void entity_translate(Entity *entity, vec3 velocity) {
  glm_vec3_add(entity->position, velocity, entity->position);
  _entity_update_matrix(entity);
}

internal void entity_rotate(Entity *entity, vec3 delta_rotation) {
  glm_vec3_add(entity->rotation, delta_rotation, entity->rotation);

  // Normalize angles 0-360
  for (int i = 0; i < 3; i++) {
    if (entity->rotation[i] > 360.0f)
      entity->rotation[i] -= 360.0f;
    if (entity->rotation[i] < 0.0f)
      entity->rotation[i] += 360.0f;
  }

  _entity_update_matrix(entity);
}

internal void entity_scale(Entity *entity, vec3 scale_factor) {
  glm_vec3_mul(entity->scale, scale_factor, entity->scale);
  _entity_update_matrix(entity);
}

inline internal void _aabb_transform(AABB local, mat4 model, AABB *dest_world) {
  vec3 center, extent;
  glm_vec3_add(local.max, local.min, center);
  glm_vec3_scale(center, 0.5f, center); // center = (min+max) * 0.5

  glm_vec3_sub(local.max, center, extent); // extent = max - center

  vec3 world_center;
  glm_mat4_mulv3(model, center, 1.0f, world_center);

  vec3 world_extent;
  vec3 axis_x = {fabsf(model[0][0]), fabsf(model[0][1]), fabsf(model[0][2])};
  vec3 axis_y = {fabsf(model[1][0]), fabsf(model[1][1]), fabsf(model[1][2])};
  vec3 axis_z = {fabsf(model[2][0]), fabsf(model[2][1]), fabsf(model[2][2])};

  world_extent[0] = glm_vec3_dot(extent, axis_x);
  world_extent[1] = glm_vec3_dot(extent, axis_y);
  world_extent[2] = glm_vec3_dot(extent, axis_z);

  glm_vec3_sub(world_center, world_extent, dest_world->min);
  glm_vec3_add(world_center, world_extent, dest_world->max);
}

internal void entity_set_scale(Entity *entity, vec3 scale) {
  glm_vec3_copy(scale, entity->scale);
}
