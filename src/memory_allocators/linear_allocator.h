#ifndef LINEAR_ALLOCATOR__H
#define LINEAR_ALLOCATOR__H

#include "defines.h"

typedef struct linear_allocator linear_allocator;

linear_allocator* linear_allocator_create(u64 size);

void linear_allocator_destroy(linear_allocator* allocator);

void* linear_allocator_allocate(linear_allocator* allocator, u64 size);

void linear_allocator_clear(linear_allocator* allocator);

u64 linear_allocator_used_memory(linear_allocator* allocator);

u64 linear_allocator_remaning_memory(linear_allocator* allocator);

u64 linear_allocator_size(linear_allocator* allocator);

#endif