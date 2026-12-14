#include "custom_unistd.h"

static _Alignas(4096) unsigned char arena[CUSTOM_HEAP_LIMIT];
static size_t brk_offset = 0;

void *custom_sbrk(intptr_t delta)
{
    if (delta < 0 && (size_t)(-delta) > brk_offset) return NULL;
    if (delta > 0 && brk_offset + (size_t)delta > CUSTOM_HEAP_LIMIT) return NULL;
    void *old = arena + brk_offset;
    brk_offset += delta;
    return old;
}

size_t custom_sbrk_get_reserved_memory(void) { return brk_offset; }
