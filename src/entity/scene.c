#include "scene.h"

internal void scene_init(Scene *scene, Entity *entities, u64 entity_count,
                         Camera *camera, LightSource *light_source) {
  scene->entities     = entities;
  scene->entity_count = entity_count;
  scene->camera       = camera;

  if (light_source) {
    scene->light_source = *light_source;
  } else {
    glm_vec3_copy((vec3){0.0f, 10.0f, 0.0f}, scene->light_source.position);
    glm_vec3_copy((vec3){1.0f, 1.0f, 1.0f}, scene->light_source.color);
  }

  for (u64 i = 0; i < entity_count; ++i) {
    Entity *e = &scene->entities[i];

    if (e->parent == NULL) {
      _entity_update_matrix(e);
    }
  }
}
