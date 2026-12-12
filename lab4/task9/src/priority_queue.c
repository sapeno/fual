#include "priority_queue.h"
#include "BinaryHeap.h"
#include "BinomialHeap.h"
#include "FibonacciHeap.h"
#include "SkewHeap.h"
#include "LeftistHeap.h"
#include "Treap.h"

#include <stdlib.h>
#include <string.h>

Status pq_parse_type(const char *type_str, PQType *out_type) {
    if (!type_str || !out_type) return ERR_ARGS;
    if (strcmp(type_str, "BinaryHeap") == 0) {
        *out_type = PQ_BINARY;
    } else if (strcmp(type_str, "BinomialHeap") == 0) {
        *out_type = PQ_BINOMIAL;
    } else if (strcmp(type_str, "FibonacciHeap") == 0) {
        *out_type = PQ_FIBONACCI;
    } else if (strcmp(type_str, "SkewHeap") == 0) {
        *out_type = PQ_SKEW;
    } else if (strcmp(type_str, "LeftistHeap") == 0) {
        *out_type = PQ_LEFTIST;
    } else if (strcmp(type_str, "Treap") == 0) {
        *out_type = PQ_TREAP;
    } else {
        return ERR_ARGS;
    }
    return OK;
}

Status pq_create(PQType type, PriorityQueue **out_pq) {
    if (!out_pq) return ERR_ARGS;

    PriorityQueue *pq = malloc(sizeof(PriorityQueue));
    if (!pq) return ERR_ALLOC;

    Status st = ERR_ARGS;
    switch (type) {
        case PQ_BINARY:
            pq->vtable = binary_heap_get_vtable();
            st = binary_heap_create_impl(&pq->impl);
            break;
        case PQ_BINOMIAL:
            pq->vtable = binomial_heap_get_vtable();
            st = binomial_heap_create_impl(&pq->impl);
            break;
        case PQ_FIBONACCI:
            pq->vtable = fibonacci_heap_get_vtable();
            st = fibonacci_heap_create_impl(&pq->impl);
            break;
        case PQ_SKEW:
            pq->vtable = skew_heap_get_vtable();
            st = skew_heap_create_impl(&pq->impl);
            break;
        case PQ_LEFTIST:
            pq->vtable = leftist_heap_get_vtable();
            st = leftist_heap_create_impl(&pq->impl);
            break;
        case PQ_TREAP:
            pq->vtable = treap_get_vtable();
            st = treap_create_impl(&pq->impl);
            break;
        default:
            free(pq);
            return ERR_ARGS;
    }

    if (st != OK) {
        free(pq);
        return st;
    }

    *out_pq = pq;
    return OK;
}

Status pq_insert(PriorityQueue *pq, Request *req) {
    if (!pq || !pq->vtable || !pq->vtable->insert || !req) return ERR_ARGS;
    return pq->vtable->insert(pq->impl, req);
}

Status pq_get_max(const PriorityQueue *pq, Request **out_req) {
    if (!pq || !pq->vtable || !pq->vtable->get_max || !out_req) return ERR_ARGS;
    return pq->vtable->get_max(pq->impl, out_req);
}

Status pq_pop_max(PriorityQueue *pq, Request **out_req) {
    if (!pq || !pq->vtable || !pq->vtable->pop_max || !out_req) return ERR_ARGS;
    return pq->vtable->pop_max(pq->impl, out_req);
}

Status pq_merge(PriorityQueue *dst, PriorityQueue *src) {
    if (!dst || !src || !dst->vtable || !dst->vtable->merge) return ERR_ARGS;
    if (dst == src || dst->vtable != src->vtable) return ERR_ARGS;
    return dst->vtable->merge(dst->impl, src->impl);
}

Status pq_merge_cpy(const PriorityQueue *a, const PriorityQueue *b, PriorityQueue **out_pq) {
    if (!a || !b || !out_pq || !a->vtable || !a->vtable->merge_cpy) return ERR_ARGS;
    if (a->vtable != b->vtable) return ERR_ARGS;

    PriorityQueue *res = malloc(sizeof(PriorityQueue));
    if (!res) return ERR_ALLOC;

    res->vtable = a->vtable;
    Status st = a->vtable->merge_cpy(a->impl, b->impl, &res->impl);
    if (st != OK) {
        free(res);
        return st;
    }

    *out_pq = res;
    return OK;
}

size_t pq_size(const PriorityQueue *pq) {
    if (!pq || !pq->vtable || !pq->vtable->size) return 0;
    return pq->vtable->size(pq->impl);
}

void pq_free(PriorityQueue *pq) {
    if (!pq) return;
    if (pq->vtable && pq->vtable->free) {
        pq->vtable->free(pq->impl);
    }
    free(pq);
}