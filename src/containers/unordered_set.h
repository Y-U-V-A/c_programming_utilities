#ifndef UNORDERED_SET__H
#define UNORDERED_SET__H

#include "defines.h"

#define UNORDERED_SET_DEFAULT_CAPACITY 20
#define UNORDERED_SET_RESIZE_FACTOR 2
#define UNORDERED_SET_LOAD_FACTOR 0.7

typedef struct unordered_set unordered_set;

#define unordered_set_create(key_type) _unordered_set_create(sizeof(key_type), UNORDERED_SET_DEFAULT_CAPACITY)
#define unordered_set_insert(unset, ptr_key)           \
    do {                                               \
        unset = _unordered_set_insert(unset, ptr_key); \
    } while (0)

#define unordered_set_insert_literal(unset, key)        \
    do {                                                \
        typeof(key) __key__ = key;                      \
        unset = _unordered_set_insert(unset, &__key__); \
    } while (0)

#define unordered_set_remove(unset, ptr_key) _unordered_set_remove(unset, ptr_key)

#define unordered_set_remove_literal(unset, key) \
    do {                                         \
        typeof(key) __key__ = key;               \
        _unordered_set_remove(unset, &__key__);  \
    } while (0)

unordered_set* _unordered_set_create(u64 key_stride, u64 capacity);

void unordered_set_destroy(unordered_set* unset);

unordered_set* _unordered_set_insert(unordered_set* unset, void* key);

void _unordered_set_remove(unordered_set* unset, void* key);

u64 unordered_set_size(unordered_set* unset);

u64 unordered_set_capacity(unordered_set* unset);

bool unordered_set_contains(unordered_set* unset, void* key);

#endif