#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include "allocator.h"
#include <stdint.h>
#include <assert.h>

#define ALLIGNMENT 16

static size_t ceil_align(size_t size) {
    if (size % ALLIGNMENT != 0) {
        return (size / ALLIGNMENT + 1) * ALLIGNMENT;
    }
    return size;
}

// Metadata

typedef struct block_header {
    size_t size;
    int allocated;
    struct block_header *next;
    struct block_header *prev; // padding
} block_header;

// Program break pointer

static void* heap_start = NULL;

// Coalescing

static void coalesce (block_header *curr_hdr) {
    if ((curr_hdr->next != NULL && curr_hdr->next->allocated == 0) && (curr_hdr->prev != NULL && curr_hdr->prev->allocated == 0)) {
        curr_hdr->prev->size += 2*sizeof(block_header) + curr_hdr->next->size + curr_hdr->size;
        if (curr_hdr->next->next != NULL) {
            curr_hdr->next->next->prev = curr_hdr->prev;
        }
        curr_hdr->prev->next = curr_hdr->next->next;
    }else if (curr_hdr->next != NULL && curr_hdr->next->allocated == 0) {
        curr_hdr->size += sizeof(block_header) + curr_hdr->next->size;
        if (curr_hdr->next->next != NULL) {
            curr_hdr->next->next->prev = curr_hdr;
        }
        curr_hdr->next = curr_hdr->next->next;
    }else if (curr_hdr->prev != NULL && curr_hdr->prev->allocated == 0) {
        curr_hdr->prev->size += sizeof(block_header) + curr_hdr->size;
        if (curr_hdr->next != NULL) {
            curr_hdr->next->prev = curr_hdr->prev;
        }
        curr_hdr->prev->next = curr_hdr->next;
    }
}

// Allocating memory

void* alloc (size_t size) {
    if (size == 0) return NULL;

    if (heap_start == NULL) {
        void *curr_brk = sbrk(0);
        if (curr_brk == (void *)-1) {
            return NULL;
        }

        uintptr_t addr = (uintptr_t)curr_brk; // arithmetic operations on pointer
        if (addr % ALLIGNMENT != 0) {
            void *aligned = (void *)((addr / ALLIGNMENT + 1) * ALLIGNMENT);
            if (brk(aligned) == -1) {
                return NULL;
            }
            heap_start = aligned;
        } else {
            heap_start = curr_brk;
        }
    }

    // checking if heap exists

    // ALLIGNMENT byte allignment for size
    size = ceil_align(size);

    if (heap_start == sbrk(0)) {
        void* alloc_start = sbrk(size + sizeof(block_header));
        // checking if no more memory can be allocated
        if (alloc_start == (void*)-1) {
            return NULL;
        }
        const block_header hdr = {size, 1, NULL, NULL}; // NULL cause it's the first and last node
        *(block_header*) alloc_start = hdr;

        return (void*)((char*)alloc_start + sizeof(block_header));
    }

    else {
        // checking is space in heap exists

        block_header* curr  = (block_header*) heap_start;
        block_header* last_node;

        while (curr != NULL) {
            if (curr->next == NULL) {
                last_node = curr;
            }

            if (curr->allocated == 0) {
                if (curr->size > size) {
                    if (curr->size - size > sizeof(block_header)){
                        block_header* old_next = curr->next;
                        curr->next = (block_header *)((char *)curr + sizeof(block_header) + size); // setting the new pointer location
                        if (old_next != NULL) {
                            old_next->prev = curr->next;
                        }

                        block_header hdr = {curr->size - sizeof(block_header) - size,0,old_next,curr}; // making a new header to fill in the unused space.

                        *(curr->next) = hdr;
                        curr->size = size;
                    }

                    curr->allocated = 1;
                    return (void*)(curr + 1); // skipping the header to point it to actuall data
                    break;
                } else if (curr->size == size) {
                    curr->allocated = 1;
                    return (void*)(curr + 1);
                    break;
                }
            }
            curr = curr->next;
        }


        // if no space in heap can be used

        void* alloc_start = sbrk(sizeof(block_header) + size);

        // checking if no more memory can be allocated
        if (alloc_start == (void*)-1) {
            return NULL;
        }
        block_header hdr = {size, 1, NULL, last_node};
        *(block_header*) alloc_start = hdr;
        last_node->next = (block_header*) alloc_start;

        return  (void*) ((char*)alloc_start + sizeof(block_header));
    }
}

