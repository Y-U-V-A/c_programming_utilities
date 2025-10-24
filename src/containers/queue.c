#include "queue.h"
#include "zmemory.h"
#include "vector.h"
#include "logger.h"

typedef struct queue {
    void* vector;
} queue;

/***
 *     ██████  ██    ██ ███████ ██    ██ ███████
 *    ██    ██ ██    ██ ██      ██    ██ ██
 *    ██    ██ ██    ██ █████   ██    ██ █████
 *    ██ ▄▄ ██ ██    ██ ██      ██    ██ ██
 *     ██████   ██████  ███████  ██████  ███████
 *        ▀▀
 *
 */

queue* _queue_create(u64 stride) {
    ASSERT(stride);
    queue* que = malloc(sizeof(queue));
    que->vector = _vector_create(stride);
    return que;
}

void queue_destroy(queue* que) {
    ASSERT(que);
    vector_destroy(que->vector);
    free(que);
}

void _queue_push(queue* que, void* data) {
    ASSERT(que);
    vector_push_back(que->vector, data);
}

void queue_pop(queue* que) {
    ASSERT(que);
    if (vector_size(que->vector) == 0) {
        LOGE("queue_pop: queue is empty");
        ASSERT(0);
    }
    vector_remove(que->vector, 0);
}

void* queue_front(queue* que) {
    ASSERT(que);
    if (vector_size(que->vector) == 0) {
        LOGE("queue_front: queue is empty");
        ASSERT(0);
    }
    return que->vector;
}

void* queue_back(queue* que) {
    ASSERT(que);
    u64 stride = vector_stride(que->vector);
    u64 size = vector_size(que->vector);
    if (size == 0) {
        LOGE("queue_back: queue is empty");
        ASSERT(0);
    }
    return (void*)((u64)que->vector+stride*(size-1));
}

u64 queue_size(queue* que) {
    ASSERT(que);
    return vector_size(que->vector);
}