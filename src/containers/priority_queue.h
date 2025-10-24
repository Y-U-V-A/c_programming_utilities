#ifndef PRIORITY_QUEUE__H
#define PRIORITY_QUEUE__H

#include "defines.h"

typedef struct priority_queue priority_queue;

#define priority_queue_push_literal(priority_queue, literal) \
    do {                                                     \
        typeof(literal) __xyz__ = literal;                   \
        _priority_queue_push(priority_queue, &__xyz__);      \
    } while (0)

#define priority_queue_push(priority_queue, ptr) _priority_queue_push(priority_queue, ptr)

#define priority_queue_create(type, comp) _priority_queue_create(sizeof(type), comp)

priority_queue* _priority_queue_create(u64 stride, i32 (*comp)(const void* parent, const void* child));

void priority_queue_destroy(priority_queue* prio_que);

void _priority_queue_push(priority_queue* prio_que, void* data);

void priority_queue_pop(priority_queue* prio_que);

void* priority_queue_top(priority_queue* prio_que);

bool priority_queue_empty(priority_queue* prio_que);

u64 priority_queue_size(priority_queue* prio_que);

#endif