#ifndef MENG_RENDERER_
#define MENG_RENDERER_

#include "../asset_store/asset_store.h"
#include "../utils/platform.h"
#include "../utils/strings.h"

global_variable Arena *setup_renderer_arena;
void setup_renderer(void);
void cleanup_renderer(void);

global_variable Arena *draw_frame_arena;
internal void draw_frame(void);

// the renderer should be able to load textures and models and load them
// indepenedently this should be loaded from the asset store

global_variable b32 windowResizeEvent;

internal void load_mesh(AssetStore *asset_store, String key, Entity *entity);

// TODO: when doing sound
internal void load_sound(String key);
b32 entity_is_in_frustum(Entity *entity, Frustum *cam_frustum);

#endif // MENG_RENDERER_
