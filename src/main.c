#include "utils/arena.h"
#include "utils/os.h"
#include "utils/platform.h"
#include "utils/strings.h"
#include "renderer/vulkan/vk.h"
#include "window/glfw.h"

#include "utils/arena.c"
#include "utils/os.c"
#include "utils/strings.c"
#include "renderer/vulkan/vk.c"
#include "window/glfw.c"

int main(void) {
  os_get_info();

  setup_window();
  setup_renderer();

  loop_window();

  cleanup_renderer();
  cleanup_window();

  return 0;
}
