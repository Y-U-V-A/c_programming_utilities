#include "priority_queue.h"
#include "zmemory.h"
#include "vector.h"
#include "logger.h"

typedef struct priority_queue {
    void* vector;
    i32 (*comp)(const void* parent, const void* child);
} priority_queue;

/***
 *    ██████  ██████  ██  ██████  ██████  ██ ████████ ██    ██          ██████  ██    ██ ███████ ██    ██ ███████
 *    ██   ██ ██   ██ ██ ██    ██ ██   ██ ██    ██     ██  ██          ██    ██ ██    ██ ██      ██    ██ ██
 *    ██████  ██████  ██ ██    ██ ██████  ██    ██      ████           ██    ██ ██    ██ █████   ██    ██ █████
 *    ██      ██   ██ ██ ██    ██ ██   ██ ██    ██       ██            ██ ▄▄ ██ ██    ██ ██      ██    ██ ██
 *    ██      ██   ██ ██  ██████  ██   ██ ██    ██       ██    ███████  ██████   ██████  ███████  ██████  ███████
 *                                                                         ▀▀
 *
 */

priority_queue* _priority_queue_create(u64 stride, i32 (*comp)(const void* parent, const void* child)) {
    ASSERT(stride && comp);
    priority_queue* prio_que = malloc(sizeof(priority_queue));
    prio_que->vector = _vector_create(stride);
    prio_que->comp = comp;
    return prio_que;
}

void priority_queue_destroy(priority_queue* prio_que) {
    ASSERT(prio_que);
    vector_destroy(prio_que->vector);
    free(prio_que);
}

void _priority_queue_push(priority_queue* prio_que, void* data) {
    ASSERT(prio_que);
    vector_push_back(prio_que->vector, data);

    u64 c = vector_size(prio_que->vector) - 1;
    u64 p = (c - 1) / 2;
    u64 stride = vector_stride(prio_que->vector);
    void* temp = malloc(stride);

    while (c > 0 &&
           prio_que->comp((void*)((u64)prio_que->vector + stride * p),
                          (void*)((u64)prio_que->vector + stride * c)) != TRUE) {
        memcpy(temp, (void*)((u64)prio_que->vector + stride * p), stride);
        memmove((void*)((u64)prio_que->vector + stride * p), (void*)((u64)prio_que->vector + stride * c), stride);
        memcpy((void*)((u64)prio_que->vector + stride * c), temp, stride);
        c = p;
        p = (c - 1) / 2;
    }
    free(temp);
}

void priority_queue_pop(priority_queue* prio_que) {
    ASSERT(prio_que);
    u64 stride = vector_stride(prio_que->vector);
    u64 size = vector_size(prio_que->vector);

    memmove((void*)((u64)prio_que->vector), (void*)((u64)prio_que->vector + stride * (size - 1)), stride);

    vector_pop_back(prio_que->vector);
    size -= 1;

    u64 p = 0, c1 = 1, c2 = 2, maxi;
    void* temp = malloc(stride);

    while (c1 < size) {
        maxi = p;
        if (prio_que->comp((void*)((u64)prio_que->vector + stride * maxi),
                           (void*)((u64)prio_que->vector + stride * c1)) != TRUE) {
            maxi = c1;
        }
        if (c2 < size && prio_que->comp((void*)((u64)prio_que->vector + stride * maxi),
                                        (void*)((u64)prio_que->vector + stride * c2)) != TRUE) {
            maxi = c2;
        }
        if (maxi == p) {
            break;
        }

        memcpy(temp, (void*)((u64)prio_que->vector + stride * maxi), stride);
        memmove((void*)((u64)prio_que->vector + stride * maxi), (void*)((u64)prio_que->vector + stride * p), stride);
        memcpy((void*)((u64)prio_que->vector + stride * p), temp, stride);

        p = maxi;
        c1 = p * 2 + 1;
        c2 = p * 2 + 2;
    }
    free(temp);
}

void* priority_queue_top(priority_queue* prio_que) {
    ASSERT(prio_que);
    if (vector_size(prio_que->vector) == 0) {
        LOGE("priority_queue_top: priority_queue is empty");
        ASSERT(0);
    }
    return prio_que->vector;
}

bool priority_queue_empty(priority_queue* prio_que) {
    ASSERT(prio_que);
    return vector_size(prio_que->vector) == 0;
}

u64 priority_queue_size(priority_queue* prio_que) {
    ASSERT(prio_que);
    return vector_size(prio_que->vector);
}