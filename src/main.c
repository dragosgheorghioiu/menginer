#include "utils/os.c"
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"
#undef STB_IMAGE_IMPLEMENTATION

#include "third_party/volk/volk.c"
#include "third_party/volk/volk.h"

#include "third_party/cglm/include/cglm/cglm.h"
#define CGLM_FORCE_DEPTH_ZERO_TO_ONE

#include "third_party/glfw/include/GLFW/glfw3.h"

#define XXH_INLINE_ALL
#define XXH_STATIC_LINKING_ONLY
#include "third_party/xxHash/xxhash.h"
#undef XXH_INLINE_ALL
#undef XXH_STATIC_LINKING_ONLY

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#include "asset_store/asset_store.h"
#include "entity/entity.h"
#include "entity/scene.h"
#include "entity/scene_parser.h"
#include "physics/physics.h"
#include "entity/script_engine.h"
#include "renderer/camera/camera.h"
#include "renderer/renderer.h"
#include "renderer/vertex/vertex.h"
#include "shader_manager/shader_manager.h"
#include "utils/arena.h"
#include "utils/hash_map.h"
#include "utils/os.h"
#include "utils/platform.h"
#include "utils/strings.h"
#include "window/input.h"
#include "window/window.h"

#include "asset_store/asset_store.c"
#include "entity/entity.c"
#include "entity/scene.c"
#include "entity/scene_parser.c"
#include "physics/physics.c"
#include "entity/script_engine.c"
#include "renderer/camera/camera.c"
#include "renderer/renderer.c"
#include "renderer/vertex/vertex.c"
#include "shader_manager/shader_manager.c"
#include "utils/arena.c"
#include "utils/hash_map.c"
#include "utils/strings.c"
#include "window/input.c"
#include "window/window.c"

int main(void) {
  os_init();

  globalAssetStoreAllocator = arena_alloc();
  asset_store_init(globalAssetStoreAllocator, &globalAssetStore);

  globalInputEventsAllocator = arena_alloc();
  input_event_queue_init(globalInputEventsAllocator, &globalInputEvents);

  f64 last_frame_time = (f64)precision_timer;

  script_init();
  setup_window();
  setup_global_shader_compiler();
  setup_renderer();

  for (; !windowShouldClose;) {
    u64 curr_frame_time = os_now_microseconds();
    u64 dt_us           = curr_frame_time - last_frame_time;
    last_frame_time     = curr_frame_time;
    f64 dt              = (f64)dt_us / 1000000.0;

    process_input(dt);
    for (u32 i = 0; i < globalScene.entity_count; ++i) {
      script_update_entity(&globalScene.entities[i], dt);
    }
    // TODO: later when working on engine stuff
    // update();
    draw_frame();
  }

  script_cleanup();
  cleanup_renderer();
  cleanup_global_shader_compiler();
  cleanup_window();

  return 0;
}
