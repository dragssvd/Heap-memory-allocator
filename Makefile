CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -O2 -g
SRC      = heap.c custom_unistd.c

.PHONY: all test sanitize trace clean
all: test

build/test_heap: $(SRC) tests/test_heap.c heap.h custom_unistd.h
	@mkdir -p build
	$(CC) $(CFLAGS) -I. $(SRC) tests/test_heap.c -o $@

test: build/test_heap
	./build/test_heap

# AddressSanitizer + UndefinedBehaviorSanitizer (alignment check off: see README, "Known limitations")
sanitize:
	@mkdir -p build
	$(CC) -std=c11 -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize=alignment -fno-sanitize-recover=all \
	    -I. $(SRC) tests/test_heap.c -o build/test_heap_san
	./build/test_heap_san

# Prints the heap layout after each step of a small scenario (data for docs/heap_timeline.png)
trace:
	@mkdir -p build
	$(CC) $(CFLAGS) -I. $(SRC) tools/heap_trace.c -o build/heap_trace
	./build/heap_trace

clean:
	rm -rf build
