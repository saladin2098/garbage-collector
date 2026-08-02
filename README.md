# garbage-collector
this is education repo to learn memory management in C

### Memory Management

in this project I learned 

- Memory Layout
- Memory Allocation
- Memory Deallocation
- Memory Leak
- Reference Counting
- Mark and Sweep
- Garbage Collection

### Compiling the code

To run the code you need to have a C compiler, clang-format installed on your machine.

### Running tests

- To compile the code and run all tests, you can use the following command:

```bash
make test
```

- To compile the code and run mark and sweep tests, you can use the following
command:

```bash
make test-mas
```

- To compile the code and run all other tests, you can use the following
command:

```bash
make test-src
```


### Thread-safe object allocator (`allocator/`)

A fixed-size pool allocator for VM objects (`snek_object_t`), with two
thread-safe variants, benchmarked against glibc `malloc`:

- **pool + global lock**: one free list protected by a single mutex.
- **pool + thread cache**: each thread keeps a private free list and only takes
  the global lock to move batches of 64 objects (the idea behind glibc tcache
  and jemalloc/tcmalloc thread caches).

```bash
cd allocator
make check   # correctness test, also under ThreadSanitizer and AddressSanitizer
make bench   # throughput benchmark
```

Results on a 4-core machine (glibc 2.35, gcc 11.4, `-O2`); 32-byte objects,
each thread allocates 128 objects then frees them, 20M ops per thread, median
of 5 runs, in millions of alloc+free operations per second:

| allocator           | 1 thread | 2 threads | 4 threads | 8 threads |
|---------------------|---------:|----------:|----------:|----------:|
| glibc malloc        |     81.6 |     137.8 |     189.9 |     171.6 |
| pool + global lock  |     58.2 |      15.6 |      13.1 |      12.0 |
| pool + thread cache |    353.0 |     572.9 |     744.4 |     747.1 |

The single-lock pool gets *slower* as threads are added: every operation
contends on one mutex, so its cache line bounces between cores. The
thread-cache pool touches shared state once per 64 operations and scales with
cores until the machine runs out of them (8 threads on 4 cores).

Caveats: this pattern is the best case for a pool, since each thread frees
its own objects. The pool also serves only one size, adds no per-object
header, and never returns memory to the OS. glibc `malloc` is a general-purpose
allocator, so the comparison shows what specialization buys, not that the pool
is a better malloc.
