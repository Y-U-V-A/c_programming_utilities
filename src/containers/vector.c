#include "vector.h"
#include "zmemory.h"
#include "logger.h"

#define vector_realloc(vector, capacity) vector = _vector_realloc(vector, capacity)
void* _vector_realloc(void* vector, u64 capacity);

/***
 *    ██    ██ ███████  ██████ ████████  ██████  ██████
 *    ██    ██ ██      ██         ██    ██    ██ ██   ██
 *    ██    ██ █████   ██         ██    ██    ██ ██████
 *     ██  ██  ██      ██         ██    ██    ██ ██   ██
 *      ████   ███████  ██████    ██     ██████  ██   ██
 *
 *
 */

void* _vector_create(u64 stride) {
    ASSERT(stride);
    u64* block = malloc(VECTOR_DEFAULT_CAPACITY * stride + VECTOR_HEADER_SIZE);
    block[VECTOR_FIELD_STRIDE] = stride;
    block[VECTOR_FIELD_SIZE] = 0;
    block[VECTOR_FIELD_CAPACITY] = VECTOR_DEFAULT_CAPACITY;
    return (void*)((u64)block + VECTOR_HEADER_SIZE);
}

void* _vector_reserve(u64 stride, u64 size) {
    ASSERT(stride && size);
    u64* block = malloc(size * stride + VECTOR_HEADER_SIZE);
    block[VECTOR_FIELD_STRIDE] = stride;
    block[VECTOR_FIELD_SIZE] = size;
    block[VECTOR_FIELD_CAPACITY] = size;
    return (void*)((u64)block + VECTOR_HEADER_SIZE);
}

void vector_destroy(void* vector) {
    ASSERT(vector);
    free((void*)((u64)vector - VECTOR_HEADER_SIZE));
}

void* _vector_resize(void* vector, u64 size) {
    ASSERT(vector);
    u64 curr_capacity = vector_get_field(vector, VECTOR_FIELD_CAPACITY);

    if (curr_capacity < size) {
        vector_realloc(vector, size);
    }
    vector_set_field(vector, VECTOR_FIELD_SIZE, size);
    return vector;
}

void* _vector_shrink_to_fit(void* vector) {
    ASSERT(vector);
    return vector_realloc(vector, vector_size(vector));
}

void* _vector_push_back(void* vector, void* data) {
    ASSERT(vector);
    u64 stride = vector_get_field(vector, VECTOR_FIELD_STRIDE);
    u64 size = vector_get_field(vector, VECTOR_FIELD_SIZE);
    if (size == vector_get_field(vector, VECTOR_FIELD_CAPACITY)) {
        vector_realloc(vector, size * VECTOR_RESIZE_FACTOR);
    }
    memcpy((void*)((u64)vector + stride * size), data, stride);
    vector_set_field(vector, VECTOR_FIELD_SIZE, size + 1);
    return vector;
}

void vector_pop_back(void* vector) {
    ASSERT(vector);
    u64 size = vector_get_field(vector, VECTOR_FIELD_SIZE);
    if (size == 0) {
        LOGE("vector_pop_back: vector is empty");
        ASSERT(0);
    }
    vector_set_field(vector, VECTOR_FIELD_SIZE, size - 1);
}

void* _vector_insert(void* vector, u64 index, void* data) {
    ASSERT(vector);
    u64 stride = vector_get_field(vector, VECTOR_FIELD_STRIDE);
    u64 size = vector_get_field(vector, VECTOR_FIELD_SIZE);
    if (index > size) {
        LOGE("vector_insert: insert index out of range");
        ASSERT(0);
    } else if (index == size) {
        vector_push_back(vector, data);
    } else {
        if (size == vector_get_field(vector, VECTOR_FIELD_CAPACITY)) {
            vector_realloc(vector, size * VECTOR_RESIZE_FACTOR);
        }

        memmove((void*)((u64)vector + stride * (index + 1)),
                (void*)((u64)vector + stride * index),
                stride * (size - index));

        memcpy((void*)((u64)vector + stride * index), data, stride);
        vector_set_field(vector, VECTOR_FIELD_SIZE, size + 1);
    }

    return vector;
}

void vector_remove(void* vector, u64 index) {
    ASSERT(vector);
    u64 stride = vector_get_field(vector, VECTOR_FIELD_STRIDE);
    u64 size = vector_get_field(vector, VECTOR_FIELD_SIZE);
    if (size == 0) {
        LOGE("vector_remove: vector is empty");
        ASSERT(0);
    }
    if (index >= size) {
        LOGE("vector_remove: remove index out of range");
        ASSERT(0);
    }

    if (index != size - 1) {
        memmove((void*)((u64)vector + stride * index),
                (void*)((u64)vector + stride * (index + 1)),
                stride * (size - index - 1));
    }

    vector_set_field(vector, VECTOR_FIELD_SIZE, size - 1);
}

/***
 *    ██   ██ ███████ ██      ██████  ███████ ██████  ███████
 *    ██   ██ ██      ██      ██   ██ ██      ██   ██ ██
 *    ███████ █████   ██      ██████  █████   ██████  ███████
 *    ██   ██ ██      ██      ██      ██      ██   ██      ██
 *    ██   ██ ███████ ███████ ██      ███████ ██   ██ ███████
 *
 *
 */

void* _vector_realloc(void* vector, u64 capacity) {
    ASSERT(vector && capacity);
    u64 stride = vector_get_field(vector, VECTOR_FIELD_STRIDE);
    vector = realloc((void*)((u64)vector - VECTOR_HEADER_SIZE), capacity*stride+ VECTOR_HEADER_SIZE);
    vector=(void*)((u64)vector+VECTOR_HEADER_SIZE);
    vector_set_field(vector, VECTOR_FIELD_CAPACITY, capacity);
    return vector;
}
