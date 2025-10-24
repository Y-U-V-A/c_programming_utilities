#include "set.h"
#include "zmemory.h"
#include "logger.h"

typedef enum set_node_color {
    RED,
    BLACK,
} set_node_color;

typedef struct set_node {
    void* key;
    struct set_node* left;
    struct set_node* right;
    struct set_node* parent;
    set_node_color color;
} set_node;

typedef struct set {
    set_node* root;
    u64 key_stride;
    u64 size;
    int (*comp)(const void*, const void*);
} set;

set_node* set_node_create(void* key, u64 key_stride);
void set_node_destroy(set_node* node);
void set_node_insert_fix_up(set* st, set_node* node);
void set_node_remove_fix_up(set* st, set_node* node);

/***
 *    ███    ███  █████  ██████
 *    ████  ████ ██   ██ ██   ██
 *    ██ ████ ██ ███████ ██████
 *    ██  ██  ██ ██   ██ ██
 *    ██      ██ ██   ██ ██
 *
 *
 */

set* _set_create(u64 key_stride, int (*comp)(const void*, const void*)) {
    ASSERT(key_stride);

    set* st = malloc(sizeof(set));
    st->root = 0;
    st->key_stride = key_stride;
    st->size = 0;
    st->comp = comp;
    return st;
}

void set_destroy(set* st) {
    ASSERT(st);
    if (st->root) {
        set_node_destroy(st->root);
    }
    free(st);
}

