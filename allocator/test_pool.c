//threads allocate at once and fill objects with their own pattern.
//if a pattern changes, an object was handed out twice.
//make check also runs this with tsan and asan

#include "pool.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define THREADS 4
#define OBJS_PER_THREAD 20000
#define ROUNDS 5

typedef struct {
  pool_t *pool;
  int id;
  int use_tcache;
  pthread_barrier_t *barrier;
  int failed;
} arg_t;

static void fill(void *obj, size_t size, unsigned char byte) {
  memset(obj, byte, size);
}

static int check(const void *obj, size_t size, unsigned char byte) {
  const unsigned char *p = obj;
  for (size_t i = 0; i < size; i++) {
    if (p[i] != byte) {
      return 0;
    }
  }
  return 1;
}

static void *worker(void *varg) {
  arg_t *a = varg;
  size_t size = pool_obj_size(a->pool);
  void **objs = malloc(sizeof(void *) * OBJS_PER_THREAD);
  unsigned char pattern = (unsigned char)(0x10 + a->id);

  for (int round = 0; round < ROUNDS; round++) {
    for (int i = 0; i < OBJS_PER_THREAD; i++) {
      objs[i] = a->use_tcache ? pool_alloc_tcache(a->pool)
                              : pool_alloc_locked(a->pool);
      if (objs[i] == NULL) {
        a->failed = 1;
        return NULL;
      }
      fill(objs[i], size, pattern);
    }

    //everyone holds all objects here
    pthread_barrier_wait(a->barrier);

    for (int i = 0; i < OBJS_PER_THREAD; i++) {
      if (!check(objs[i], size, pattern)) {
        a->failed = 1;
      }
    }

    pthread_barrier_wait(a->barrier);

    for (int i = 0; i < OBJS_PER_THREAD; i++) {
      if (a->use_tcache) {
        pool_free_tcache(a->pool, objs[i]);
      } else {
        pool_free_locked(a->pool, objs[i]);
      }
    }
  }

  if (a->use_tcache) {
    pool_thread_flush(a->pool);
  }
  free(objs);
  return NULL;
}

static int run(int use_tcache) {
  pool_t *pool = pool_new(24, 1000);
  if (pool == NULL) {
    return 1;
  }

  pthread_barrier_t barrier;
  pthread_barrier_init(&barrier, NULL, THREADS);
  pthread_t threads[THREADS];
  arg_t args[THREADS];

  for (int t = 0; t < THREADS; t++) {
    args[t] = (arg_t){pool, t, use_tcache, &barrier, 0};
    pthread_create(&threads[t], NULL, worker, &args[t]);
  }

  int failed = 0;
  for (int t = 0; t < THREADS; t++) {
    pthread_join(threads[t], NULL);
    failed |= args[t].failed;
  }

  pthread_barrier_destroy(&barrier);
  pool_destroy(pool);
  return failed;
}

int main(void) {
  int failed = 0;

  if (run(0) != 0) {
    printf("FAIL: pool + global lock\n");
    failed = 1;
  } else {
    printf("ok:   pool + global lock\n");
  }

  if (run(1) != 0) {
    printf("FAIL: pool + thread cache\n");
    failed = 1;
  } else {
    printf("ok:   pool + thread cache\n");
  }

  return failed;
}
