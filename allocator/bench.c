//benchmark: malloc vs locked pool vs tcache pool.
//each thread allocs WINDOW objects, writes them, frees them all
//(similar to short lived objects getting swept)
//
//usage: ./bench [ops_per_thread_millions] [repetitions]

#define _GNU_SOURCE
#include "../mark_and_sweep/snek_object.h"
#include "pool.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define WINDOW 128
#define MAX_THREADS 64

typedef enum { MODE_MALLOC, MODE_LOCKED, MODE_TCACHE } mode_t_;

static const char *mode_names[] = {"glibc malloc", "pool + global lock",
                                   "pool + thread cache"};

typedef struct {
  mode_t_ mode;
  pool_t *pool;
  size_t obj_size;
  size_t rounds;
  pthread_barrier_t *barrier;
  uint64_t checksum;
} worker_arg_t;

static inline void *do_alloc(worker_arg_t *a) {
  switch (a->mode) {
  case MODE_MALLOC:
    return malloc(a->obj_size);
  case MODE_LOCKED:
    return pool_alloc_locked(a->pool);
  default:
    return pool_alloc_tcache(a->pool);
  }
}

static inline void do_free(worker_arg_t *a, void *p) {
  switch (a->mode) {
  case MODE_MALLOC:
    free(p);
    break;
  case MODE_LOCKED:
    pool_free_locked(a->pool, p);
    break;
  default:
    pool_free_tcache(a->pool, p);
    break;
  }
}

static void *worker(void *arg) {
  worker_arg_t *a = arg;
  void *slots[WINDOW];
  uint64_t sum = 0;

  pthread_barrier_wait(a->barrier);

  for (size_t r = 0; r < a->rounds; r++) {
    for (size_t i = 0; i < WINDOW; i++) {
      uint64_t *p = do_alloc(a);
      if (p == NULL) {
        fprintf(stderr, "allocation failed\n");
        exit(1);
      }
      p[0] = r + i; //write to it like a real object
      slots[i] = p;
    }
    for (size_t i = 0; i < WINDOW; i++) {
      sum += *(uint64_t *)slots[i];
      do_free(a, slots[i]);
    }
    //so compiler doesnt remove malloc/free
    __asm__ volatile("" : : "r"(slots) : "memory");
  }

  if (a->mode == MODE_TCACHE) {
    pool_thread_flush(a->pool);
  }
  a->checksum = sum;
  return NULL;
}

static double now_sec(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

//returns million ops/sec (alloc + free)
static double run_once(mode_t_ mode, int nthreads, size_t ops_per_thread) {
  size_t obj_size = sizeof(snek_object_t);
  pool_t *pool = pool_new(obj_size, 4096);
  if (pool == NULL) {
    fprintf(stderr, "pool_new failed\n");
    exit(1);
  }

  size_t rounds = ops_per_thread / (2 * WINDOW);
  pthread_barrier_t barrier;
  pthread_barrier_init(&barrier, NULL, nthreads + 1);

  pthread_t threads[MAX_THREADS];
  worker_arg_t args[MAX_THREADS];
  for (int t = 0; t < nthreads; t++) {
    args[t] = (worker_arg_t){mode, pool, obj_size, rounds, &barrier, 0};
    pthread_create(&threads[t], NULL, worker, &args[t]);
  }

  pthread_barrier_wait(&barrier); //start all workers
  double start = now_sec();
  for (int t = 0; t < nthreads; t++) {
    pthread_join(threads[t], NULL);
  }
  double elapsed = now_sec() - start;

  pthread_barrier_destroy(&barrier);
  pool_destroy(pool);

  double total_ops = (double)rounds * 2 * WINDOW * nthreads;
  return total_ops / elapsed / 1e6;
}

static int cmp_double(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}

int main(int argc, char **argv) {
  size_t ops_millions = argc > 1 ? strtoul(argv[1], NULL, 10) : 20;
  int reps = argc > 2 ? atoi(argv[2]) : 5;
  if (reps < 1 || reps > 101) {
    reps = 5;
  }
  size_t ops_per_thread = ops_millions * 1000000;
  int thread_counts[] = {1, 2, 4, 8};
  int nconfigs = sizeof(thread_counts) / sizeof(thread_counts[0]);

  printf("object size: %zu bytes (sizeof(snek_object_t)), window: %d, "
         "%zuM ops/thread, median of %d runs\n",
         sizeof(snek_object_t), WINDOW, ops_millions, reps);
  printf("throughput in Mops/s (higher is better)\n\n");
  printf("%-22s", "allocator");
  for (int c = 0; c < nconfigs; c++) {
    printf("%6d thr", thread_counts[c]);
  }
  printf("\n");

  for (int m = MODE_MALLOC; m <= MODE_TCACHE; m++) {
    printf("%-22s", mode_names[m]);
    for (int c = 0; c < nconfigs; c++) {
      double results[101];
      for (int r = 0; r < reps; r++) {
        results[r] = run_once((mode_t_)m, thread_counts[c], ops_per_thread);
      }
      qsort(results, reps, sizeof(double), cmp_double);
      printf("%10.1f", results[reps / 2]);
      fflush(stdout);
    }
    printf("\n");
  }

  return 0;
}
