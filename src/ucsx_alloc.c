#include "ucsx/ucsx_alloc.h"

#ifndef UCSX_NO_LIBC_ALLOC
#include <stdlib.h>

static void* ucsx_default_alloc(void* user, size_t size) {
    (void)user;
    return malloc(size);
}

static void* ucsx_default_realloc(void* user, void* pointer, size_t size) {
    (void)user;
    return realloc(pointer, size);
}

static void ucsx_default_free(void* user, void* pointer) {
    (void)user;
    free(pointer);
}
#else
/* No C library allocator is referenced in this build. */
static void* ucsx_default_alloc(void* user, size_t size) {
    (void)user;
    (void)size;
    return NULL;
}

static void* ucsx_default_realloc(void* user, void* pointer, size_t size) {
    (void)user;
    (void)pointer;
    (void)size;
    return NULL;
}

static void ucsx_default_free(void* user, void* pointer) {
    (void)user;
    (void)pointer;
}
#endif

static const ucsx_allocator_t s_default_allocator = {
    ucsx_default_alloc,
    ucsx_default_realloc,
    ucsx_default_free,
    NULL
};

static const ucsx_allocator_t* s_allocator = &s_default_allocator;

void ucsx_set_allocator(const ucsx_allocator_t* allocator) {
    s_allocator = allocator ? allocator : &s_default_allocator;
}

const ucsx_allocator_t* ucsx_get_allocator(void) {
    return s_allocator;
}

void* ucsx_malloc(size_t size) {
    return s_allocator->alloc(s_allocator->user, size);
}

void* ucsx_realloc(void* pointer, size_t size) {
    return s_allocator->realloc(s_allocator->user, pointer, size);
}

void ucsx_free(void* pointer) {
    if (pointer) s_allocator->free(s_allocator->user, pointer);
}
