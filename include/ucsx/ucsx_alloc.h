#ifndef UCSX_ALLOC_H
#define UCSX_ALLOC_H

/**
 * @file ucsx_alloc.h
 * @brief Pluggable memory allocation for kernel and freestanding builds.
 *
 * The UCS-X library never calls malloc directly.  It routes every allocation
 * through this interface, whose default implementation uses the C library
 * when one is available.  A kernel or freestanding application installs its
 * own allocator with ucsx_set_allocator() and may compile with
 * UCSX_NO_LIBC_ALLOC so that no C-library allocator is referenced.
 *
 * The allocator is process-global and is not thread-safe to change while
 * other threads allocate.
 */

#include "ucsx/ucsx_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** A memory allocator.  All function pointers must be non-NULL. */
typedef struct ucsx_allocator {
    void* (*alloc)(void* user, size_t size);
    void* (*realloc)(void* user, void* pointer, size_t size);
    void  (*free)(void* user, void* pointer);
    void* user;
} ucsx_allocator_t;

/**
 * @brief Install an allocator, or restore the default with NULL.
 *
 * The default uses the C library unless the library was compiled with
 * UCSX_NO_LIBC_ALLOC, in which case the default allocator fails (returns
 * NULL) until one is installed.
 */
void ucsx_set_allocator(const ucsx_allocator_t* allocator);

/** Current allocator (never NULL). */
const ucsx_allocator_t* ucsx_get_allocator(void);

/** Allocate @p size bytes, or return NULL. */
void* ucsx_malloc(size_t size);

/** Resize an allocation; @p pointer may be NULL. */
void* ucsx_realloc(void* pointer, size_t size);

/** Release an allocation; NULL is ignored. */
void ucsx_free(void* pointer);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_ALLOC_H */
