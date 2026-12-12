#ifndef HASH_SET_H
#define HASH_SET_H

#include "Map.h"

const MapVTable *hash_set_get_vtable(void);
Status hash_set_create_impl(void **out_impl);

#endif
