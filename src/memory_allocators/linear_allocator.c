#include "linear_allocator.h"
#include "zmemory.h"
#include "logger.h"
#include "zmutex.h"

typedef struct linear_allocator {
    void* block;
    u64 size;
    u64 used;
    zmutex mutex;
} linear_allocator;

linear_allocator* linear_allocator_create(u64 size) {
    ASSERT(size);
    linear_allocator* allocator = malloc(sizeof(linear_allocator));
    allocator->block = malloc(size);
    allocator->size = size;
    allocator->used = 0;
    zmutex_create(&allocator->mutex);
    return allocator;
}

void linear_allocator_destroy(linear_allocator* allocator) {
    ASSERT(allocator);
    zmutex_destroy(&allocator->mutex);
    free(allocator->block);
    free(allocator);
}

void* linear_allocator_allocate(linear_allocator* allocator, u64 size) {
    ASSERT(allocator && size);
    zmutex_lock(&allocator->mutex);

    u64 addr = (u64)allocator->block + allocator->used;
    u64 align_addr = ALIGN(addr, ALIGNMENT);
    u64 padding = (align_addr - addr);
    if ((size + padding) > (allocator->size - allocator->used)) {
        LOGE("linear_allocator_allocate: required_memory=%d,alignment_padding=%d,available_memory=%d",
             size, padding, allocator->size - allocator->used);
        ASSERT(0);
    }
    allocator->used += (padding + size);
    zmutex_unlock(&allocator->mutex);
    return (void*)align_addr;
}

void linear_allocator_clear(linear_allocator* allocator) {
    ASSERT(allocator);
    zmutex_lock(&allocator->mutex);
    allocator->used = 0;
    zmutex_unlock(&allocator->mutex);
}

u64 linear_allocator_used_memory(linear_allocator* allocator) {
    ASSERT(allocator);
    zmutex_lock(&allocator->mutex);
    u64 used = allocator->used;
    zmutex_unlock(&allocator->mutex);
    return used;
}

u64 linear_allocator_remaning_memory(linear_allocator* allocator) {
    ASSERT(allocator);
    zmutex_lock(&allocator->mutex);
    u64 remaning = allocator->size - allocator->used;
    zmutex_unlock(&allocator->mutex);
    return remaning;
}

u64 linear_allocator_size(linear_allocator* allocator) {
    ASSERT(allocator);
    return allocator->size;
}