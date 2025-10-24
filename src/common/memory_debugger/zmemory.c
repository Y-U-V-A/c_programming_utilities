#include "zmemory.h"
#undef malloc
#undef free
#undef realloc
#undef memset
#undef memcpy
#undef memmove
#undef memcmp
#undef strcpy
#undef strncpy
#undef strcat
#undef strncat
#undef strlen
#undef strcmp
#undef strncmp

#include "zmutex.h"
#include <stdlib.h>
#include <string.h>
#include "logger.h"

void quick_sort(void* data, u64 size, u64 stride, int (*comp)(const void*, const void*)) {
    qsort(data, size, stride, comp);
}

void random_seed(u32 seed) {
    srand(seed);
}

#ifdef PLATFORM_WINDOWS

int random() {
    return rand();
}

#endif

char* zstring_cpy(char* dest, char* src) {
    return strcpy(dest, src);
}

char* zstring_ncpy(char* dest, char* src, u64 count) {
    return strncpy(dest, src, count);
}

char* zstring_cat(char* dest, char* src) {
    return strcat(dest, src);
}

char* zstring_ncat(char* dest, char* src, u64 count) {
    return strncat(dest, src, count);
}

u64 zstring_len(char* str) {
    return strlen(str);
}

i32 zstring_cmp(char* lhs, char* rhs) {
    return strcmp(lhs, rhs);
}

i32 zstring_ncmp(char* lhs, char* rhs, u64 count) {
    return strncmp(lhs, rhs, count);
}

/***
 *    ███████ ███    ███ ███████ ███    ███  ██████  ██████  ██    ██
 *       ███  ████  ████ ██      ████  ████ ██    ██ ██   ██  ██  ██
 *      ███   ██ ████ ██ █████   ██ ████ ██ ██    ██ ██████    ████
 *     ███    ██  ██  ██ ██      ██  ██  ██ ██    ██ ██   ██    ██
 *    ███████ ██      ██ ███████ ██      ██  ██████  ██   ██    ██
 *
 *
 */

typedef enum zmemory_node_color {
    RED,
    BLACK,
} zmemory_node_color;

typedef struct zmemory_node {
    void* addr;
    char* file;
    u64 size;
    u32 line;
    zmemory_node_color color;
    struct zmemory_node* left;
    struct zmemory_node* right;
    struct zmemory_node* parent;
} zmemory_node;

typedef struct zmemory_state {
    zmemory_node* root;
    u64 total_allocated;
    zmutex mutex;
} zmemory_state;

static zmemory_state* ptr_state;

zmemory_node* create_zmemory_node(void* addr, u64 size, char* file, u32 line);
void destroy_zmemory_node(zmemory_node* node);
void left_rotate_zmemory_node(zmemory_node* node);
void right_rotate_zmemory_node(zmemory_node* node);
void log_zmemory_node(zmemory_node* node);
void insert_fixup(zmemory_node* node);
void delete_fixup(zmemory_node* node);

void zmemory_init() {
    ASSERT(ptr_state == 0);
    ptr_state = malloc(sizeof(zmemory_state));
    ptr_state->root = 0;
    ptr_state->total_allocated = 0;
    zmutex_create(&ptr_state->mutex);
    LOGT("zmemory_init");
}

void zmemory_shutdown() {
    ASSERT(ptr_state);
    if (ptr_state->root) {
        LOGE("zmemory_shutdown: memory leak");
        zmemory_log();
    }
    zmutex_destroy(&ptr_state->mutex);
    free(ptr_state);
    ptr_state = 0;
    LOGT("zmemory_shutdown");
}

void* zmemory_allocate(u64 size, char* file, u32 line) {
    ASSERT(size);

    void* block = malloc(size);
    ASSERT(block);

    zmemory_set(block, 0, size);
    zmemory_node* node = create_zmemory_node(block, size, file, line);

    zmutex_lock(&ptr_state->mutex);

    zmemory_node* root = ptr_state->root;
    if (!root) {
        ptr_state->root = node;
        node->color = BLACK;
    } else {
        while (root) {
            if ((u64)root->addr > (u64)node->addr) {
                if (!root->left) {
                    root->left = node;
                    node->parent = root;
                    break;
                }
                root = root->left;
            } else {
                if (!root->right) {
                    root->right = node;
                    node->parent = root;
                    break;
                }
                root = root->right;
            }
        }
        insert_fixup(node);
    }
    ptr_state->total_allocated += size;
    zmutex_unlock(&ptr_state->mutex);
    return block;
}

