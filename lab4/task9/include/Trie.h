#ifndef TRIE_H
#define TRIE_H

#include "Map.h"

const MapVTable *trie_get_vtable(void);
Status trie_create_impl(void **out_impl);

#endif
