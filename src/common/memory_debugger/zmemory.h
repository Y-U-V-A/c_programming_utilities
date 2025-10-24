#ifndef KMEMORY__H
#define KMEMORY__H

#include "defines.h"

#define malloc(size) zmemory_allocate(size, __FILE__, __LINE__)
#define free(block) zmemory_free(block)
#define realloc(block, size) zmemory_reallocate(block, size)
#define memset(block, val, size) zmemory_set(block, val, size)
#define memcpy(dest, src, size) zmemory_copy(dest, src, size)
#define memmove(dest, src, size) zmemory_move(dest, src, size)
#define memcmp(block1, block2, size) zmemory_compare(block1, block2, size)

void zmemory_init();

void zmemory_shutdown();

void* zmemory_allocate(u64 size, char* file, u32 line);

void* zmemory_reallocate(void* block, u64 size);

void zmemory_free(void* block);

void zmemory_log();

u64 zmemory_block_size(void* block);

u64 zmemory_total_allocated();

void zmemory_copy(void* dest, void* src, u64 size);

void zmemory_move(void* dest, void* src, u64 size);

void zmemory_set(void* block, i32 val, u64 size);

int zmemory_compare(void* block1, void* block2, u64 size);

#endif