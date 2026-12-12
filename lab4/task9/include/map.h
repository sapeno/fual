#ifndef MAP_H
#define MAP_H

#include <stddef.h>
#include "status.h"

typedef struct Department Department;

typedef enum {
    MAP_HASH_SET,
    MAP_DYNAMIC_ARRAY,
    MAP_BST,
    MAP_TRIE
} MapType;

typedef int (*MapVisitFn)(const char *key, Department *dept, void *user_data);

typedef struct {
    Status (*put)(void *impl, const char *key, Department *dept);
    Status (*get)(const void *impl, const char *key, Department **out_dept);
    Status (*remove)(void *impl, const char *key, Department **out_dept);
    Status (*foreach)(const void *impl, MapVisitFn fn, void *user_data);
    size_t (*size)(const void *impl);
    void   (*free)(void *impl);
} MapVTable;

typedef struct {
    const MapVTable *vtable;
    void *impl;
} Map;

Status map_create(Map **out_map, MapType type);

Status map_put(Map *map, const char *key, Department *dept);
Status map_get(const Map *map, const char *key, Department **out_dept);
Status map_remove(Map *map, const char *key, Department **out_dept);
Status map_foreach(const Map *map, MapVisitFn fn, void *user_data);
size_t map_size(const Map *map);
void   map_free(Map *map);

#endif
