#include <stdio.h>
// headers
#include "utils/arena.h"
#include "utils/os.h"
#include "utils/platform.h"
#include "utils/strings.h"

// source
#include "utils/arena.c"
#include "utils/os.c"
#include "utils/strings.c"

int main()
{
    Arena a = arena_init();
    arena_release(&a);

    return 0;
}
