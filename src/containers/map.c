#include "map.h"
#include "zmemory.h"
#include "logger.h"

typedef enum map_node_color {
    RED,
    BLACK,
} map_node_color;

typedef struct map_node {
    void* key;
    void* val;
    struct map_node* left;
    struct map_node* right;
    struct map_node* parent;
    map_node_color color;
} map_node;

typedef struct map {
    map_node* root;
    u64 key_stride;
    u64 val_stride;
    u64 size;
    int (*comp)(const void*, const void*);
} map;

map_node* map_node_create(void* key, void* val, u64 key_stride, u64 val_stride);
void map_node_destroy(map_node* node);
void map_node_insert_fix_up(map* mp, map_node* node);
void map_node_remove_fix_up(map* mp, map_node* node);

/***
 *    ███    ███  █████  ██████
 *    ████  ████ ██   ██ ██   ██
 *    ██ ████ ██ ███████ ██████
 *    ██  ██  ██ ██   ██ ██
 *    ██      ██ ██   ██ ██
 *
 *
 */

map* _map_create(u64 key_stride, u64 val_stride, int (*comp)(const void*, const void*)) {
    ASSERT(key_stride && val_stride);

    map* mp = malloc(sizeof(map));
    mp->root = 0;
    mp->key_stride = key_stride;
    mp->val_stride = val_stride;
    mp->size = 0;
    mp->comp = comp;
    return mp;
}

void map_destroy(map* mp) {
    ASSERT(mp);
    if (mp->root) {
        map_node_destroy(mp->root);
    }
    free(mp);
}

void _map_insert(map* mp, void* key, void* val) {
    ASSERT(mp);
    map_node* node = map_node_create(key, val, mp->key_stride, mp->val_stride);
    if (mp->root == 0) {
        mp->root = node;
        mp->root->color = BLACK;
    } else {
        map_node* root = mp->root;
        while (1) {
            if (memcmp(key, root->key, mp->key_stride) == 0) {
                memcpy(root->val, val, mp->val_stride);
                map_node_destroy(node);
                return;
            }
            if (mp->comp(root->key, key) > 0) {
                if (root->left == 0) {
                    root->left = node;
                    node->parent = root;
                    break;
                }
                root = root->left;
            } else {
                if (root->right == 0) {
                    root->right = node;
                    node->parent = root;
                    break;
                }
                root = root->right;
            }
        }
        if (node->parent->color == RED) {
            map_node_insert_fix_up(mp, node);
        }
    }
    mp->size += 1;
}

void _map_remove(map* mp, void* key) {
    ASSERT(mp);

    if (mp->root == 0) {
        LOGE("map_remove: map is empty");
        ASSERT(0);
    }
    map_node* root = mp->root;
    void* k = malloc(mp->key_stride);
    memcpy(k, key, mp->key_stride);
    while (1) {
        if (memcmp(root->key, k, mp->key_stride) == 0) {
            if (root->left == 0 && root->right == 0) {
                if (root->color == BLACK) {
                    if (root->parent == 0) {
                        mp->root = 0;
                    } else {
                        map_node_remove_fix_up(mp, root);
                    }
                }
                if (root->parent) {
                    if (root->parent->left == root) {
                        root->parent->left = 0;
                    } else {
                        root->parent->right = 0;
                    }
                }
                map_node_destroy(root);
                break;

            } else if (root->right) {
                map_node* next = root->right;
                while (next->left) {
                    next = next->left;
                }
                memcpy(root->key, next->key, mp->key_stride);
                memcpy(root->val, next->val, mp->val_stride);
                memcpy(k, next->key, mp->key_stride);
                root = next;
            } else {
                map_node* prev = root->left;
                while (prev->right) {
                    prev = prev->right;
                }
                memcpy(root->key, prev->key, mp->key_stride);
                memcpy(root->val, prev->val, mp->val_stride);
                memcpy(k, prev->key, mp->key_stride);
                root = prev;
            }
        } else if (mp->comp(root->key, k) > 0) {
            root = root->left;
        } else {
            root = root->right;
        }
    }
    free(k);
    mp->size -= 1;
}

u64 map_size(map* mp) {
    ASSERT(mp);
    return mp->size;
}

void map_clear(map* mp) {
    ASSERT(mp);
    map_node_destroy(mp->root);
    mp->size = 0;
    mp->root = 0;
}

void* map_get_value(map* mp, void* key) {
    ASSERT(mp);
    if (mp->root == 0) {
        LOGE("map_remove : map has zero nodes ");
        ASSERT(0);
    }

    map_node* temp = mp->root;
    while (temp) {

        if (memcmp(temp->key, key, mp->key_stride) == 0) {
            return temp->val;
        }

        if (mp->comp(temp->key, key) > 0) {
            temp = temp->left;
        } else {
            temp = temp->right;
        }
    }

    LOGW("map_data : invalid key");
    ASSERT(0);

    return 0;
}

bool map_contains(map* mp, void* key) {
    ASSERT(mp);

    map_node* temp = mp->root;
    bool found = 0;
    while (temp) {

        if (memcmp(temp->key, key, mp->key_stride) == 0) {
            found = 1;
            break;
        }

        if (mp->comp(temp->key, key) > 0) {
            temp = temp->left;
        } else {
            temp = temp->right;
        }
    }

    return found;
}

