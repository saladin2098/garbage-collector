#include "pool.h"

#include <pthread.h>
#include <stdlib.h>

#define POOL_ALIGN 16
//how many objects move per lock
#define TCACHE_BATCH 64
//above this we give a batch back
#define TCACHE_MAX (2 * TCACHE_BATCH)

typedef struct free_node {
  struct free_node *next;
} free_node_t;

typedef struct chunk {
  struct chunk *next;
} chunk_t;

struct pool {
  size_t obj_size;
  size_t chunk_objs;
  pthread_mutex_t lock; //guards free_list and chunks
  free_node_t *free_list;
  chunk_t *chunks;
};

//tagged with pool so we dont mix objects between pools
typedef struct tcache {
  pool_t *pool;
  free_node_t *head;
  size_t count;
} tcache_t;

static __thread tcache_t tcache;

static size_t round_up(size_t n, size_t align) {
  return (n + align - 1) / align * align;
}

pool_t *pool_new(size_t obj_size, size_t chunk_objs) {
  if (chunk_objs == 0) {
    return NULL;
  }

  pool_t *pool = malloc(sizeof(pool_t));
  if (pool == NULL) {
    return NULL;
  }

  if (obj_size < sizeof(free_node_t)) {
    obj_size = sizeof(free_node_t);
  }
  pool->obj_size = round_up(obj_size, POOL_ALIGN);
  pool->chunk_objs = chunk_objs;
  pool->free_list = NULL;
  pool->chunks = NULL;

  if (pthread_mutex_init(&pool->lock, NULL) != 0) {
    free(pool);
    return NULL;
  }

  return pool;
}

void pool_destroy(pool_t *pool) {
  if (pool == NULL) {
    return;
  }

  chunk_t *chunk = pool->chunks;
  while (chunk != NULL) {
    chunk_t *next = chunk->next;
    free(chunk);
    chunk = next;
  }

  pthread_mutex_destroy(&pool->lock);
  free(pool);
}

size_t pool_obj_size(const pool_t *pool) { return pool->obj_size; }

//add a new chunk to the free list. hold the lock! returns 0 if ok
static int refill_locked(pool_t *pool) {
  //header takes first 16 bytes so objects stay aligned
  size_t header = round_up(sizeof(chunk_t), POOL_ALIGN);
  char *mem = aligned_alloc(POOL_ALIGN,
                            header + pool->obj_size * pool->chunk_objs);
  if (mem == NULL) {
    return -1;
  }

  chunk_t *chunk = (chunk_t *)mem;
  chunk->next = pool->chunks;
  pool->chunks = chunk;

  char *objs = mem + header;
  for (size_t i = 0; i < pool->chunk_objs; i++) {
    free_node_t *node = (free_node_t *)(objs + i * pool->obj_size);
    node->next = pool->free_list;
    pool->free_list = node;
  }

  return 0;
}

//version 1: global lock

void *pool_alloc_locked(pool_t *pool) {
  pthread_mutex_lock(&pool->lock);

  if (pool->free_list == NULL && refill_locked(pool) != 0) {
    pthread_mutex_unlock(&pool->lock);
    return NULL;
  }

  free_node_t *node = pool->free_list;
  pool->free_list = node->next;

  pthread_mutex_unlock(&pool->lock);
  return node;
}

void pool_free_locked(pool_t *pool, void *obj) {
  if (obj == NULL) {
    return;
  }

  free_node_t *node = obj;

  pthread_mutex_lock(&pool->lock);
  node->next = pool->free_list;
  pool->free_list = node;
  pthread_mutex_unlock(&pool->lock);
}

//version 2: thread cache

static tcache_t *get_tcache(pool_t *pool) {
  if (tcache.pool != pool) {
    //switched pools, return old objects first
    if (tcache.pool != NULL) {
      pool_thread_flush(tcache.pool);
    }
    tcache.pool = pool;
    tcache.head = NULL;
    tcache.count = 0;
  }
  return &tcache;
}

void *pool_alloc_tcache(pool_t *pool) {
  tcache_t *tc = get_tcache(pool);

  if (tc->head == NULL) {
    //cache empty, grab a batch
    pthread_mutex_lock(&pool->lock);
    for (size_t i = 0; i < TCACHE_BATCH; i++) {
      if (pool->free_list == NULL && refill_locked(pool) != 0) {
        break;
      }
      free_node_t *node = pool->free_list;
      pool->free_list = node->next;
      node->next = tc->head;
      tc->head = node;
      tc->count++;
    }
    pthread_mutex_unlock(&pool->lock);

    if (tc->head == NULL) {
      return NULL; //out of memory
    }
  }

  free_node_t *node = tc->head;
  tc->head = node->next;
  tc->count--;
  return node;
}

void pool_free_tcache(pool_t *pool, void *obj) {
  if (obj == NULL) {
    return;
  }

  tcache_t *tc = get_tcache(pool);
  free_node_t *node = obj;
  node->next = tc->head;
  tc->head = node;
  tc->count++;

  if (tc->count > TCACHE_MAX) {
    //too many cached, give one batch back so other threads can use it
    free_node_t *first = tc->head;
    free_node_t *last = first;
    for (size_t i = 1; i < TCACHE_BATCH; i++) {
      last = last->next;
    }
    tc->head = last->next;
    tc->count -= TCACHE_BATCH;

    pthread_mutex_lock(&pool->lock);
    last->next = pool->free_list;
    pool->free_list = first;
    pthread_mutex_unlock(&pool->lock);
  }
}

void pool_thread_flush(pool_t *pool) {
  if (tcache.pool != pool || tcache.head == NULL) {
    return;
  }

  free_node_t *first = tcache.head;
  free_node_t *last = first;
  while (last->next != NULL) {
    last = last->next;
  }

  pthread_mutex_lock(&pool->lock);
  last->next = pool->free_list;
  pool->free_list = first;
  pthread_mutex_unlock(&pool->lock);

  tcache.head = NULL;
  tcache.count = 0;
}