void zmemory_free(void* block) {
    ASSERT(block && ptr_state->root);

    zmutex_lock(&ptr_state->mutex);

    zmemory_node* root = ptr_state->root;
    bool block_found = 0;

    while (root) {
        if ((u64)root->addr == (u64)block) {
            if (!block_found) {
                ptr_state->total_allocated -= root->size;
                free(block);
                block_found = 1;
            }
            if (!root->left && !root->right) {
                if (root->parent) {
                    if (root->color == BLACK) {
                        delete_fixup(root);
                    }
                    if (root->parent->left == root) {
                        root->parent->left = 0;
                    } else {
                        root->parent->right = 0;
                    }
                } else {
                    ptr_state->root = 0;
                }
                destroy_zmemory_node(root);
                break;
            } else {
                zmemory_node* node;
                if (root->left) {
                    node = root->left;
                    while (node->right) {
                        node = node->right;
                    }
                } else {
                    node = root->right;
                    while (node->left) {
                        node = node->left;
                    }
                }
                root->addr = node->addr;
                root->file = node->file;
                root->size = node->size;
                root->line = node->line;
                block = node->addr;
                root = node;
            }
        } else {
            root = ((u64)root->addr > (u64)block) ? root->left : root->right;
        }
    }
    ASSERT(block_found);
    zmutex_unlock(&ptr_state->mutex);
}

void* zmemory_reallocate(void* block, u64 size) {
    ASSERT(block && size);

    void* new_block = realloc(block, size);
    ASSERT(new_block);

    zmutex_lock(&ptr_state->mutex);

    u64 old_size = zmemory_block_size(block);
    ptr_state->total_allocated -= old_size;
    ptr_state->total_allocated += size;

    if ((u64)new_block != (u64)block) {

        zmemory_node* new_node = 0;
        zmemory_node* root = ptr_state->root;

        // first delete the node
        while (root) {
            if ((u64)root->addr == (u64)block) {
                if (!new_node) {
                    new_node = create_zmemory_node(new_block, size, root->file, root->line);
                }
                if (!root->left && !root->right) {
                    if (root->parent) {
                        if (root->color == BLACK) {
                            delete_fixup(root);
                        }
                        if (root->parent->left == root) {
                            root->parent->left = 0;
                        } else {
                            root->parent->right = 0;
                        }
                    } else {
                        ptr_state->root = 0;
                    }
                    destroy_zmemory_node(root);
                    break;
                } else {
                    zmemory_node* node;
                    if (root->left) {
                        node = root->left;
                        while (node->right) {
                            node = node->right;
                        }
                    } else {
                        node = root->right;
                        while (node->left) {
                            node = node->left;
                        }
                    }
                    root->addr = node->addr;
                    root->file = node->file;
                    root->size = node->size;
                    root->line = node->line;
                    block = node->addr;
                    root = node;
                }
            } else {
                root = ((u64)root->addr > (u64)block) ? root->left : root->right;
            }
        }
        ASSERT(new_node);
        // add new node
        if (!ptr_state->root) {
            ptr_state->root = new_node;
            new_node->color = BLACK;
        } else {
            root = ptr_state->root;
            while (root) {
                if ((u64)root->addr > (u64)new_node->addr) {
                    if (!root->left) {
                        root->left = new_node;
                        new_node->parent = root;
                        break;
                    }
                    root = root->left;
                } else {
                    if (!root->right) {
                        root->right = new_node;
                        new_node->parent = root;
                        break;
                    }
                    root = root->right;
                }
            }
            insert_fixup(new_node);
        }
    }
    zmutex_unlock(&ptr_state->mutex);

    return new_block;
}

u64 zmemory_block_size(void* block) {
    ASSERT(block);
    zmemory_node* root = ptr_state->root;
    while (root) {
        if ((u64)root->addr == (u64)block) {
            return root->size;
        }
        root = ((u64)root->addr > (u64)block) ? root->left : root->right;
    }
    ASSERT(0);
    return 0;
}

void zmemory_log() {
    log_zmemory_node(ptr_state->root);
}

u64 zmemory_total_allocated() {
    return ptr_state->total_allocated;
}

void zmemory_copy(void* dest, void* src, u64 size) {
    memcpy(dest, src, size);
}

void zmemory_move(void* dest, void* src, u64 size) {
    memmove(dest, src, size);
}

void zmemory_set(void* block, i32 val, u64 size) {
    memset(block, val, size);
}

