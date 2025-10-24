#ifndef MAP__H
#define MAP__H

#include "defines.h"

typedef struct map map;

typedef struct map_iterator {
    void* key;
    void* val;
} map_iterator;

#define map_create(key_type, val_type, PFN_comp) _map_create(sizeof(key_type), sizeof(val_type), PFN_comp)

#define map_insert_literal(map, key, val)     \
    do {                                      \
        typeof(key) __key__ = (key);          \
        typeof(val) __val__ = (val);          \
        _map_insert(map, &__key__, &__val__); \
    } while (0)

#define map_insert(map, key, val) _map_insert(map, key, val)

#define map_remove_literal(map, key) \
    do {                             \
        typeof(key) __key__ = (key); \
        _map_remove(map, &__key__);  \
    } while (0)

#define map_remove(map, key) _map_remove(map, key)

map* _map_create(u64 key_stride, u64 val_stride, int (*comp)(const void*, const void*));

void map_destroy(map* mp);

void _map_insert(map* mp, void* key, void* val);

void _map_remove(map* mp, void* key);

u64 map_size(map* mp);

void map_clear(map* mp);

void* map_get_value(map* mp, void* key);

bool map_contains(map* mp, void* key);

map_iterator* map_begin(map* mp);

map_iterator* map_next(map* mp, map_iterator* it);

map_iterator* map_end();

#endif