map_iterator* map_begin(map* mp) {
    ASSERT(mp);
    map_node* temp = mp->root;
    while (temp && temp->left) {
        temp = temp->left;
    }
    return (map_iterator*)temp;
}

map_iterator* map_next(map* mp, map_iterator* it) {
    ASSERT(mp && it);
    map_node* node = (map_node*)it;

    if (node->right) {
        map_node* temp = node->right;
        while (temp->left) {
            temp = temp->left;
        }
        return (map_iterator*)temp;
    }

    map_node* temp = mp->root;
    map_node* next = 0;

    while (temp) {
        if (memcmp(temp->key, node->key, mp->key_stride) == 0) {
            break;
        }
        if (mp->comp(temp->key, node->key) > 0) {
            next = temp;
            temp = temp->left;
        } else {
            temp = temp->right;
        }
    }
    return (map_iterator*)next;
}

map_iterator* map_end() {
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

map_node* map_node_create(void* key, void* val, u64 key_stride, u64 val_stride) {
    map_node* node = malloc(sizeof(map_node) + key_stride + val_stride);
    // FIXIT data alignment errors
    node->key = (void*)((u64)node + sizeof(map_node));
    node->val = (void*)((u64)node + sizeof(map_node) + key_stride);
    node->color = RED;
    node->left = 0;
    node->right = 0;
    node->parent = 0;
    memcpy(node->key, key, key_stride);
    memcpy(node->val, val, val_stride);
    return node;
}

void map_node_destroy(map_node* node) {
    if (!node) {
        return;
    }
    map_node_destroy(node->left);
    map_node_destroy(node->right);
    free(node);
}

void map_node_left_rotate(map* mp, map_node* node) {
    if (node == 0 || node->right == 0) {
        return;
    }
    map_node* parent = node->parent;
    map_node* right = node->right;

    if (parent) {
        if (parent->left == node) {
            parent->left = right;
        } else {
            parent->right = right;
        }
    } else {
        mp->root = right;
    }
    right->parent = parent;

    node->right = right->left;
    if (right->left) {
        right->left->parent = node;
    }

    right->left = node;
    node->parent = right;
}

void map_node_right_rotate(map* mp, map_node* node) {
    if (node == 0 || node->left == 0) {
        return;
    }
    map_node* parent = node->parent;
    map_node* left = node->left;

    if (parent) {
        if (parent->left == node) {
            parent->left = left;
        } else {
            parent->right = left;
        }
    } else {
        mp->root = left;
    }
    left->parent = parent;

    node->left = left->right;
    if (left->right) {
        left->right->parent = node;
    }

    left->right = node;
    node->parent = left;
}

void map_node_insert_fix_up(map* mp, map_node* node) {
    while (node->parent && node->parent->color == RED) {

        map_node* uncle = 0;
        if (node->parent->parent->left == node->parent) {
            uncle = node->parent->parent->right;
        } else {
            uncle = node->parent->parent->left;
        }

        if (uncle && uncle->color == RED) {
            uncle->color = BLACK;
            node->parent->color = BLACK;
            node->parent->parent->color = RED;
            node = node->parent->parent;
        } else if (node->parent->parent->left == node->parent && node->parent->left != node) {
            node = node->parent;
            map_node_left_rotate(mp, node);
        } else if (node->parent->parent->right == node->parent && node->parent->right != node) {
            node = node->parent;
            map_node_right_rotate(mp, node);
        } else {
            node->parent->color = BLACK;
            node->parent->parent->color = RED;
            if (node->parent->left == node) {
                map_node_right_rotate(mp, node->parent->parent);
            } else {
                map_node_left_rotate(mp, node->parent->parent);
            }
            break;
        }
    }
    mp->root->color = BLACK;
}

void map_node_remove_fix_up(map* mp, map_node* node) {

    while (1) {
        map_node* sibling = 0;
        if (node->parent->left == node) {
            sibling = node->parent->right;
        } else {
            sibling = node->parent->left;
        }

        if (sibling && sibling->color == RED) {
            sibling->color = BLACK;
            node->parent->color = RED;
            if (node->parent->left == node) {
                map_node_left_rotate(mp, node->parent);
            } else {
                map_node_right_rotate(mp, node->parent);
            }
        } else {
            if (sibling == 0 ||
                ((sibling->left == 0 || sibling->left->color == BLACK) &&
                 (sibling->right == 0 || sibling->right->color == BLACK))) {
                if (sibling) {
                    sibling->color = RED;
                    if (sibling->parent->color == RED) {
                        sibling->parent->color = BLACK;
                        break;
                    }
                }
                node = node->parent;
                if (node->parent == 0) {
                    node->color = BLACK;
                    break;
                }
            } else {
                map_node *near = 0, *far = 0;
                if (node->parent->left == node) {
                    near = sibling->left;
                    far = sibling->right;
                } else {
                    near = sibling->right;
                    far = sibling->left;
                }

                if (near && near->color == RED && (far == 0 || far->color == BLACK)) {
                    sibling->color = RED;
                    near->color = BLACK;
                    if (sibling->left == near) {
                        map_node_right_rotate(mp, sibling);
                    } else {
                        map_node_left_rotate(mp, sibling);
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
                    map_node_right_rotate(mp,sibling->parent);
                } else {
                    map_node_left_rotate(mp,sibling->parent);
                }

                break;
            }
        }
    }
    mp->root->color = BLACK;
}