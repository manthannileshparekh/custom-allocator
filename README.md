# custom-allocator

A custom heap memory allocator written in C using `sbrk` and `brk`.

## Earlier State (v1)
- Implements `alloc`, `free_alloc`, and `re_alloc` using a doubly-linked list of block headers.
- Enforces 16-byte payload alignment.
- Performs O(1) bidirectional immediate coalescing on freeing a memory block.
- Supports shrinking and grow in `re_alloc` where possible.

## Build & Run
Targets Linux.

```bash
gcc -O2 -Wall -Wextra -Werror -DDEBUG src/allocator.c test.c -o test_alloc
./test_alloc
```

## Current State (v1.1)
- Changing header size to 16 bytes from 32 bytes earlier is the major change.
- Information for allocation of a block is stored in the last bit of the next pointer
- Still sticks to doubly linked lists and the 
- We save memory at the cost of speed, this one runs close to 4.21x slower to glibc malloc.
