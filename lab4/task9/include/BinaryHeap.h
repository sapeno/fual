#ifndef BINARY_HEAP_H
#define BINARY_HEAP_H

#include "priority_queue.h"

const PQVTable *binary_heap_get_vtable(void);
Status binary_heap_create_impl(void **out_impl);

#endif
