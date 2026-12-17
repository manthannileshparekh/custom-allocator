#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>

void *alloc(size_t size);
void free_alloc(void *ptr);
void *re_alloc(void *ptr, size_t size);

#endif