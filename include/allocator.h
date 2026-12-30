#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>


#define ALLIGNMENT 16
void check_heap(void);
int heap_block_count(void);
void *alloc(size_t size);
void free_alloc(void *ptr);
void *re_alloc(void *ptr, size_t size);

#endif