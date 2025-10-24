#include "unordered_map.h"
#include "zmemory.h"
#include "logger.h"

typedef struct unordered_map_node {
    void* key;
    void* val;
    struct unordered_map_node* next;
} unordered_map_node;

typedef struct unordered_map {
    unordered_map_node** array;
    u64 size;
    u64 capacity;
    u64 key_stride;
    u64 val_stride;
} unordered_map;

#define GENERATE_HASH(key, unmap) (unordered_map_hashing(key, unmap->key_stride) % unmap->capacity)

u64 unordered_map_hashing(const void* key, u64 key_stride);
unordered_map_node* unordered_map_node_create(void* key, void* val, u64 key_stride, u64 val_stride);
void unordered_map_node_destroy(unordered_map_node* node);
unordered_map* unordered_map_rehash(unordered_map* unmap);

/***
 *    ██    ██ ███    ██  ██████  ██████  ██████  ███████ ██████  ███████ ██████          ███    ███  █████  ██████
 *    ██    ██ ████   ██ ██    ██ ██   ██ ██   ██ ██      ██   ██ ██      ██   ██         ████  ████ ██   ██ ██   ██
 *    ██    ██ ██ ██  ██ ██    ██ ██████  ██   ██ █████   ██████  █████   ██   ██         ██ ████ ██ ███████ ██████
 *    ██    ██ ██  ██ ██ ██    ██ ██   ██ ██   ██ ██      ██   ██ ██      ██   ██         ██  ██  ██ ██   ██ ██
 *     ██████  ██   ████  ██████  ██   ██ ██████  ███████ ██   ██ ███████ ██████  ███████ ██      ██ ██   ██ ██
 *
 *
 */

unordered_map* _unordered_map_create(u64 key_stride, u64 val_stride, u64 capacity) {
    ASSERT(key_stride && val_stride);

    unordered_map* unmap = malloc(sizeof(unordered_map) + sizeof(unordered_map_node*) * capacity);
    unmap->array = (unordered_map_node**)((u64)unmap + sizeof(unordered_map));
    unmap->size = 0;
    unmap->capacity = capacity;
    unmap->key_stride = key_stride;
    unmap->val_stride = val_stride;
    return unmap;
}

void unordered_map_destroy(unordered_map* unmap) {
    ASSERT(unmap);
    for (u64 i = 0; i < unmap->capacity; ++i) {
        if (unmap->array[i]) {
            unordered_map_node_destroy(unmap->array[i]);
        }
    }
    free(unmap);
}

unordered_map* _unordered_map_insert(unordered_map* unmap, void* key, void* val) {
    ASSERT(unmap);

    unordered_map_node* node = unordered_map_node_create(key, val, unmap->key_stride, unmap->val_stride);
    u64 idx = GENERATE_HASH(key, unmap);

    if (unmap->array[idx] == 0) {
        unmap->array[idx] = node;
    } else {
        unordered_map_node* temp = unmap->array[idx];
        while (temp->next) {
            temp = temp->next;
        }
        temp->next = node;
    }
    unmap->size += 1;

    if ((f64)unmap->size / (f64)unmap->capacity >= UNORDERED_MAP_LOAD_FACTOR) {
        unmap = unordered_map_rehash(unmap);
    }
    return unmap;
}

void _unordered_map_remove(unordered_map* unmap, void* key) {
    ASSERT(unmap);

    u64 idx = GENERATE_HASH(key, unmap);

    if (unmap->array[idx]) {
        unordered_map_node* temp = unmap->array[idx];
        unordered_map_node* prev = 0;
        while (temp) {
            if (memcmp(temp->key, key, unmap->key_stride) == 0) {
                if (prev == 0) {
                    unmap->array[idx] = temp->next;
                } else {
                    prev->next = temp->next;
                }
                temp->next = 0;
                unordered_map_node_destroy(temp);
                unmap->size -= 1;
                return;
            }
            prev = temp;
            temp = temp->next;
        }
    }
    LOGE("_unordered_map_remove: key not found");
}

u64 unordered_map_size(unordered_map* unmap) {
    ASSERT(unmap);
    return unmap->size;
}

u64 unordered_map_capacity(unordered_map* unmap) {
    ASSERT(unmap);
    return unmap->capacity;
}

bool unordered_map_contains(unordered_map* unmap, void* key) {
    ASSERT(unmap);
    u64 idx = GENERATE_HASH(key, unmap);
    unordered_map_node* node = unmap->array[idx];

    while (node) {
        if (memcmp(node->key, key, unmap->key_stride) == 0) {
            return TRUE;
        }
        node = node->next;
    }
    return FALSE;
}

void* unordered_map_data(unordered_map* unmap, void* key) {
    ASSERT(unmap);
    u64 idx = GENERATE_HASH(key, unmap);

    unordered_map_node* node = unmap->array[idx];

    while (node) {
        if (memcmp(node->key, key, unmap->key_stride) == 0) {
            return node->val;
        }
        node = node->next;
    }

    LOGW("unordered_map_data : invalid key");

    return 0;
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

unordered_map_node* unordered_map_node_create(void* key, void* val, u64 key_stride, u64 val_stride) {
    unordered_map_node* node = malloc(sizeof(unordered_map_node) + key_stride + val_stride);
    // FIXIT memory alignment problem
    node->key = (void*)((u64)node + (u64)sizeof(unordered_map_node));
    node->val = (void*)((u64)node + (u64)sizeof(unordered_map_node) + key_stride);
    node->next = 0;
    memcpy(node->key, key, key_stride);
    memcpy(node->val, val, val_stride);
    return node;
}

void unordered_map_node_destroy(unordered_map_node* node) {
    if (node == 0) {
        return;
    }
    unordered_map_node_destroy(node->next);
    free(node);
}

u64 unordered_map_hashing(const void* key, u64 key_stride) {

    u64 seed = 0xCBF29CE484222325ULL; // Example: 64-bit FNV offset basis

    const u8* data = (const u8*)key;

    for (u64 i = 0; i < key_stride; ++i) {
        seed ^= data[i];
        seed *= 1099511628211ULL; // 64-bit FNV prime
    }

    return seed;
}

unordered_map*unordered_map_rehash(unordered_map* unmap){
    unordered_map*new_unmap=_unordered_map_create(unmap->key_stride, unmap->val_stride,
     unmap->capacity*UNORDERED_MAP_RESIZE_FACTOR);
    for(u64 i=0;i<unmap->capacity;++i){
        if(unmap->array[i]){
            unordered_map_node*temp=unmap->array[i];
            while(temp){
                new_unmap=_unordered_map_insert(new_unmap, temp->key,temp->val);
                temp=temp->next;
            }
        }
    }
    unordered_map_destroy(unmap);
    return new_unmap;
}