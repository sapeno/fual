#ifndef BINARY_SEARCH_TREE_H
#define BINARY_SEARCH_TREE_H

#include "Map.h"

const MapVTable *binary_search_tree_get_vtable(void);
Status binary_search_tree_create_impl(void **out_impl);

#endif
