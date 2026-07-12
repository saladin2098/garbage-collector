CC = cc
CFLAGS = -O2 -Wall -Wextra -pthread -I../mark_and_sweep
OUT = ../out

all: $(OUT)/bench $(OUT)/test_pool

$(OUT)/bench: bench.c pool.c pool.h
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) bench.c pool.c -o $@

$(OUT)/test_pool: test_pool.c pool.c pool.h
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) test_pool.c pool.c -o $@

#run test normally, then with tsan and asan
check: $(OUT)/test_pool
	$(OUT)/test_pool
	$(CC) -O1 -g -Wall -pthread -fsanitize=thread test_pool.c pool.c -o $(OUT)/test_pool_tsan
	#setarch -R because tsan breaks with high aslr on new kernels
	setarch $$(uname -m) -R $(OUT)/test_pool_tsan
	$(CC) -O1 -g -Wall -pthread -fsanitize=address test_pool.c pool.c -o $(OUT)/test_pool_asan
	$(OUT)/test_pool_asan

bench: $(OUT)/bench
	$(OUT)/bench

clean:
	rm -f $(OUT)/bench $(OUT)/test_pool $(OUT)/test_pool_tsan $(OUT)/test_pool_asan

.PHONY: all check bench clean