int zmemory_compare(void* block1, void* block2, u64 size) {
    return memcmp(block1, block2, size);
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

zmemory_node* create_zmemory_node(void* addr, u64 size, char* file, u32 line) {
    zmemory_node* node = malloc(sizeof(zmemory_node));
    node->addr = addr;
    node->file = file;
    node->size = size;
    node->line = line;
    node->color = RED;
    node->left = 0;
    node->right = 0;
    node->parent = 0;
    return node;
}

void destroy_zmemory_node(zmemory_node* node) {
    if (!node) {
        return;
    }
    destroy_zmemory_node(node->left);
    destroy_zmemory_node(node->right);
    free(node);
}

void log_zmemory_node(zmemory_node* node) {
    if (!node) {
        return;
    }
    LOGE("addr = %p , size = %u , %s:%d ", node->addr, node->size, node->file, node->line);
    log_zmemory_node(node->left);
    log_zmemory_node(node->right);
}

void left_rotate_zmemory_node(zmemory_node* node) {
    if (!node || !node->right) {
        return;
    }
    zmemory_node* parent = node->parent;
    zmemory_node* right_child = node->right;
    if (parent) {
        if (parent->left == node) {
            parent->left = right_child;
        } else {
            parent->right = right_child;
        }
    } else {
        ptr_state->root = right_child;
    }
    right_child->parent = parent;

    node->right = right_child->left;
    if (node->right) {
        node->right->parent = node;
    }
    right_child->left = node;
    node->parent = right_child;
}

void right_rotate_zmemory_node(zmemory_node* node) {
    if (!node || !node->left) {
        return;
    }
    zmemory_node* parent = node->parent;
    zmemory_node* left_child = node->left;
    if (parent) {
        if (parent->left == node) {
            parent->left = left_child;
        } else {
            parent->right = left_child;
        }
    } else {
        ptr_state->root = left_child;
    }
    left_child->parent = parent;

    node->left = left_child->right;
    if (node->left) {
        node->left->parent = node;
    }
    left_child->right = node;
    node->parent = left_child;
}

void insert_fixup(zmemory_node* node) {
    while (node->parent && node->parent->color == RED) {
        zmemory_node* uncle = (node->parent->parent->left == node->parent) ? node->parent->parent->right : node->parent->parent->left;
        if (uncle && uncle->color == RED) {
            uncle->color = BLACK;
            node->parent->color = BLACK;
            node->parent->parent->color = RED;
            node = node->parent->parent;
            continue;
        }
        if (node->parent->parent->left == node->parent) {
            if (node->parent->right == node) {
                node = node->parent;
                left_rotate_zmemory_node(node);
            }
            right_rotate_zmemory_node(node->parent->parent);
            node->parent->color = BLACK;
            node->parent->right->color = RED;
        } else {
            if (node->parent->left == node) {
                node = node->parent;
                right_rotate_zmemory_node(node);
            }
            left_rotate_zmemory_node(node->parent->parent);
            node->parent->color = BLACK;
            node->parent->left->color = RED;
        }
        break;
    }
    if (!node->parent) {
        node->color = BLACK;
    }
}

void delete_fixup(zmemory_node* node) {
    while (1) {
        zmemory_node* sibling = (node->parent->left == node) ? node->parent->right : node->parent->left;

        if (!sibling || sibling->color == BLACK) {
            if (!sibling || ((!sibling->left || sibling->left->color == BLACK) &&
                             (!sibling->right || sibling->right->color == BLACK))) {
                if (sibling) {
                    sibling->color = RED;
                }
                if (node->parent->color == RED) {
                    node->parent->color = BLACK;
                    break;
                }
                node = node->parent;
                if (!node->parent) {
                    node->color = BLACK;
                    break;
                }
            } else {
                zmemory_node *far, *near;
                if (node->parent->left == node) {
                    far = sibling->right;
                    near = sibling->left;
                } else {
                    far = sibling->left;
                    near = sibling->right;
                }
                if (near && near->color == RED && (far == 0 || far->color == BLACK)) {
                    sibling->color = RED;
                    near->color = BLACK;
                    if (sibling->left == near) {
                        right_rotate_zmemory_node(sibling);
                    } else {
                        left_rotate_zmemory_node(sibling);
                    }
                    far = sibling;
                    sibling = near;
                }

                if (node->parent->color == RED) {
                    node->parent->color = BLACK;
                    sibling->color = RED;
                }
                far->color = BLACK;

                if (sibling->left == far) {
                    right_rotate_zmemory_node(sibling->parent);
                } else {
                    left_rotate_zmemory_node(sibling->parent);
                }

                break;
            }
        } else {
            node->parent->color = RED;
            sibling->color = BLACK;
            if (node->parent->left == node) {
                left_rotate_zmemory_node(node->parent);
            } else {
                right_rotate_zmemory_node(node->parent);
            }
        }
    }
}