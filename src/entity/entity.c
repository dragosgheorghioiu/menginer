#include "entity.h"

internal void entity_init(Entity *entity, vec3 position, vec3 rotation,
                          vec3 scale) {
  glm_vec3_copy(position, entity->position);
  glm_vec3_copy(rotation, entity->rotation);
  glm_vec3_copy(scale, entity->scale);

  _entity_update_matrix(entity);
}

inline internal void _entity_update_matrix(Entity *entity) {
    glm_mat4_identity(entity->model);

    glm_translate(entity->model, entity->position);

    glm_rotate(entity->model, glm_rad(entity->rotation[0]), (vec3){1.0f, 0.0f, 0.0f});
    glm_rotate(entity->model, glm_rad(entity->rotation[1]), (vec3){0.0f, 1.0f, 0.0f});
    glm_rotate(entity->model, glm_rad(entity->rotation[2]), (vec3){0.0f, 0.0f, 1.0f});

    glm_scale(entity->model, entity->scale);

    mat3 n_mat3;
    glm_mat4_pick3(entity->model, n_mat3);
    glm_mat3_inv(n_mat3, n_mat3);
    glm_mat3_transpose(n_mat3);
    glm_mat4_identity(entity->normal);
    glm_mat4_ins3(n_mat3, entity->normal);
}

internal void entity_translate(Entity *entity, vec3 velocity) {
  glm_vec3_add(entity->position, velocity, entity->position);

  _entity_update_matrix(entity);
}

internal void entity_rotate(Entity *entity, vec3 delta_rotation) {
  glm_vec3_add(entity->rotation, delta_rotation, entity->rotation);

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
