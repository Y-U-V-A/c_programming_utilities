#ifndef QUEUE__H
#define QUEUE__H

#include "defines.h"

#define queue_create(type) _queue_create(sizeof(type))

typedef struct queue queue;

#define queue_push_literal(queue, literal) \
    do {                                   \
        typeof(literal) __xyz__ = literal; \
        _queue_push(queue, &__xyz__);      \
    } while (0)

#define queue_push(queue, ptr) _queue_push(queue, ptr)

queue* _queue_create(u64 stride);

void queue_destroy(queue* que);

void _queue_push(queue* que, void* data);

void queue_pop(queue* que);

void* queue_front(queue* que);

void* queue_back(queue* que);

u64 queue_size(queue* que);

#endif