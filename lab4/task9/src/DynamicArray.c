#include "DynamicArray.h"
#include <string.h>
#include <stdlib.h>

typedef struct {
    char *key;
    Department *dept;
} MapEntry;

typedef struct {
    MapEntry *data;
    size_t size;
    size_t cap;
} DynamicArray;


static Status da_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;

    DynamicArray *da = malloc(sizeof(DynamicArray));
    if (da == NULL) return ERR_ALLOC;

    da->data = NULL;
    da->size = da->cap = 0;

    *out_impl = da;

    return OK;
}

static size_t bin_search(const DynamicArray *map, const char *key, int *out_found) {
    size_t left = 0, right = map->size;
    *out_found = 0;

    while (left < right) {
        size_t mid = left + (right - left) / 2;
        int cmp = strcmp(map->data[mid].key, key); 
            if (cmp == 0) {
                *out_found = 1;
                return mid;
            } else if (cmp < 0) {
                left = mid + 1;
            } else {
                right = mid;
            }
    }
    return left;
}

static Status da_put(void *impl, const char *key, Department *dept) {
    DynamicArray *map = (DynamicArray *)impl;
    if (!map || !key || !dept) return ERR_ARGS;

    int found;
    size_t idx = bin_search(map, key, &found);
    if (found == 1) return ERR_DUP;

    if (map->size == map->cap) {
        size_t new_cap = map->cap == 0 ? 8 : map->cap * 2;
        MapEntry *new_data = realloc(map->data, sizeof(MapEntry) * new_cap);
        if (new_data == NULL) return ERR_ALLOC;
        map->data = new_data;
        map->cap = new_cap;
    }

    char *key_cpy = strdup(key);
    if (key_cpy == NULL) return ERR_ALLOC;

    memmove(&map->data[idx + 1], &map->data[idx], (map->size - idx) * sizeof(MapEntry));
    map->data[idx] = (MapEntry){.key = key_cpy, .dept = dept};
    map->size++;

    return OK;
}

static Status da_get(const void *impl, const char *key, Department **out_dep) {
    const DynamicArray *map = (const DynamicArray *)impl;
    if (!map || !key || !out_dep) return ERR_ARGS;

    int found;
    size_t idx = bin_search(map, key, &found);
    if (!found) return ERR_NOT_FOUND;

    *out_dep = map->data[idx].dept;

    return OK;
}

static Status da_remove(void *impl, const char *key, Department **out_dep) {
    DynamicArray *map = (DynamicArray *)impl;
    if (!map || !key || !out_dep) return ERR_ARGS;   
    
    int found;
    size_t idx = bin_search(map, key, &found);
    if (!found) return ERR_NOT_FOUND;

    *out_dep = map->data[idx].dept;

    free(map->data[idx].key);

    memmove(&map->data[idx], &map->data[idx + 1], (map->size - idx - 1) * sizeof(MapEntry));
    map->size--;

    return OK;
}

static Status da_foreach(const void *impl, MapVisitFn fn, void *user_data) {
    const DynamicArray *map = (const DynamicArray *)impl;
    if (!map || !fn) return ERR_ARGS;

    for (size_t i = 0; i < map->size; i++) {
        if (fn(map->data[i].key, map->data[i].dept, user_data) != 0) {
            break;
        }
    }
    return OK;
}


static void da_free(void *impl) {
    DynamicArray *map = (DynamicArray *)impl;
    if (!map) return;

    for (size_t i = 0; i < map->size; i++) {
        free(map->data[i].key);
    }

    free(map->data);
    free(map);
}

static size_t da_size(const void *impl) {
    DynamicArray *map = (DynamicArray *)impl;
    return map ? map->size : 0;
}

static const MapVTable DYNAMIC_ARRAY_VTABLE = {
    .put = da_put,
    .get = da_get,
    .remove = da_remove,
    .foreach = da_foreach,
    .size = da_size,
    .free = da_free
};

const MapVTable *dynamic_array_get_vtable(void) {
    return &DYNAMIC_ARRAY_VTABLE;
}

Status dynamic_array_create_impl(void **out_impl) {
    return da_create(out_impl);
}