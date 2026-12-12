#ifndef FIBONACCI_HEAP_H
#define FIBONACCI_HEAP_H

#include "priority_queue.h"

const PQVTable *fibonacci_heap_get_vtable(void);
Status fibonacci_heap_create_impl(void **out_impl);

#endif