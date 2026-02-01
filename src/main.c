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


#include "utils/hash_map.h"
#include "utils/arena.h"
#include "utils/os.h"
#include "utils/platform.h"
#include "utils/strings.h"
#include "asset_store/asset_store.h"
#include "window/glfw.h"
#include "shader_manager/shader_manager.h"
#include "renderer/renderer.h"
#include "renderer/vertex/vertex.h"


#include "utils/hash_map.c"
#include "utils/arena.c"
#include "utils/strings.c"
#include "asset_store/asset_store.c"
#include "window/glfw.c"
#include "shader_manager/shader_manager.c"
#include "renderer/renderer.c"
#include "renderer/vertex/vertex.c"


int main(void) {
  os_init();

  global_asset_store_allocator = arena_alloc();
  global_asset_store = asset_store_init(global_asset_store_allocator);

  setup_window();
  setup_global_shader_compiler();
  setup_renderer();

  loop_window();

  cleanup_renderer();
  cleanup_global_shader_compiler();
  cleanup_window();

  return 0;
}
