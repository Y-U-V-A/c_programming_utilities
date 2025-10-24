#ifndef STACK__H
#define STACK__H

#include "defines.h"

#define stack_create(type) _stack_create(sizeof(type))

typedef struct stack stack;

#define stack_push_literal(stack, literal) \
    do {                                   \
        typeof(literal) __xyz__ = literal; \
        _stack_push(stack, &__xyz__);      \
    } while (0)

#define stack_push(stack, ptr) _stack_push(stack, ptr)

stack* _stack_create(u64 stride);

void stack_destroy(stack* stk);

void _stack_push(stack* stk, void* data);

void stack_pop(stack* stk);

void* stack_top(stack* stk);

u64 stack_size(stack* stk);

#endif