#include "HashSet.h"
#include <stdlib.h>
#include <string.h>

#define INIT_BUC 16

typedef struct HashNode {
    char *key;
    Department *dept;
    struct HashNode *next;
} HashNode;

typedef struct {
    HashNode **buckets;
    size_t bucket_count;
    size_t size;
} HashSet;

static size_t hash_str(const char *str) {
    size_t hash = 5381;
    int c;
    while ((c = (unsigned char)*str++)) {
        hash = ((hash << 5) + hash) + (size_t)c;
    }
    return hash;
}

struct  HashNode *find_node(const HashSet *map, const char *key, size_t *out_bucket_idx) {
    size_t idx = hash_str(key) % map->bucket_count;
    if (out_bucket_idx) *out_bucket_idx = idx;

    HashNode *cur = map->buckets[idx];
    while (cur) {
        if (strcmp(cur->key, key) == 0) {
            return cur;
        }
        cur = cur->next;
    }

    return NULL;
}

static Status hs_rehash(HashSet *map) {
    size_t new_count = map->bucket_count * 2;
    HashNode **new_buckets = calloc(new_count, sizeof(HashNode *));
    if (!new_buckets) return ERR_ALLOC;

    for (size_t i = 0; i < map->bucket_count; i++) {
        HashNode *cur = map->buckets[i];
        while (cur) {
            HashNode *next = cur->next;
            size_t new_idx = hash_str(cur->key) % new_count;

            cur->next = new_buckets[new_idx];
            new_buckets[new_idx] = cur;

            cur = next;
        }
    }

    free(map->buckets);
    map->buckets = new_buckets;
    map->bucket_count = new_count;

    return OK;
}

static Status hs_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;

    HashSet *map = malloc(sizeof(HashSet));
    if (map == NULL) return ERR_ALLOC;

    map->buckets = calloc(INIT_BUC, sizeof(HashNode *));
    if (!map->buckets) {
        free(map);
        return ERR_ALLOC;
    }

    map->bucket_count = INIT_BUC;
    map->size = 0;
    *out_impl = map;

    return OK;
}

static Status hs_put(void *impl, const char *key, Department *dep) {
    HashSet *map = (HashSet*)impl;
    if (!map || !key || !dep) return ERR_ARGS;

    size_t idx = 0;
    if (find_node(map, key, &idx) != NULL) {
        return ERR_DUP;
    }

    if (map->size * 4 >= map->bucket_count * 3) {
        Status st = hs_rehash(map);
        if (st != OK) return st;

        idx = hash_str(key) % map->bucket_count;
    }

    HashNode *node = malloc(sizeof(HashNode));
    if (node == NULL) return ERR_ALLOC;

    node->key = strdup(key);
    if (node->key == NULL) {
        free(node);
        return ERR_ALLOC;
    }

    node->dept = dep;
    node->next = map->buckets[idx];
    map->buckets[idx] = node;
    map->size++;

    return OK;
}

static Status hs_get(const void *impl, const char *key, Department **out_dep) {
    const HashSet *map = (const HashSet *)impl;
    if (!map || !key || !out_dep) return ERR_ARGS;

    HashNode *node = find_node(map, key, NULL);
    if (!node) return ERR_NOT_FOUND;

    *out_dep = node->dept;

    return OK;
}

static Status hs_remove(void *impl, const char *key, Department **out_dep) {
    HashSet *map = (HashSet *)impl;
    if (!map || !key || !out_dep) return ERR_ARGS; 
    
    size_t idx = hash_str(key) % map->bucket_count;
    HashNode *cur = map->buckets[idx];
    HashNode *prev = NULL;

    while (cur) {
        if (strcmp(cur->key, key) == 0) {
            if (prev) {
                prev->next = cur->next;
            } else {
                map->buckets[idx] = cur->next;
            }

            *out_dep = cur->dept;
            free(cur->key);
            free(cur);
            map->size--;
            
            return OK;
        }
        prev = cur;
        cur = cur->next;
    }
    return ERR_NOT_FOUND;
}

static Status hs_foreach(const void *impl, MapVisitFn fn, void *user_data) {
    const HashSet *map = (const HashSet *)impl;
    if (!map || !fn) return ERR_ARGS;

    for (size_t i = 0; i < map->bucket_count; i++) {
        HashNode *cur = map->buckets[i];
        while (cur) {
            HashNode *next = cur->next;
            if (fn(cur->key, cur->dept, user_data) != 0) 
                return OK;
            cur = next;
        }
    }
    return OK;
}


static size_t hs_size(const void *impl) {
    const HashSet *map = (const HashSet *)impl;
    return map ? map->size : 0;
}

static void hs_free(void *impl) {
    HashSet *map = (HashSet *) impl;
    if (!map) return;

    for (size_t i = 0 ; i < map->bucket_count; i++) {
        HashNode *cur = map->buckets[i];
        while (cur) {
            HashNode *next = cur->next;
            free(cur->key);
            free(cur);
            cur = next;
        }
    }

    free(map->buckets);
    free(map);
}

static const MapVTable HASH_SET_VTABLE = {
    .put = hs_put,
    .get = hs_get,
    .remove = hs_remove,
    .foreach = hs_foreach,
    .size = hs_size,
    .free = hs_free
};

const MapVTable *hash_set_get_vtable(void) {
    return &HASH_SET_VTABLE;
}

Status hash_set_create_impl(void **out_impl) {
    return hs_create(out_impl);
}