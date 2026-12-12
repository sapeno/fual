#ifndef SKEW_HEAP_H
#define SKEW_HEAP_H

#include "priority_queue.h"

const PQVTable *skew_heap_get_vtable(void);
Status skew_heap_create_impl(void **out_impl);

#endif
