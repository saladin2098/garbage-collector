#include "snek_object.h"
#include "stack.h"

vm_t *vm_new(void);

void vm_free(vm_t *vm);

frame_t *vm_new_frame(vm_t *vm);

void vm_frame_push(vm_t *vm, frame_t *frame);

void frame_free(frame_t *frame);

//gc checks reachability instead of counting refs
void vm_track_object(vm_t *vm, snek_object_t *object);

void frame_reference_object(frame_t *frame, snek_object_t *object);

//mark everything the frames point to directly
void mark(vm_t *vm);

//follow refs from marked objects using a gray stack.
//this also handles cycles, like a list containing itself
void trace(vm_t *vm);

//mark the children of containers (vector3, array)
void trace_blacken_object(stack_t *gray_objects, snek_object_t *object);

//mark obj and push it to gray stack, skip if null or already marked
void trace_mark_object(stack_t *gray_objects, snek_object_t *object);

//free unmarked objects, reset the mark on the rest
void sweep(vm_t *vm);

frame_t *vm_frame_pop(vm_t *vm);

void vm_garbage_collector(vm_t *vm);
