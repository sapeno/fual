#ifndef BINOMIAL_HEAP_H
#define BINOMIAL_HEAP_H

#include "priority_queue.h"

const PQVTable *binomial_heap_get_vtable(void);
Status binomial_heap_create_impl(void **out_impl);

#endif