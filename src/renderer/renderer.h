#ifndef MENG_RENDERER_
#define MENG_RENDERER_

#include "../utils/strings.h"
#include "../utils/platform.h"
#include "../asset_store/asset_store.h"

global_variable Arena *setup_renderer_arena;
void setup_renderer(void);
void cleanup_renderer(void);

global_variable Arena *draw_frame_arena;
void draw_frame(void);


// the renderer should be able to load textures and models and load them indepenedently
// this should be loaded from the asset store

global_variable b32 windowResizeEvent;

void load_material(String key);
void create_mesh(AssetStore *asset_store, String key);



// TODO: when doing sound
internal void load_sound(String key);

#endif // MENG_RENDERER_

