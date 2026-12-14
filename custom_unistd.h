#ifndef CUSTOM_UNISTD_H
#define CUSTOM_UNISTD_H
#include <stddef.h>
#include <stdint.h>

/*
 * Simulated sbrk(): moves the "program break" inside a fixed, page-aligned arena.
 * Returns the previous break, or NULL when the request would leave the arena.
 * The original course provided its own version of this file; this one lets the
 * allocator build and be tested anywhere.
 */
#define CUSTOM_HEAP_LIMIT (64u * 1024u * 1024u)

void *custom_sbrk(intptr_t delta);

/* Test helpers */
size_t custom_sbrk_get_reserved_memory(void);

#endif
