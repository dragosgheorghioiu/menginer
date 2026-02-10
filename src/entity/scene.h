#ifndef MENG_SCENE_
#define MENG_SCENE_

#include "../renderer/camera/camera.h"

typedef struct LightSource LightSource;
struct LightSource {
  vec3 position;
  vec3 color;
};

typedef struct Scene Scene;
struct Scene {
  Entity *entities;
  u64 entity_count;

  Camera *camera;

  LightSource light_source;
};

internal void scene_init(Scene *scene, Entity *entities, u64 entity_count,
                         Camera *camera, LightSource *light_source);

internal void scene_load_level(Arena *arena, const char *file_path, f32 aspect);

global_variable Scene globalScene;

#endif // MENG_SCENE_
