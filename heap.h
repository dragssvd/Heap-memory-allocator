//
// Created by Drags on 16.11.2021.
//

#ifndef PROJECT1_HEAP_H
#define PROJECT1_HEAP_H
#include <stdio.h>
#include <string.h>
#include "custom_unistd.h"
#define FENCE 4



enum pointer_type_t
        {
    pointer_null,
    pointer_heap_corrupted,
    pointer_control_block,
    pointer_inside_fences,
    pointer_inside_data_block,
    pointer_unallocated,
    pointer_valid
        };

struct memory_manager_t
        {
    int init;
    void *memory_start;
    size_t memory_size;
    struct memory_chunk_t *first_memory_chunk;
        };

union ptr_sum
        {
    struct memory_chunk_t *ptr;
    char byte[8];
        };


struct memory_chunk_t
        {
    struct memory_chunk_t* prev;
    struct memory_chunk_t* next;
    size_t size;
    int checksum;
    int free;
        };

int check_sum(struct memory_chunk_t* chunk);
void count_sum(struct memory_chunk_t* chunk);

int heap_setup(void);
void heap_clean(void);
int heap_validate(void);

void  heap_free(void* memblock);

void* heap_malloc(size_t size);
void* heap_calloc(size_t number, size_t size);
void* heap_realloc(void* memblock, size_t count);

void* heap_malloc_aligned(size_t count);
void* heap_calloc_aligned(size_t number, size_t size);
void* heap_realloc_aligned(void* memblock, size_t size);

enum pointer_type_t get_pointer_type(const void* const pointer);

size_t   heap_get_largest_used_block_size(void);

#endif //PROJECT1_HEAP_H
