#ifndef DEQUE__H
#define DEQUE__H

#include "defines.h"

typedef struct deque deque;

#define deque_create(type) _deque_create(sizeof(type))

#define deque_push_front_literal(deque, literal) \
    do {                                         \
        typeof(literal) __xyz__ = literal;       \
        _deque_push_front(deque, &__xyz__);      \
    } while (0)

#define deque_push_front(deque, ptr) _deque_push_front(deque, ptr)

#define deque_push_back_literal(deque, literal) \
    do {                                        \
        typeof(literal) __xyz__ = literal;      \
        _deque_push_back(deque, &__xyz__);      \
    } while (0)

#define deque_push_back(deque, ptr) _deque_push_back(deque, ptr)

deque* _deque_create(u64 stride);

void deque_destroy(deque* dque);

void _deque_push_front(deque* dque, void* data);

void _deque_push_back(deque* dque, void* data);

void deque_pop_front(deque* dque);

void deque_pop_back(deque* dque);

void* deque_front(deque* dque);

void* deque_back(deque* dque);

u64 deque_size(deque* dque);

#endif