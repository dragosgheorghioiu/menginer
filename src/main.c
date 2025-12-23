#include <stdio.h>
// headers
#include "utils/arena.h"
#include "utils/os.h"
#include "utils/platform.h"

// source
#include "utils/arena.c"
#include "utils/os.c"

int* func1(Arena *a)
{
    int *nums = arena_push_array(a, i32, 5);
    nums[0]   = 2;
    nums[1]   = 2;
    nums[2]   = 3;
    nums[3]   = 3;
    nums[4]   = 3;
    nums[5]   = 4;

    return nums;
}

void func2(int *arr)
{
  for (int i = 0; i < 5; ++i) 
  {
    printf("%d ", arr[i]);
  }

  printf("\n");
}

int main()
{
    Arena a = arena_init();
    
    int *arr = func1(&a);
    func2(arr);

    arena_release(&a);

    return 0;
}
