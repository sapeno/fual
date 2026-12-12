#ifndef LEFTIST_HEAP_H
#define LEFTIST_HEAP_H

#include "priority_queue.h"

const PQVTable *leftist_heap_get_vtable(void);
Status leftist_heap_create_impl(void **out_impl);

#endif
