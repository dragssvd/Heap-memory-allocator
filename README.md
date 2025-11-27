# **Custom Heap Memory Manager**

A lightweight implementation of a custom memory allocator replicating the behavior of `malloc`, `calloc`, `realloc`, and `free`.  
The project provides full heap management, integrity checking, fence protection, and page-aligned allocation — all built on top of a simulated `sbrk()` (`custom_sbrk()`).

---

## Overview
This allocator manages its own heap divided into 4096-byte pages.  
Each allocated block is wrapped in **control metadata** and **fences** to detect buffer overflows and memory corruption.  
The system can dynamically grow the heap, validate its internal state, and reset itself to an uninitialized state.

---

## Key Features
- Custom implementations of:
  - `heap_malloc`
  - `heap_calloc`
  - `heap_realloc`
  - `heap_free`
- Optional page-aligned allocation:
  - `heap_malloc_aligned`
  - `heap_calloc_aligned`
  - `heap_realloc_aligned`
- Automatic heap expansion (`custom_sbrk`)
- Fence-based corruption detection
- Pointer classification (`get_pointer_type`)
- Heap integrity validation (`heap_validate`)
- Query for largest allocated block
- Full reset of the heap (`heap_clean`)

---

## Memory Layout
Each user block is stored as:
```
[Control Block][HEAD FENCE][User Data][TAIL FENCE]
```
Fences have fixed content and size to detect off-by-one errors and overflows.
