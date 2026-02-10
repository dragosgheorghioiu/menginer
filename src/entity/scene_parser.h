#ifndef SCENE_PARSER_H
#define SCENE_PARSER_H

#include "../renderer/camera/camera.h"

typedef struct SceneEntity SceneEntity;
struct SceneEntity {
  String asset_id;
  String mesh_path;
  String texture_path;
  String parent_id;
  vec3 position;
  vec3 rotation;
  vec3 scale;
  b32 has_mesh;
  b32 has_texture;
  b32 has_parent;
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
};

internal SceneFile *load_scene_file(Arena *allocator, const char *file_path);
internal void camera_setup_from_file(Camera *camera, SceneFile *file);

#endif // SCENE_PARSER_H
