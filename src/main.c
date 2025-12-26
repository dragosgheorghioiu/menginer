// headers
#include "utils/arena.h"
#include "utils/os.h"
#include "utils/platform.h"
#include "utils/strings.h"
#include <stdio.h>

// source
#include "utils/arena.c"
#include "utils/os.c"
#include "utils/strings.c"

int main() {
  os_get_info();
  printf("page_size: %ld\n", os_info.page_size);

  return 0;
}
