#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include "Map.h"

const MapVTable *dynamic_array_get_vtable(void);
Status dynamic_array_create_impl(void **out_impl);

#endif
