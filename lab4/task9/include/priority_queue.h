#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include <stddef.h>
#include "status.h"
#include "request.h"

typedef enum {
    PQ_BINARY,
    PQ_BINOMIAL,
    PQ_FIBONACCI,
    PQ_SKEW,
    PQ_LEFTIST,
    PQ_TREAP
} PQType;


typedef struct {
    Status (*insert)(void *impl, Request *req);
    Status (*get_max)(const void *impl, Request **out_req);
    Status (*pop_max)(void *impl, Request **out_req);
    Status (*merge)(void *dst_impl, void *src_impl);
    Status (*merge_cpy)(const void *a_impl, const void *b_impl, void **out_impl);
    size_t (*size)(const void *impl);
    void (*free)(void *impl);
} PQVTable;

typedef struct {
    void *impl;
    const PQVTable *vtable;
} PriorityQueue;

Status pq_create(PQType type,  PriorityQueue **out_pq);
Status pq_parse_type(const char *type_str, PQType *out_type);

Status pq_insert(PriorityQueue *pq, Request *req);
Status pq_get_max(const PriorityQueue *pq, Request **out_req);
Status pq_pop_max(PriorityQueue *pq, Request **out_req);
Status pq_merge(PriorityQueue *dst, PriorityQueue *src);
Status pq_merge_cpy(const PriorityQueue *a, const PriorityQueue *b, PriorityQueue **out_pq);
size_t pq_size(const PriorityQueue *pq);
void pq_free(PriorityQueue *pq);

#endif
