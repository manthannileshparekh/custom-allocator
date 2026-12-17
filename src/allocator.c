#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include "allocator.h"

// Metadata

typedef struct block_header {
    size_t size;
    int allocated;
    struct block_header *next;
} block_header;

// Program break pointer

static void* heap_start = NULL;

// Coalescing

static void coalesce () {
    block_header* curr = heap_start;
    while (curr != NULL && curr->next != NULL) {
        if (curr->allocated == 0 && (curr->next)->allocated == 0) {
            curr->size += sizeof(block_header) + (curr->next)->size;
            curr->next = (curr->next)->next;
        } // to check if the enxt block is also free we do not update curr
        else{
            curr = curr->next;
        }
    }
}

// Allocating memory

void* alloc (size_t size) {
    if (size == 0) return NULL;

    if (heap_start == NULL) {
        heap_start = sbrk(0);
    }

    // checking if heap exists

    if (heap_start == sbrk(0)) {
        void* alloc_start = sbrk(size + sizeof(block_header));
        block_header hdr = {size, 1, NULL}; // NULL cause it's the last node
        *(block_header*) alloc_start = hdr;

        return (void*)((char*)alloc_start + sizeof(block_header));
    }

    else {
        // coalescing

        coalesce();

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
                        void* old_next = curr->next;
                        curr->next = (block_header *)((char *)curr + sizeof(block_header) + size); // setting the new pointer location

                        block_header hdr = {curr->size - sizeof(block_header) - size,0,old_next}; // making a new header to fill in the unused space.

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
        block_header hdr = {size, 1, NULL};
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

    coalesce();

    block_header *hdr = (block_header *)ptr - 1;

    // Shrinking or same size
    if (hdr->size >= size) {
        if (hdr->size - size > sizeof(block_header)) {
            block_header *temp_next = hdr->next;
            block_header *new_block = (block_header *)((char *)hdr + sizeof(block_header) + size);

            *new_block = (block_header){hdr->size - size - sizeof(block_header), 0, temp_next};
            hdr->next = new_block;
            hdr->size = size;
        }
        return ptr;
    }

    // let alloc() handle searching, splitting, or sbrk()
    void *new_ptr = alloc(size);
    if (new_ptr == NULL) {
        return NULL;
    }

    memcpy(new_ptr, ptr, hdr->size);
    free_alloc(ptr);
    return new_ptr;
}