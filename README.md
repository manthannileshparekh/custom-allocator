# custom-allocator

A custom heap memory allocator written in C using `sbrk` and `brk`.

## Current State (v1)
- Implements `alloc`, `free_alloc`, and `re_alloc` using a doubly-linked list of block headers.
- Enforces 16-byte payload alignment.
- Performs O(1) bidirectional immediate coalescing on freeing a memory block.
- Supports shrinking and grow in `re_alloc` where possible.

## Build & Run
Targets Linux.

```bash
gcc -O2 -Wall -Wextra -Werror -DDEBUG src/allocator.c test.c -o test_alloc
./test_alloc
