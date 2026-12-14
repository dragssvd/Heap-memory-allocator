# Custom Heap Memory Allocator in C

[![CI](https://github.com/dragssvd/Heap-memory-allocator/actions/workflows/ci.yml/badge.svg)](https://github.com/dragssvd/Heap-memory-allocator/actions/workflows/ci.yml)

A from-scratch replacement for `malloc`, `calloc`, `realloc` and `free`, plus page-aligned variants.
It manages its own heap on top of an `sbrk`-style primitive and protects every block with
**guard fences** and a **metadata checksum**, so buffer overflows and corrupted bookkeeping are detected instead of silently spreading.
Written in pure C11 with no dependencies.

<p align="center"><img src="docs/heap_timeline.png" width="860" alt="Heap layout after each allocator call"></p>

<sub>The layout above is real output: `make trace` runs the scenario in `tools/heap_trace.c` and prints every block after each call.
It shows first-fit reuse of a hole, the slack left inside a reused block, coalescing of neighbouring free blocks,
padding before a page-aligned block, and memory going back to the OS when the last block is freed.</sub>

## Block anatomy

```
 control block (32 B)                         fence     user data (size B)      fence
┌──────────┬──────────┬──────┬──────────┬────┬────────┬───────────────────────┬────────┐
│ prev  *  │ next  *  │ size │ checksum │free│ # # # #│  pointer returned ──▶ │ # # # #│
└──────────┴──────────┴──────┴──────────┴────┴────────┴───────────────────────┴────────┘
```

Blocks form a doubly linked list in address order. A write one byte before or after the user's buffer
lands in a fence. A stray write into the control block breaks its checksum. `heap_validate()` reports both.

## API

| Function | Behaviour |
|---|---|
| `heap_setup()` / `heap_clean()` | Initialise the heap / return all memory and reset |
| `heap_malloc`, `heap_calloc`, `heap_realloc`, `heap_free` | Standard semantics (`realloc(p, 0)` frees, `realloc(NULL, n)` allocates) |
| `heap_malloc_aligned`, `heap_calloc_aligned`, `heap_realloc_aligned` | User pointer starts on a 4096-byte page boundary |
| `heap_validate()` | `0` OK, `1` fence damaged, `2` heap not initialised, `3` control block corrupted |
| `get_pointer_type(p)` | Classifies any pointer: valid, inside data, inside fences, control block, unallocated, null |
| `heap_get_largest_used_block_size()` | Largest live allocation (0 if the heap is corrupted) |

## Design

- **First fit** over the block list. A reused free block is not split, so a smaller request leaves slack inside it (hatched in the figure).
- **Coalescing** merges a freed block with free neighbours on both sides.
- **Shrinking:** freeing the last block returns the trailing memory with a negative `sbrk`, so an empty heap holds 0 bytes.
- **In-place `realloc`** grows or shrinks into the following free space, or extends the heap when the block is last. It only moves the data when it has to.
- **Aligned allocation** finds the next page boundary that fits and fills the gap before and after the block with free blocks, so padding stays reusable.
- `custom_sbrk()` ([custom_unistd.c](custom_unistd.c)) simulates the program break inside a 64 MB page-aligned arena. It keeps the allocator portable and makes the tests deterministic.

## Testing

```bash
make test       # unit tests + randomized stress tests
make sanitize   # same tests under AddressSanitizer + UndefinedBehaviorSanitizer
make trace      # print the heap layout for the scenario in the figure
```

[tests/test_heap.c](tests/test_heap.c) holds 13 tests (43 checks):
- **Correctness:** pointer classification, fence and checksum corruption detection, hole reuse, coalescing, memory returned to the OS, `calloc` zeroing, `realloc` moving data intact, page alignment.
- **Randomized stress:** 20,000 random `malloc`/`realloc`/`free` operations.
  Every live block holds a known byte pattern, and the whole heap is checked after every step: `heap_validate()`, plus a stricter check that blocks are ordered, linked both ways and never overlap.

CI builds and runs everything with GCC and Clang on Ubuntu.

## Known issues

The allocator code is kept as originally written. Testing it turned up these issues:

- **Aligned allocation, single block:** `heap_malloc_aligned` dereferences NULL when the heap holds exactly one block, because the "first block is free" path is taken without checking that the block is free.
- **Aligned allocation, free remainder:** when the space after a new aligned block is split off, the free remainder is placed without adding the block's data size, so its header lands inside user data.
  Mixed workloads of regular and aligned allocations therefore corrupt the heap, which is why the stress test uses regular allocations only. `heap_validate()` doesn't detect this; the overlap check in the tests does.
- **Alignment of control blocks:** control blocks are packed straight after user data, so they are not always 8-byte aligned. x86-64 and ARM64 tolerate this, but it is undefined behaviour in C, so the sanitizer build disables the alignment check.
- **Limits of the design:** first fit is O(n) with no block splitting, there is one global heap with no lock, and sizes go through `int` casts, which caps a single request at about 64 MB.

---
*Written as a university project at Lodz University of Technology, later extended with tests and tooling.*
