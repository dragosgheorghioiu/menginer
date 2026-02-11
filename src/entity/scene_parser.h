#ifndef SCENE_PARSER_H
#define SCENE_PARSER_H

#include "../renderer/camera/camera.h"

typedef struct SceneLight SceneLight;
struct SceneLight {
  vec3 position;
  vec3 color;
};

typedef struct SceneEntity SceneEntity;
struct SceneEntity {
  String asset_id;
  String mesh_path;
  String texture_path;
  u64 parent_index;
  vec3 position;
  vec3 rotation;
  vec3 scale;
  b32 has_mesh;
  b32 has_texture;
  b32 has_parent;
  String script_path;
  b32 is_static;
  b32 is_trigger;
  vec3 custom_bounds_size;
  b32 has_custom_bounds;
};

typedef struct SceneFile SceneFile;
struct SceneFile {
  SceneEntity *entities;
  u64 entity_count;

  struct {
    enum CameraProjectionType type; // PERSPECTIVE or ORTHOGRAPHIC
    vec3 position;
    f32 yaw;
    f32 pitch;

    f32 fov;
    f32 near_plane;
    f32 far_plane;
    f32 ortho_size;
  } camera;

  SceneLight light;
};

internal SceneFile *load_scene_file(Arena *allocator, const char *file_path);
internal void camera_setup_from_file(Camera *camera, SceneFile *file);

internal i64 find_entity_index(SceneEntity *entities, u64 count, String name);

#endif // SCENE_PARSER_H