// Freeing memory

void free_alloc (void* ptr) {
    if (ptr == NULL) {
        return;
    }

    block_header* hdr = (block_header*) ptr - 1;
    hdr->allocated = 0;

    coalesce(hdr);
}

// Reallocation

void *re_alloc(void *ptr, size_t size) {
    if (ptr == NULL) {
        return alloc(size);
    }
    if (size == 0) {
        free_alloc(ptr);
        return NULL;
    }

    // ALLIGNMENT byte allignment of address
    size = ceil_align(size);

    block_header *hdr = (block_header *)((char*) ptr - sizeof(block_header));

    // Shrinking or same size
    if (hdr->size >= size) {
        if (hdr->size - size > sizeof(block_header)) {
            block_header *temp_next = hdr->next;
            block_header *new_block = (block_header *)((char *)hdr + sizeof(block_header) + size);
            if (temp_next != NULL && temp_next->allocated == 0) {
                *new_block = (block_header){hdr->size - size + temp_next->size, 0, temp_next->next,hdr};
                if (temp_next->next != NULL) {
                    temp_next->next->prev = new_block;
                }
            }else {
                *new_block = (block_header){hdr->size - size - sizeof(block_header), 0, temp_next,hdr};
                if (temp_next != NULL) {
                    temp_next->prev = new_block;
                }
            }
            hdr->next = new_block;
            hdr->size = size;
        }
        return ptr;
    }

    // Checking next block
    if (hdr->next != NULL && hdr->next->allocated == 0 && (hdr->next->size + sizeof(block_header) + hdr->size) >= size) {
        if ((hdr->next->size + sizeof(block_header) + hdr->size - size) > sizeof(block_header)) {
            block_header* new_next = hdr->next->next;
            block_header H = {(hdr->next->size + hdr->size - size),0,new_next,hdr};

            hdr->next = (block_header*) ((char*)hdr + sizeof(block_header) + size);
            if (new_next != NULL) {
                new_next->prev = hdr->next;
            }
            hdr->size = size;
            *(hdr->next) = H;
        }
        else {
            block_header* new_next = hdr->next->next;
            hdr->size = hdr->next->size + sizeof(block_header) + hdr->size;
            if (new_next != NULL) {
                new_next->prev = hdr;
            }
            hdr->next = new_next;
        }
        return ptr;
    }

    void *new_ptr = alloc(size); // let alloc() handle searching, splitting, or sbrk()

    if (new_ptr == NULL) {
        return NULL;
    }

    memcpy(new_ptr, ptr, hdr->size);
    free_alloc(ptr);
    return new_ptr;
}

// CODE REQUIRED TO PERFORM REQUIRED TEST CASES IN tests/test.c

void check_heap(void) {
    if (heap_start == NULL || heap_start == sbrk(0)) {
        return;
    }

    block_header *curr = (block_header *)heap_start;
    assert(curr->prev == NULL);

    int steps = 0;
    while (curr != NULL) {
        assert(++steps < 100000); // cycle guard
        assert(curr->size > 0);
        assert(curr->size % 16 == 0);
        assert(((uintptr_t)(curr + 1) % 16) == 0);

        if (curr->next != NULL) {
            assert(curr->next->prev == curr);
            assert((char *)curr + sizeof(block_header) + curr->size == (char *)curr->next);
            if (curr->allocated == 0) {
                assert(curr->next->allocated == 1); // no adjacent free blocks
            }
        } else {
            assert((char *)curr + sizeof(block_header) + curr->size == (char *)sbrk(0));
        }

        curr = curr->next;
    }
}

int heap_block_count(void) {
    if (heap_start == NULL || heap_start == sbrk(0)) {
        return 0;
    }
    int count = 0;
    block_header *curr = (block_header *)heap_start;
    while (curr != NULL) {
        count++;
        curr = curr->next;
    }
    return count;
}