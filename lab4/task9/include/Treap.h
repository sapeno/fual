#ifndef TREAP_H
#define TREAP_H

#include "priority_queue.h"

const PQVTable *treap_get_vtable(void);
Status treap_create_impl(void **out_impl);

#endif
