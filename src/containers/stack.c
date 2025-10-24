#include "stack.h"
#include "zmemory.h"
#include "vector.h"
#include "logger.h"

typedef struct stack {
    void* vector;
} stack;

/***
 *    ███████ ████████  █████   ██████ ██   ██
 *    ██         ██    ██   ██ ██      ██  ██
 *    ███████    ██    ███████ ██      █████
 *         ██    ██    ██   ██ ██      ██  ██
 *    ███████    ██    ██   ██  ██████ ██   ██
 *
 *
 */

stack* _stack_create(u64 stride) {
    ASSERT(stride);
    stack* stk = malloc(sizeof(stack));
    stk->vector = _vector_create(stride);
    return stk;
}

void stack_destroy(stack* stk) {
    ASSERT(stk);
    vector_destroy(stk->vector);
    free(stk);
}

void _stack_push(stack* stk, void* data) {
    ASSERT(stk);
    vector_push_back(stk->vector, data);
}

void stack_pop(stack* stk) {
    ASSERT(stk);
    if (vector_size(stk->vector) == 0) {
        LOGE("stack_pop: stack is empty");
        ASSERT(0);
    }
    vector_pop_back(stk->vector);
}

void* stack_top(stack* stk) {
    ASSERT(stk);
    u64 stride = vector_stride(stk->vector);
    u64 size = vector_size(stk->vector);
    if (size == 0) {
        LOGE("stack_top: stack is empty");
        ASSERT(0);
    }
    return (void*)((u64)stk->vector + stride * (size - 1));
}

u64 stack_size(stack* stk) {
    ASSERT(stk);
    return vector_size(stk->vector);
}