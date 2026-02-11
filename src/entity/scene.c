#include "scene.h"

internal void scene_init(Scene *scene, Entity *entities, u64 entity_count,
                         Camera *camera, SceneLight *light_source) {
  scene->entities     = entities;
  scene->entity_count = entity_count;
  scene->camera       = camera;

  if (light_source) {
    scene->light = *light_source;
  } else {
    glm_vec3_copy((vec3){0.0f, 10.0f, 0.0f}, scene->light.position);
    glm_vec3_copy((vec3){1.0f, 1.0f, 1.0f}, scene->light.color);
  }

  for (u64 i = 0; i < entity_count; ++i) {
    Entity *e = &scene->entities[i];

    if (e->parent == NULL) {
      _entity_update_matrix(e);
    }
  }
}

internal void scene_load_level(Arena *arena, const char *file_path,
                               f32 aspect) {
  arena_clear(arena);

  SceneFile *scene = load_scene_file(arena, file_path);
  if (!scene)
    return;

  globalCamera.type = scene->camera.type;

  if (globalCamera.type == PERSPECTIVE) {
    camera_set_persp_proj(&globalCamera, glm_rad(scene->camera.fov), aspect,
                          scene->camera.near_plane, scene->camera.far_plane);
  } else {
    f32 size = scene->camera.ortho_size;
    camera_set_ortho_proj(&globalCamera, -size * aspect, size * aspect, -size,
                          size, scene->camera.near_plane,
                          scene->camera.far_plane);
  }

  glm_vec3_copy(scene->camera.position, globalCamera.position);
  globalCamera.yaw   = scene->camera.yaw;
  globalCamera.pitch = scene->camera.pitch;

  globalCamera.world_up[0] = 0.0f;
  globalCamera.world_up[1] = 1.0f;
  globalCamera.world_up[2] = 0.0f;

  camera_update_vectors(&globalCamera);
  _camera_update_view_proj(&globalCamera);

  glm_vec3_copy(scene->light.position, globalScene.light.position);
  glm_vec3_copy(scene->light.color, globalScene.light.color);

  globalScene.entities = arena_push_array(arena, Entity, scene->entity_count);
  globalScene.entity_count = scene->entity_count;

  for (u64 i = 0; i < scene->entity_count; ++i) {
    SceneEntity *source = &scene->entities[i];
    Entity *dest        = &globalScene.entities[i];

    dest->asset_id = source->asset_id;
    dest->mesh_path =
        source->has_mesh ? str_to_cstr(arena, source->mesh_path) : NULL;
    dest->texture_path =
        source->has_texture ? str_to_cstr(arena, source->texture_path) : NULL;

    dest->is_static         = source->is_static;
    dest->is_trigger        = source->is_trigger;

    dest->has_custom_bounds = source->has_custom_bounds;
    if (dest->has_custom_bounds) {
        vec3 half_size;
        glm_vec3_scale(source->custom_bounds_size, 0.5f, half_size);

        glm_vec3_negate_to(half_size, dest->local_aabb.min);
        glm_vec3_copy(half_size, dest->local_aabb.max);
    }

    dest->parent       = NULL;
    dest->first_child  = NULL;
    dest->next_sibling = NULL;

    dest->script_path = str_to_cstr(arena, source->script_path);
    dest->script_ref  = LUA_NOREF;

    entity_init(dest, source->position, source->rotation, source->scale);
  }

  for (u64 i = 0; i < scene->entity_count; ++i) {
    SceneEntity *source = &scene->entities[i];

    if (source->has_parent && source->parent_index >= 0 &&
        source->parent_index < (i64)scene->entity_count) {

      Entity *child  = &globalScene.entities[i];
      Entity *parent = &globalScene.entities[source->parent_index];

      if (child != parent) {
        entity_add_child(parent, child);
      }
    }
  }
}
