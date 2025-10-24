#include "deque.h"
#include "zmemory.h"
#include "vector.h"
#include "logger.h"

typedef struct deque {
    void* vector;
} deque;

/***
 *    ██████  ███████  ██████  ██    ██ ███████
 *    ██   ██ ██      ██    ██ ██    ██ ██
 *    ██   ██ █████   ██    ██ ██    ██ █████
 *    ██   ██ ██      ██ ▄▄ ██ ██    ██ ██
 *    ██████  ███████  ██████   ██████  ███████
 *                        ▀▀
 *
 */

deque* _deque_create(u64 stride) {
    ASSERT(stride);
    deque* dque = malloc(sizeof(deque));
    dque->vector = _vector_create(stride);
    return dque;
}

void deque_destroy(deque* dque) {
    ASSERT(dque);
    vector_destroy(dque->vector);
    free(dque);
}

void _deque_push_front(deque* dque, void* data) {
    ASSERT(dque);
    vector_insert(dque->vector, 0, data);
}

void _deque_push_back(deque* dque, void* data) {
    ASSERT(dque);
    vector_push_back(dque->vector, data);
}

void deque_pop_front(deque* dque) {
    ASSERT(dque);
    if (vector_size(dque->vector) == 0) {
        LOGE("deque_pop_front: deque is empty");
        ASSERT(0);
    }
    vector_remove(dque->vector, 0);
}

void deque_pop_back(deque* dque) {
    ASSERT(dque);
    if (vector_size(dque->vector) == 0) {
        LOGE("deque_pop_back: deque is empty");
        ASSERT(0);
    }
    vector_pop_back(dque->vector);
}

void* deque_front(deque* dque) {
    ASSERT(dque);
    if (vector_size(dque->vector) == 0) {
        LOGE("deque_front: deque is empty");
        ASSERT(0);
    }
    return dque->vector;
}

void* deque_back(deque* dque) {
    ASSERT(dque);
    u64 stride = vector_stride(dque->vector);
    u64 size = vector_size(dque->vector);
    if (size == 0) {
        LOGE("deque_back: deque is empty");
        ASSERT(0);
    }
    return (void*)((u64)dque->vector+stride*(size-1));
}

u64 deque_size(deque* dque) {
    ASSERT(dque);
    return vector_size(dque->vector);
}