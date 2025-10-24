#ifndef SET__H
#define SET__H

#include "defines.h"

typedef struct set set;

typedef struct set_iterator {
    void* key;
} set_iterator;

#define set_create(key_type, PFN_comp) _set_create(sizeof(key_type), PFN_comp)

#define set_insert_literal(set, key) \
    do {                             \
        typeof(key) __key__ = (key); \
        _set_insert(set, &__key__);  \
    } while (0)

#define set_insert(set, key) _set_insert(set, key)

#define set_remove_literal(set, key) \
    do {                             \
        typeof(key) __key__ = (key); \
        _set_remove(set, &__key__);  \
    } while (0)

#define set_remove(set, key) _set_remove(set, key)

set* _set_create(u64 key_stride, int (*comp)(const void*, const void*));

void set_destroy(set* mp);

void _set_insert(set* mp, void* key);

void _set_remove(set* mp, void* key);

u64 set_size(set* mp);

void set_clear(set* mp);

bool set_contains(set* mp, void* key);

set_iterator* set_begin(set* mp);

set_iterator* set_next(set* mp, set_iterator* it);

set_iterator* set_end();

#endif