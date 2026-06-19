#pragma once

#include <stddef.h>

//fixed size pool allocator for snek_object_t.
//freed objects go on a free list stored inside the object itself,
//new ones are cut from big chunks.
//
//two thread safe versions to compare:
// locked: one global list + one mutex
// tcache: per thread list, lock only to move a batch (like glibc tcache)

typedef struct pool pool_t;

//chunk_objs = how many objects per chunk
pool_t *pool_new(size_t obj_size, size_t chunk_objs);

//frees all chunks, threads must flush and stop first
void pool_destroy(pool_t *pool);

void *pool_alloc_locked(pool_t *pool);
void pool_free_locked(pool_t *pool, void *obj);

void *pool_alloc_tcache(pool_t *pool);
void pool_free_tcache(pool_t *pool, void *obj);

//give cached objects back, call before thread exits
void pool_thread_flush(pool_t *pool);

//size after alignment rounding
size_t pool_obj_size(const pool_t *pool);
