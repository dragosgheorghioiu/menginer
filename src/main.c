#include "utils/os.c"
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"
#undef STB_IMAGE_IMPLEMENTATION

#include "third_party/volk/volk.c"
#include "third_party/volk/volk.h"

#include "third_party/cglm/include/cglm/cglm.h"
#define CGLM_FORCE_DEPTH_ZERO_TO_ONE

#include "third_party/glfw/include/GLFW/glfw3.h"


#include "utils/arena.h"
#include "utils/os.h"
#include "utils/platform.h"
#include "utils/strings.h"
#include "renderer/vulkan/vk.h"
#include "window/glfw.h"
#include "shader_manager/shader_manager.h"
#include "renderer/vertex/vertex.h"


#include "utils/arena.c"
#include "utils/strings.c"
#include "renderer/vulkan/vk.c"
#include "window/glfw.c"
#include "shader_manager/shader_manager.c"
#include "renderer/vertex/vertex.c"


int main(void) {
  os_init();

  ArenaTemp scratch_arena = arena_get_scratch(NULL, 0);

  load_obj_file(scratch_arena.arena, "./src/assets/models/viking_room.obj");

  arena_release_scratch(&scratch_arena);

  // setup_window();
  // setup_global_shader_compiler();
  // setup_renderer();
  //
  // loop_window();
  //
  // cleanup_renderer();
  // cleanup_global_shader_compiler();
  // cleanup_window();

  return 0;
}
