#include "BinarySearchTree.h"
#include <string.h>
#include <stdlib.h>

typedef struct BSTNode {
    char *key;
    Department *dept;
    struct BSTNode *left;
    struct BSTNode *right;
} BSTNode;

typedef struct {
    BSTNode *root;
    size_t size;
} BST;

static BSTNode *create(const char *key, Department *dep) {
    BSTNode *node = malloc(sizeof(BSTNode));
    if ((node == NULL)) return NULL;

    node->key = strdup(key);
    if (node->key == NULL) {
        free(node);
        return NULL;
    }

    node->dept = dep;
    node->left = NULL;
    node->right = NULL;

    return node;
}

static BSTNode *find_min(BSTNode *node) {
    while (node && node->left) {
        node = node->left;
    }

    return node;
}

static Status insert_node(BSTNode **root, const char *key, Department *dep) {
    BSTNode **cur = root;
    while (*cur) {
        int cmp = strcmp(key, (*cur)->key);
        if (cmp == 0) {
            return ERR_DUP;
        } else if (cmp < 0) {
            cur = &(*cur)->left;
        } else {
            cur = &(*cur)->right;
        }
    }

    BSTNode *node = create(key, dep);
    if (!node) return ERR_ALLOC;

    *cur = node;

    return OK;
}

static BSTNode *remove_node(BSTNode *root, const char *key, Department **out_dept, int *out_removed) {
    if (!root) return NULL;

    int cmp = strcmp(key, root->key);
    if (cmp < 0) {
        root->left = remove_node(root->left, key, out_dept, out_removed);
    } else if (cmp > 0) {
        root->right = remove_node(root->right, key, out_dept, out_removed);
    } else {
        *out_removed = 1;
        if (out_dept) *out_dept = root->dept;

        if (!root->left) {
            BSTNode *right = root->right;
            free(root->key);
            free(root);
            return right;
        }
        if (!root->right) {
            BSTNode *left = root->left;
            free(root->key);
            free(root);
            return left;
        }

        BSTNode *s = find_min(root->right);
        char *new_key = strdup(s->key);
        if (new_key == NULL) return NULL;

        free(root->key);

        root->key = new_key;
        root->dept = s->dept;

        root->right = remove_node(root->right, s->key, NULL, out_removed);

    }
    return root;
}

static int inorder_visit(const BSTNode *node, MapVisitFn fn, void *user_data) {
    if (!node) return 0;

    if (inorder_visit(node->left, fn, user_data) != 0) return 1;
    if (fn(node->key, node->dept, user_data) != 0) return 1;
    if (inorder_visit(node->right, fn, user_data) != 0) return 1;

    return 0;
}

static void free_tree(BSTNode *node) {
    if (!node) return;
    free_tree(node->left);
    free_tree(node->right);
    free(node->key);
    free(node);
}

static Status bst_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;

    BST *map = malloc(sizeof(BST));
    if (!map) return ERR_ALLOC;

    map->root = NULL;
    map->size = 0;
    *out_impl = map;
    return OK;
}

static Status bst_put(void *impl, const char *key, Department *dep) {
    BST *map = (BST *)impl;
    if (!map || !key || !dep) return ERR_ARGS;

    Status st = insert_node(&map->root, key, dep);
    if (st == OK)
        map->size++;
    return st;
}

static Status bst_get(const void *impl, const char *key, Department **out_dept) {
    const BST *map = (const BST *)impl;
    if (!map || !key || !out_dept) return ERR_ARGS;

    const BSTNode *cur = map->root;
    while (cur) {
        int cmp = strcmp(key, cur->key);
        if (cmp == 0) {
            *out_dept = cur->dept;
            return OK;
        } else if (cmp < 0) {
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    return ERR_NOT_FOUND;
}

static Status bst_remove(void *impl, const char *key, Department **out_dept) {
    BST *map = (BST *)impl;
    if (!map || !key || !out_dept) return ERR_ARGS;

    int removed = 0;
    map->root = remove_node(map->root, key, out_dept, &removed);
    if (!removed) return ERR_NOT_FOUND;

    map->size--;

    return OK;
}

static Status bst_foreach(const void *impl, MapVisitFn fn, void *user_data) {
    const BST *map = (const BST *)impl;
    if (!map || !fn) return ERR_ARGS;

    inorder_visit(map->root, fn, user_data);

    return OK;
}

static size_t bst_size(const void *impl) {
    const BST *map = (const BST *)impl;
    return map ? map->size : 0;
}

static void bst_free(void *impl) {
    BST *map = (BST*)impl;
    if (!map) return;

    free_tree(map->root);
    free(map);
}

static const MapVTable BST_VTABLE = {
    .put = bst_put,
    .get = bst_get,
    .remove = bst_remove,
    .foreach = bst_foreach,
    .size = bst_size,
    .free = bst_free
};

const MapVTable *binary_search_tree_get_vtable(void) {
    return &BST_VTABLE;
}

Status binary_search_tree_create_impl(void **out_impl) {
    return bst_create(out_impl);
}