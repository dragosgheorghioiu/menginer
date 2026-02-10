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
  globalScene.entities = arena_push_array(arena, Entity, scene->entity_count);
  globalScene.entity_count = scene->entity_count;

  for (u64 i = 0; i < scene->entity_count; ++i) {
    SceneEntity *source = &scene->entities[i];
    Entity *dest        = &globalScene.entities[i];

    dest->asset_id = source->asset_id;

    if (source->has_mesh) {
      dest->mesh_path = str_to_cstr(arena, source->mesh_path);
    } else {
      dest->mesh_path = NULL;
    }

    if (source->has_texture) {
      dest->texture_path = str_to_cstr(arena, source->texture_path);
    } else {
      dest->texture_path = NULL;
    }

    entity_init(dest, source->position, source->rotation, source->scale);
  }
}
