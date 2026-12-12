#include "Trie.h"
#include <stdlib.h>
#include <string.h>

#define ALPHABET_SIZE 256

typedef struct TrieNode {
    struct TrieNode *children[ALPHABET_SIZE];
    Department *dept;
} TrieNode;

typedef struct {
    TrieNode *root;
    size_t size;
} Trie;

static TrieNode *create(void) {
    return calloc(1, sizeof(TrieNode));
}

static int has_children(const TrieNode *node) {
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (node->children[i] != NULL) return 1;
    }

    return 0;
}

static void free_node(TrieNode *node) {
    if (!node) return;

    for (int i = 0; i < ALPHABET_SIZE; i++) {
        free_node(node->children[i]);
    }
    free(node);
}

static int dfs_visit(const TrieNode *node, char **buf, size_t depth, size_t *cap, MapVisitFn fn, void *user_data) {
    if (!node) return 0;

    if (node->dept != NULL) {
        (*buf)[depth] = '\0';
        if (fn(*buf, node->dept, user_data) != 0)
            return 1;
    }

    if (depth + 2 > *cap) {
        size_t new_cap = (*cap) * 2;
        char *new_buf = realloc(*buf, new_cap);
        if (!new_buf) return 1;
        *buf = new_buf;
        *cap = new_cap;
    }

    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (node->children[i] != NULL) {
            (*buf)[depth] = (char)i;
            if (dfs_visit(node->children[i], buf, depth + 1, cap, fn, user_data))
                return 1;
        }
    }

    return 0;
}

static Status trie_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;

    Trie *map = malloc(sizeof(Trie));
    if (!map) return ERR_ALLOC;

    map->root = create();
    if (!map->root) {
        free(map);
        return ERR_ALLOC;
    }

    map->size = 0;
    
    *out_impl = map;

    return OK;
}

static Status trie_put(void *impl, const char *key, Department *dept) {
    Trie *map = (Trie*)impl;
    if (!map || !key || !dept) return ERR_ARGS;

    TrieNode* cur = map->root;

    for (size_t i = 0; key[i] != '\0'; i++) {
        unsigned char c = (unsigned char)key[i];
        if (cur->children[c] == NULL) {
            cur->children[c] = create();
            if (!cur->children[c]) {
                return ERR_ALLOC;
            }
        }
        cur = cur->children[c];
    }

    if (cur->dept != NULL) {
        return ERR_DUP;
    }

    cur->dept = dept;
    map->size++;

    return OK;
}

static Status trie_get(const void *impl, const char *key, Department **out_dept) {
    const Trie *map = (const Trie *)impl;
    if (!map || !key || !out_dept) return ERR_ARGS;

    const TrieNode *cur = map->root;
    for (size_t i = 0; key[i] != '\0'; i++) {
        unsigned char c = (unsigned char)key[i];
        if (cur->children[c] == NULL) {
            return ERR_NOT_FOUND;
        }
        cur = cur->children[c];
    }

    if (cur->dept == NULL) {
        return ERR_NOT_FOUND;
    }

    *out_dept = cur->dept;
    return OK;
}

static TrieNode *remove_recursive(TrieNode *node, const char *key, size_t depth, Department **out_dept, int *out_removed) {
    if (!node) return NULL;

    if (key[depth] == '\0') {
        if (node->dept != NULL) {
            *out_removed = 1;
            if (out_dept) *out_dept = node->dept;
            node->dept = NULL;
        }
        if (depth > 0 && !has_children(node)) {
            free(node);
            return NULL;
        }
        return node;
    }

    unsigned char c = (unsigned char)key[depth];
    node->children[c] = remove_recursive(node->children[c], key, depth + 1, out_dept, out_removed);

    if (depth > 0 && node->dept == NULL && !has_children(node)) {
        free(node);
        return NULL;
    }

    return node;
}

static Status trie_remove(void *impl, const char *key, Department **out_dept) {
    Trie *map = (Trie *)impl;
    if (!map || !key || !out_dept) return ERR_ARGS;

    int removed = 0;
    map->root = remove_recursive(map->root, key, 0, out_dept, &removed);
    if (!removed) return ERR_NOT_FOUND;

    map->size--;
    return OK;
}

static Status trie_foreach(const void *impl, MapVisitFn fn, void *user_data) {
    const Trie *map = (const Trie *)impl;
    if (!map || !fn) return ERR_ARGS;

    size_t cap = 64;
    char *buf = malloc(cap);
    if (!buf) return ERR_ALLOC;

    dfs_visit(map->root, &buf, 0, &cap, fn, user_data);

    free(buf);
    return OK;
}

static size_t trie_size(const void *impl) {
    const Trie *map = (const Trie *)impl;
    return map ? map->size : 0;
}

static void trie_free(void *impl) {
    Trie *map = (Trie *)impl;
    if (!map) return;

    free_node(map->root);
    free(map);
}

static const MapVTable TRIE_VTABLE = {
    .put = trie_put,
    .get = trie_get,
    .remove = trie_remove,
    .foreach = trie_foreach,
    .size = trie_size,
    .free = trie_free
};

const MapVTable *trie_get_vtable(void) {
    return &TRIE_VTABLE;
}

Status trie_create_impl(void **out_impl) {
    return trie_create(out_impl);
}