void _set_insert(set* st, void* key) {
    ASSERT(st);
    set_node* node = set_node_create(key, st->key_stride);
    if (st->root == 0) {
        st->root = node;
        st->root->color = BLACK;
    } else {
        set_node* root = st->root;
        while (1) {
            if (memcmp(key, root->key, st->key_stride) == 0) {
                set_node_destroy(node);
                return;
            }
            if (st->comp(root->key, key) > 0) {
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
            set_node_insert_fix_up(st, node);
        }
    }
    st->size += 1;
}

void _set_remove(set* st, void* key) {
    ASSERT(st);

    if (st->root == 0) {
        LOGE("set_remove: set is empty");
        ASSERT(0);
    }
    set_node* root = st->root;
    void* k = malloc(st->key_stride);
    memcpy(k, key, st->key_stride);
    while (1) {
        if (memcmp(root->key, k, st->key_stride) == 0) {
            if (root->left == 0 && root->right == 0) {
                if (root->color == BLACK) {
                    if (root->parent == 0) {
                        st->root = 0;
                    } else {
                        set_node_remove_fix_up(st, root);
                    }
                }
                if (root->parent) {
                    if (root->parent->left == root) {
                        root->parent->left = 0;
                    } else {
                        root->parent->right = 0;
                    }
                }
                set_node_destroy(root);
                break;

            } else if (root->right) {
                set_node* next = root->right;
                while (next->left) {
                    next = next->left;
                }
                memcpy(root->key, next->key, st->key_stride);
                memcpy(k, next->key, st->key_stride);
                root = next;
            } else {
                set_node* prev = root->left;
                while (prev->right) {
                    prev = prev->right;
                }
                memcpy(root->key, prev->key, st->key_stride);
                memcpy(k, prev->key, st->key_stride);
                root = prev;
            }
        } else if (st->comp(root->key, k) > 0) {
            root = root->left;
        } else {
            root = root->right;
        }
    }
    free(k);
    st->size -= 1;
}

u64 set_size(set* st) {
    ASSERT(st);
    return st->size;
}

void set_clear(set* st) {
    ASSERT(st);
    set_node_destroy(st->root);
    st->size = 0;
    st->root = 0;
}

bool set_contains(set* st, void* key) {
    ASSERT(st);

    set_node* temp = st->root;
    bool found = 0;
    while (temp) {

        if (memcmp(temp->key, key, st->key_stride) == 0) {
            found = 1;
            break;
        }

        if (st->comp(temp->key, key) > 0) {
            temp = temp->left;
        } else {
            temp = temp->right;
        }
    }

    return found;
}

set_iterator* set_begin(set* st) {
    ASSERT(st);
    set_node* temp = st->root;
    while (temp && temp->left) {
        temp = temp->left;
    }
    return (set_iterator*)temp;
}

set_iterator* set_next(set* st, set_iterator* it) {
    ASSERT(st && it);
    set_node* node = (set_node*)it;

    if (node->right) {
        set_node* temp = node->right;
        while (temp->left) {
            temp = temp->left;
        }
        return (set_iterator*)temp;
    }

    set_node* temp = st->root;
    set_node* next = 0;

    while (temp) {
        if (memcmp(temp->key, node->key, st->key_stride) == 0) {
            break;
        }
        if (st->comp(temp->key, node->key) > 0) {
            next = temp;
            temp = temp->left;
        } else {
            temp = temp->right;
        }
    }
    return (set_iterator*)next;
}

set_iterator* set_end() {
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

set_node* set_node_create(void* key, u64 key_stride) {
    set_node* node = malloc(sizeof(set_node) + key_stride);
    node->key = (void*)((u64)node + sizeof(set_node));
    node->color = RED;
    node->left = 0;
    node->right = 0;
    node->parent = 0;
    memcpy(node->key, key, key_stride);
    return node;
}

void set_node_destroy(set_node* node) {
    if (!node) {
        return;
    }
    set_node_destroy(node->left);
    set_node_destroy(node->right);
    free(node);
}

void set_node_left_rotate(set* st, set_node* node) {
    if (node == 0 || node->right == 0) {
        return;
    }
    set_node* parent = node->parent;
    set_node* right = node->right;

    if (parent) {
        if (parent->left == node) {
            parent->left = right;
        } else {
            parent->right = right;
        }
    } else {
        st->root = right;
    }
    right->parent = parent;

    node->right = right->left;
    if (right->left) {
        right->left->parent = node;
    }

    right->left = node;
    node->parent = right;
}

void set_node_right_rotate(set* st, set_node* node) {
    if (node == 0 || node->left == 0) {
        return;
    }
    set_node* parent = node->parent;
    set_node* left = node->left;

    if (parent) {
        if (parent->left == node) {
            parent->left = left;
        } else {
            parent->right = left;
        }
    } else {
        st->root = left;
    }
    left->parent = parent;

    node->left = left->right;
    if (left->right) {
        left->right->parent = node;
    }

    left->right = node;
    node->parent = left;
}

void set_node_insert_fix_up(set* st, set_node* node) {
    while (node->parent && node->parent->color == RED) {

        set_node* uncle = 0;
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
            set_node_left_rotate(st, node);
        } else if (node->parent->parent->right == node->parent && node->parent->right != node) {
            node = node->parent;
            set_node_right_rotate(st, node);
        } else {
            node->parent->color = BLACK;
            node->parent->parent->color = RED;
            if (node->parent->left == node) {
                set_node_right_rotate(st, node->parent->parent);
            } else {
                set_node_left_rotate(st, node->parent->parent);
            }
            break;
        }
    }
    st->root->color = BLACK;
}

void set_node_remove_fix_up(set* st, set_node* node) {

    while (1) {
        set_node* sibling = 0;
        if (node->parent->left == node) {
            sibling = node->parent->right;
        } else {
            sibling = node->parent->left;
        }

        if (sibling && sibling->color == RED) {
            sibling->color = BLACK;
            node->parent->color = RED;
            if (node->parent->left == node) {
                set_node_left_rotate(st, node->parent);
            } else {
                set_node_right_rotate(st, node->parent);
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
                set_node *near = 0, *far = 0;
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
                        set_node_right_rotate(st, sibling);
                    } else {
                        set_node_left_rotate(st, sibling);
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
                    set_node_right_rotate(st,sibling->parent);
                } else {
                    set_node_left_rotate(st,sibling->parent);
                }

                break;
            }
        }
    }
    st->root->color = BLACK;
}