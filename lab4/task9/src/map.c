#include "Map.h"
#include "HashSet.h"
#include "DynamicArray.h"
#include "BinarySearchTree.h"
#include "Trie.h"
#include <stdlib.h>

Status map_create(Map **out_map, MapType type) {
    if (!out_map) return ERR_ARGS;

    Map *map = malloc(sizeof(Map));
    if (!map) return ERR_ALLOC;

    Status st = ERR_ARGS;
    switch(type) {
        case MAP_HASH_SET: {
            map->vtable = hash_set_get_vtable();
            st = hash_set_create_impl(&map->impl);
            break;
        }
        case MAP_DYNAMIC_ARRAY: {
            map->vtable = dynamic_array_get_vtable();
            st = dynamic_array_create_impl(&map->impl);
            break;
        } case MAP_TRIE: {
            map->vtable = trie_get_vtable();
            st = trie_create_impl(&map->impl);
            break;
        } case MAP_BST: {
            map->vtable = binary_search_tree_get_vtable();
            st = binary_search_tree_create_impl(&map->impl);
            break;
        }
    }

    if (st != OK) {
        free(map);
        return st;
    }

    *out_map = map;
    return OK;
}



Status map_put(Map *map, const char *key, Department *dept) {
    if (!map || !map->vtable || !map->vtable->put) return ERR_ARGS;
    return map->vtable->put(map->impl, key, dept);
}

Status map_get(const Map *map, const char *key, Department **out_dept) {
    if (!map || !map->vtable || !map->vtable->get) return ERR_ARGS;
    return map->vtable->get(map->impl, key, out_dept);
}

Status map_remove(Map *map, const char *key, Department **out_dept) {
    if (!map || !map->vtable || !map->vtable->remove) return ERR_ARGS;
    return map->vtable->remove(map->impl, key, out_dept);
}

Status map_foreach(const Map *map, MapVisitFn fn, void *user_data) {
    if (!map || !map->vtable || !map->vtable->foreach) return ERR_ARGS;
    return map->vtable->foreach(map->impl, fn, user_data);
}

size_t map_size(const Map *map) {
    if (!map || !map->vtable || !map->vtable->size) return 0;
    return map->vtable->size(map->impl);
}

void map_free(Map *map) {
    if (!map) return;
    if (map->vtable && map->vtable->free) {
        map->vtable->free(map->impl);
    }
    free(map);
}