#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

bool is_on_stack(void *ptr) {
  void *stack_top = __builtin_frame_address(0);
  uintptr_t stack_top_addr = (uintptr_t)stack_top;
  uintptr_t ptr_addr = (uintptr_t)ptr;

  //allow 1024 bytes in both directions
  uintptr_t threshold = 1024;

  //is ptr near the current stack frame?
  bool is_on_stack = ptr_addr >= (stack_top_addr - threshold) &&
                     ptr_addr <= (stack_top_addr + threshold);

  return is_on_stack;
}

//heap array with first size multiples of multiplier, null if malloc fails
int *allocate_scallar_list(int size, int multiplier) {
  int *list = (int *)malloc(size * sizeof(int));

  if (list == NULL) {
    return NULL;
  }

  for (int i = 0; i < size; i++) {
    list[i] = i * multiplier;
  }

  return list;
}
