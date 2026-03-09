#pragma once

#include "stack.h"

//mark and sweep gc: mark everything reachable from the frames,
//then sweep (free) the rest. handles cycles, but stops the world

//the vm
typedef struct VirtualMachine {
  stack_t *frames;
  stack_t *objects;
} vm_t;

//separate frame type so its harder to mix things up
typedef struct StackFrame {
  stack_t *references;
} frame_t;
