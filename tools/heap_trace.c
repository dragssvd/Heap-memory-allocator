/* Runs a short allocation scenario and prints the heap layout after every step
 * (one line per segment: step, label, kind, offset, length). Used to draw docs/heap_timeline.png. */
#include <stdio.h>
#include "../heap.h"

extern struct memory_manager_t memory_manager;
#define HDR ((long)sizeof(struct memory_chunk_t))

static void dump(int step, const char *label) {
    char *base = memory_manager.memory_start;
    long end = (long)memory_manager.memory_size;
    printf("%d|%s|end|0|%ld\n", step, label, end);
    for (struct memory_chunk_t *c = memory_manager.first_memory_chunk; c; c = c->next) {
        long o = (char *)c - base;
        long next = c->next ? (char *)c->next - base : end;
        printf("%d|%s|header|%ld|%ld\n", step, label, o, HDR);
        if (c->free) { printf("%d|%s|free|%ld|%ld\n", step, label, o + HDR, next - o - HDR); continue; }
        printf("%d|%s|fence|%ld|%d\n", step, label, o + HDR, FENCE);
        printf("%d|%s|data|%ld|%ld\n", step, label, o + HDR + FENCE, (long)c->size);
        printf("%d|%s|fence|%ld|%d\n", step, label, o + HDR + FENCE + (long)c->size, FENCE);
        long used = o + HDR + 2 * FENCE + (long)c->size;
        if (next > used) printf("%d|%s|slack|%ld|%ld\n", step, label, used, next - used);
    }
}

int main(void) {
    int s = 0;
    heap_setup();
    void *a = heap_malloc(900);           dump(s++, "A = malloc(900)");
    void *b = heap_malloc(1500);          dump(s++, "B = malloc(1500)");
    void *c = heap_malloc(700);           dump(s++, "C = malloc(700)");
    heap_free(b);                         dump(s++, "free(B): hole in the middle");
    void *d = heap_malloc(1000);          dump(s++, "D = malloc(1000): first fit reuses hole");
    void *e = heap_malloc_aligned(600);   dump(s++, "E = malloc_aligned(600): page boundary");
    heap_free(a);                         dump(s++, "free(A)");
    heap_free(d);                         dump(s++, "free(D): coalesces with A");
    heap_free(e);                         dump(s++, "free(E): trailing memory returned");
    heap_free(c);                         dump(s++, "free(C): heap empty");
    heap_clean();
    return 0;
}
