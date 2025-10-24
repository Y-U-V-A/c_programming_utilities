#include "freelist_allocator.h"
#include "zmemory.h"
#include "logger.h"
#include "zmutex.h"

#define HEADER_SIZE sizeof(freelist_header)
#define UNIQUE 0xF7B3D591E6A4C208

typedef struct freelist_header {
    u64 size;
    struct freelist_header* next; // unique 0xF7B3D591E6A4C208
} freelist_header;

typedef struct freelist_allocator {
    void* block;
    u64 size;
    u64 used;
    freelist_header* head;
    zmutex mutex;
} freelist_allocator;

freelist_allocator* freelist_allocator_create(u64 size) {
    ASSERT(size);

    freelist_allocator* allocator = malloc(sizeof(freelist_allocator));
    allocator->block = malloc(size);
    allocator->size = size;
    allocator->used = 0;
    allocator->head = (freelist_header*)allocator->block;
    allocator->head->size = size;
    allocator->head->next = 0;
    zmutex_create(&allocator->mutex);
    return allocator;
}

void freelist_allocator_destroy(freelist_allocator* allocator) {
    ASSERT(allocator);
    zmutex_destroy(&allocator->mutex);
    free(allocator->block);
    free(allocator);
}

void* freelist_allocator_allocate(freelist_allocator* allocator, u64 size) {
    ASSERT(allocator && size);
    zmutex_lock(&allocator->mutex);
    // get best fit node
    freelist_header* node = allocator->head;
    freelist_header* node_prev = 0;
    freelist_header* best = 0;
    freelist_header* best_prev = 0;
    size += HEADER_SIZE;
    while (node) {
        if (node->size >= size && (best == 0 || best->size > node->size)) {
            best = node;
            best_prev = node_prev;
        }
        node_prev = node;
        node = node->next;
    }
    if (best == 0) {
        LOGE("freelist_allocator_allocate: does not have enough memory ");
        ASSERT(0);
    }

    u64 end_addr = (u64)best + size;
    u64 aligned_end_addr = ALIGN(end_addr, ALIGNMENT);
    u64 padding = aligned_end_addr - end_addr;
    u64 remaning = best->size - (size + padding);
    if (remaning >= HEADER_SIZE + ALIGNMENT) {
        freelist_header* split = (freelist_header*)((u64)best + size + padding);
        split->size = remaning;
        split->next = best->next;
        if (best_prev == 0) {
            allocator->head = split;
        } else {
            best_prev->next = split;
        }
    } else {
        if (best_prev)
            best_prev->next = best->next;
        else
            allocator->head = best->next;
    }
    best->size = size + padding;
    best->next = (void*)UNIQUE;

    allocator->used += best->size;

    zmutex_unlock(&allocator->mutex);

    return (void*)((u64)best + HEADER_SIZE);
}

void freelist_allocator_free(freelist_allocator* allocator, void* block) {
    ASSERT(allocator && block);
    zmutex_lock(&allocator->mutex);

    freelist_header* addr = (freelist_header*)((u8*)block - HEADER_SIZE);
    if (addr->next != (void*)UNIQUE) {
        LOGE("freelist_allocator_free: block is not allocated from freelist");
        ASSERT(0);
    }
    addr->next = 0;
    allocator->used -= addr->size;

    freelist_header* prev = 0;
    freelist_header* next = 0;
    freelist_header* node = allocator->head;
    while (node) {
        // Coalescing
        if ((u64)node + node->size == (u64)node->next) {
            node->size += node->next->size;
            node->next = node->next->next;
        }
        if ((u64)node < (u64)addr) {
            prev = node;
        } else if (next == 0 && (u64)node > (u64)addr) {
            next = node;
        }
        node = node->next;
    }

    if (prev) {
        prev->next = addr;
    } else {
        allocator->head = addr;
    }
    addr->next = next;

    if (next && (u64)addr + addr->size == (u64)next) {
        addr->size += next->size;
        addr->next = next->next;
    }

    if (prev && ((u64)prev + prev->size) == (u64)addr) {
        prev->size += addr->size;
        prev->next = addr->next;
    }
    zmutex_unlock(&allocator->mutex);
}

u64 freelist_allocator_used_memory(freelist_allocator* allocator) {
    ASSERT(allocator);
    zmutex_lock(&allocator->mutex);
    u64 used = allocator->used;
    zmutex_unlock(&allocator->mutex);
    return used;
}

u64 freelist_allocator_remaning_memory(freelist_allocator* allocator) {
    ASSERT(allocator);
    zmutex_lock(&allocator->mutex);
    u64 remaning = allocator->size - allocator->used;
    zmutex_unlock(&allocator->mutex);
    return remaning;
}

u64 freelist_allocator_size(freelist_allocator* allocator) {
    ASSERT(allocator);
    return allocator->size;
}