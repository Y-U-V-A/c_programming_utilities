#include "unordered_set.h"
#include "zmemory.h"
#include "logger.h"

typedef struct unordered_set_node {
    void* key;
    struct unordered_set_node* next;
} unordered_set_node;

typedef struct unordered_set {
    unordered_set_node** array;
    u64 size;
    u64 capacity;
    u64 key_stride;
} unordered_set;

#define GENERATE_HASH(key, unset) (unordered_set_hashing(key, unset->key_stride) % unset->capacity)

u64 unordered_set_hashing(const void* key, u64 key_stride);
unordered_set_node* unordered_set_node_create(void* key, u64 key_stride);
void unordered_set_node_destroy(unordered_set_node* node);
unordered_set* unordered_set_rehash(unordered_set* unset);

/***
 *    ██    ██ ███    ██  ██████  ██████  ██████  ███████ ██████  ███████ ██████          ███    ███  █████  ██████
 *    ██    ██ ████   ██ ██    ██ ██   ██ ██   ██ ██      ██   ██ ██      ██   ██         ████  ████ ██   ██ ██   ██
 *    ██    ██ ██ ██  ██ ██    ██ ██████  ██   ██ █████   ██████  █████   ██   ██         ██ ████ ██ ███████ ██████
 *    ██    ██ ██  ██ ██ ██    ██ ██   ██ ██   ██ ██      ██   ██ ██      ██   ██         ██  ██  ██ ██   ██ ██
 *     ██████  ██   ████  ██████  ██   ██ ██████  ███████ ██   ██ ███████ ██████  ███████ ██      ██ ██   ██ ██
 *
 *
 */

unordered_set* _unordered_set_create(u64 key_stride, u64 capacity) {
    ASSERT(key_stride);

    unordered_set* unset = malloc(sizeof(unordered_set) + sizeof(unordered_set_node*) * capacity);
    unset->array = (unordered_set_node**)((u64)unset + sizeof(unordered_set));
    unset->size = 0;
    unset->capacity = capacity;
    unset->key_stride = key_stride;
    return unset;
}

void unordered_set_destroy(unordered_set* unset) {
    ASSERT(unset);
    for (u64 i = 0; i < unset->capacity; ++i) {
        if (unset->array[i]) {
            unordered_set_node_destroy(unset->array[i]);
        }
    }
    free(unset);
}

unordered_set* _unordered_set_insert(unordered_set* unset, void* key) {
    ASSERT(unset);

    unordered_set_node* node = unordered_set_node_create(key, unset->key_stride);
    u64 idx = GENERATE_HASH(key, unset);

    if (unset->array[idx] == 0) {
        unset->array[idx] = node;
    } else {
        unordered_set_node* temp = unset->array[idx];
        while (temp->next) {
            temp = temp->next;
        }
        temp->next = node;
    }
    unset->size += 1;

    if ((f64)unset->size / (f64)unset->capacity >= UNORDERED_SET_LOAD_FACTOR) {
        unset = unordered_set_rehash(unset);
    }
    return unset;
}

void _unordered_set_remove(unordered_set* unset, void* key) {
    ASSERT(unset);

    u64 idx = GENERATE_HASH(key, unset);

    if (unset->array[idx]) {
        unordered_set_node* temp = unset->array[idx];
        unordered_set_node* prev = 0;
        while (temp) {
            if (memcmp(temp->key, key, unset->key_stride) == 0) {
                if (prev == 0) {
                    unset->array[idx] = temp->next;
                } else {
                    prev->next = temp->next;
                }
                temp->next = 0;
                unordered_set_node_destroy(temp);
                unset->size -= 1;
                return;
            }
            prev = temp;
            temp = temp->next;
        }
    }
    LOGE("_unordered_set_remove: key not found");
}

u64 unordered_set_size(unordered_set* unset) {
    ASSERT(unset);
    return unset->size;
}

u64 unordered_set_capacity(unordered_set* unset) {
    ASSERT(unset);
    return unset->capacity;
}

bool unordered_set_contains(unordered_set* unset, void* key) {
    ASSERT(unset);
    u64 idx = GENERATE_HASH(key, unset);
    unordered_set_node* node = unset->array[idx];

    while (node) {
        if (memcmp(node->key, key, unset->key_stride) == 0) {
            return TRUE;
        }
        node = node->next;
    }
    return FALSE;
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

unordered_set_node* unordered_set_node_create(void* key, u64 key_stride) {
    unordered_set_node* node = malloc(sizeof(unordered_set_node) + key_stride);
    node->key = (void*)((u64)node + (u64)sizeof(unordered_set_node));
    node->next = 0;
    memcpy(node->key, key, key_stride);
    return node;
}

void unordered_set_node_destroy(unordered_set_node* node) {
    if (node == 0) {
        return;
    }
    unordered_set_node_destroy(node->next);
    free(node);
}

u64 unordered_set_hashing(const void* key, u64 key_stride) {

    u64 seed = 0xCBF29CE484222325ULL; // Example: 64-bit FNV offset basis

    const u8* data = (const u8*)key;

    for (u64 i = 0; i < key_stride; ++i) {
        seed ^= data[i];
        seed *= 1099511628211ULL; // 64-bit FNV prime
    }

    return seed;
}

unordered_set*unordered_set_rehash(unordered_set* unset){
    unordered_set*new_unset=_unordered_set_create(unset->key_stride,unset->capacity*UNORDERED_SET_RESIZE_FACTOR);
    for(u64 i=0;i<unset->capacity;++i){
        if(unset->array[i]){
            unordered_set_node*temp=unset->array[i];
            while(temp){
                new_unset=_unordered_set_insert(new_unset, temp->key);
                temp=temp->next;
            }
        }
    }
    unordered_set_destroy(unset);
    return new_unset;
}