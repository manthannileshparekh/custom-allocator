#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

void *alloc(size_t size);
void free_alloc(void *location);
void *re_alloc(void *location, size_t size);

#endif // ALLOCATOR_H
