#ifndef UNORDERED_MAP__H
#define UNORDERED_MAP__H

#include "defines.h"

#define UNORDERED_MAP_DEFAULT_CAPACITY 20
#define UNORDERED_MAP_RESIZE_FACTOR 2
#define UNORDERED_MAP_LOAD_FACTOR 0.7

typedef struct unordered_map unordered_map;

#define unordered_map_create(key_type, val_type) _unordered_map_create(sizeof(key_type), sizeof(val_type), UNORDERED_MAP_DEFAULT_CAPACITY)
#define unordered_map_insert(unmap, ptr_key, ptr_val)           \
    do {                                                        \
        unmap = _unordered_map_insert(unmap, ptr_key, ptr_val); \
    } while (0)

#define unordered_map_insert_literal(unmap, key, val)             \
    do {                                                          \
        typeof(key) __key__ = key;                                \
        typeof(val) __val__ = val;                                \
        unmap = _unordered_map_insert(unmap, &__key__, &__val__); \
    } while (0)

#define unordered_map_remove(unmap, ptr_key) _unordered_map_remove(unmap, ptr_key)

#define unordered_map_remove_literal(unmap, key) \
    do {                                         \
        typeof(key) __key__ = key;               \
        _unordered_map_remove(unmap, &__key__);  \
    } while (0)

unordered_map* _unordered_map_create(u64 key_stride, u64 val_stride, u64 capacity);

void unordered_map_destroy(unordered_map* unmap);

unordered_map* _unordered_map_insert(unordered_map* unmap, void* key, void* val);

void _unordered_map_remove(unordered_map* unmap, void* key);

u64 unordered_map_size(unordered_map* unmap);

u64 unordered_map_capacity(unordered_map* unmap);

bool unordered_map_contains(unordered_map* unmap, void* key);

void* unordered_map_data(unordered_map* unmap, void* key);

#endif