#ifndef VECTOR__H
#define VECTOR__H

#include "defines.h"

typedef enum vector_field {
    VECTOR_FIELD_STRIDE,
    VECTOR_FIELD_SIZE,
    VECTOR_FIELD_CAPACITY,
    VECTOR_FIELD_MAX,
} vector_field;

#define VECTOR_DEFAULT_CAPACITY 4
#define VECTOR_RESIZE_FACTOR 2
#define VECTOR_HEADER_SIZE (sizeof(u64) * VECTOR_FIELD_MAX)

#define vector_create(type) _vector_create(sizeof(type))
#define vector_reserve(type, size) _vector_reserve(sizeof(type), size)
#define vector_resize(vector, size) vector = _vector_resize(vector, size)
#define vector_shrink_to_fit(vector) vector = _vector_shrink_to_fit(vector)
#define vector_get_field(vector, field) ((u64*)((u64)vector - VECTOR_HEADER_SIZE))[field]
#define vector_set_field(vector, field, value) ((u64*)((u64)vector - VECTOR_HEADER_SIZE))[field] = (value)
#define vector_size(vector) vector_get_field(vector, VECTOR_FIELD_SIZE)
#define vector_stride(vector) vector_get_field(vector, VECTOR_FIELD_STRIDE)
#define vector_capacity(vector) vector_get_field(vector, VECTOR_FIELD_CAPACITY)
#define vector_clear(vector) vector_set_field(vector, VECTOR_FIELD_SIZE, 0)

#define vector_push_back_literal(vector, literal)     \
    do {                                              \
        typeof(literal) __xyz__ = (literal);          \
        vector = _vector_push_back(vector, &__xyz__); \
    } while (0)

#define vector_push_back(vector, ptr)            \
    do {                                         \
        vector = _vector_push_back(vector, ptr); \
    } while (0)

#define vector_insert_literal(vector, index, literal)     \
    do {                                                  \
        typeof(literal) __xyz__ = (literal);              \
        vector = _vector_insert(vector, index, &__xyz__); \
    } while (0)

#define vector_insert(vector, index, ptr)            \
    do {                                             \
        vector = _vector_insert(vector, index, ptr); \
    } while (0)

void* _vector_create(u64 stride);

void* _vector_reserve(u64 stride, u64 size);

void vector_destroy(void* vector);

void* _vector_resize(void* vector, u64 size);

void* _vector_push_back(void* vector, void* data);

void vector_pop_back(void* vector);

void* _vector_insert(void* vector, u64 index, void* data);

void vector_remove(void* vector, u64 index);

void* _vector_shrink_to_fit(void* vector);

#endif