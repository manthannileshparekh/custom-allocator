#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include "allocator.h"

// Metadata

typedef struct header {
    size_t size;
    int allocated;
    struct header *next;
} header;

// Program break pointer

static void* start_pointer = NULL;

// Coleasing

static void colease () {
    header* curr = start_pointer;
    while (curr != NULL && curr->next != NULL) {
        if (curr->allocated == 0 && (curr->next)->allocated == 0) {
            curr->size += sizeof(header) + (curr->next)->size;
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
    
    if (start_pointer == NULL) {
        start_pointer = sbrk(0);
    }
    
    // checking if heap exists
    
    if (start_pointer == end_pointer()) {
        void* alloc_start = sbrk(size + sizeof(header));
        header H = {size, 1, NULL}; // NULL cause it's the last node
        *(header*) alloc_start = H;
        
        return (void*)((char*)alloc_start + sizeof(header));
    }
    
    else {
        // coleasing
        
        colease();
        
        // checking is space in heap exists
        
        header* curr  = (header*) start_pointer;
        header* last_node;
        
        while (curr != NULL) {
            if (curr->next == NULL) {
                last_node = curr;
            }
            
            if (curr->allocated == 0) {
                if (curr->size > size) {
                    if (curr->size - size > sizeof(header)){
                        void* temperory_next = curr->next;
                        curr->next = (header *)((char *)curr + sizeof(header) + size); // setting the new pointer location
                        
                        header H = {curr->size - sizeof(header) - size,0,temperory_next}; // making a new header to fill in the unused space.
                        
                        *(curr->next) = H;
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
        void* alloc_start = sbrk(sizeof(header) + size);
        header H = {size, 1, NULL};
        *(header*) alloc_start = H;
        last_node->next = (header*) alloc_start;
        
        return  (void*) ((char*)alloc_start + sizeof(header));
    }
}

// Freeing memory

void free_alloc (void* location) {
    if (location == NULL) {
        return;
    }
    
    header* H = (header*) location - 1;
    H->allocated = 0;
}

// Reallocation

void *re_alloc(void *location, size_t size) {
    if (location == NULL) {
        return alloc(size);
    }
    if (size == 0) {
        free_alloc(location);
        return NULL;
    }

    colease();

    header *memory_header = (header *)location - 1;

    // Case 1: Shrinking or same size
    if (memory_header->size >= size) {
        if (memory_header->size - size > sizeof(header)) {
            header *temp_next = memory_header->next;
            header *new_block = (header *)((char *)memory_header + sizeof(header) + size);

            *new_block = (header){memory_header->size - size - sizeof(header), 0, temp_next};
            memory_header->next = new_block;
            memory_header->size = size;
        }
        return location;
    }

    // Case 2: Growing — let alloc() handle searching, splitting, or sbrk()
    void *new_ptr = alloc(size);
    if (new_ptr == NULL) {
        return NULL;
    }

    memcpy(new_ptr, location, memory_header->size);
    free_alloc(location);
    return new_ptr;
}
