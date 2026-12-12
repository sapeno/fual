#include <stdlib.h>
#include <string.h>
#include "BinaryHeap.h"

typedef struct {
    Request **nodes;
    size_t size;
    size_t cap;
} BinaryHeap;

static void swap(Request **a, Request **b) {
    Request *tmp = *a;
    *a = *b;
    *b = tmp;
}

static void sift_up(BinaryHeap *heap, size_t idx) {
    while (idx > 0) {
        size_t parent = (idx - 1) / 2;
        if (request_is_higher(heap->nodes[parent], heap->nodes[idx])) {
            break;
        }
        swap(&heap->nodes[parent], &heap->nodes[idx]);
        idx = parent;
    }
}

static void sift_down(BinaryHeap *heap, size_t idx) {
    while(1) {
        size_t left = 2 * idx + 1;
        size_t right = 2 * idx + 2;
        size_t largest = idx;

        if (left < heap->size && request_is_higher(heap->nodes[left], heap->nodes[largest])) {
            largest = left;
        }
        if (right < heap->size && request_is_higher(heap->nodes[right], heap->nodes[largest])) {
            largest = right;
        }
        if (largest == idx) break;

        swap(&heap->nodes[idx], &heap->nodes[largest]);
        idx = largest;
    }
}

static Status bh_resize(BinaryHeap *heap, size_t new_cap) {
    Request **new_nodes = realloc(heap->nodes, new_cap * sizeof(Request*));
    if (new_nodes == NULL) return ERR_ALLOC;
    heap->nodes = new_nodes;
    heap->cap = new_cap;

    return OK;
}

Status binary_heap_create_impl(void **out) {
    if (!out) return ERR_ARGS;

    BinaryHeap *heap = malloc(sizeof(BinaryHeap));
    if (heap == NULL) return ERR_ALLOC;

    heap->cap = 16;
    heap->size = 0;
    heap->nodes = malloc(heap->cap * sizeof(Request*));
    if (heap->nodes == NULL) {
        free(heap);
        return ERR_ALLOC;
    }

    *out = heap;

    return OK;
}


static void bh_free(void *impl) {
    BinaryHeap *heap = (BinaryHeap *)impl;
    if (!heap) return;
    free(heap->nodes);
    free(heap);
}

static Status bh_insert(void *impl, Request *req) {
    BinaryHeap *heap = (BinaryHeap *)impl;
    if (!heap || !req) return ERR_ARGS;

    if (heap->size == heap->cap) {
        Status st = bh_resize(heap, heap->cap * 2);
        if (st != OK) return st;
    }

    heap->nodes[heap->size] = req;
    heap->size++;
    sift_up(heap, heap->size - 1);

    return OK;
}

static Status bh_get_max(const void *impl, Request **out_req) {
    const BinaryHeap *heap = (const BinaryHeap *)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (heap->size == 0) return ERR_NOT_FOUND;

    *out_req = heap->nodes[0];
    return OK;
}

static Status bh_pop_max(void *impl, Request **out_req) {
    BinaryHeap *heap = (BinaryHeap *)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (heap->size == 0) return ERR_NOT_FOUND;

    *out_req = heap->nodes[0];
    heap->size--;
    if (heap->size > 0) {
        heap->nodes[0] = heap->nodes[heap->size];
        sift_down(heap, 0);
    }

    return OK;
}

static Status bh_merge(void *dst_impl, void *src_impl) {
    BinaryHeap *dst = (BinaryHeap *)dst_impl;
    BinaryHeap *src = (BinaryHeap *)src_impl;
    if (!src || !dst) return ERR_ARGS;
    if (src->size == 0) return OK;

    if (dst->size + src->size > dst->cap) {
        size_t new_cap = dst->cap + src->cap;
        if (new_cap < dst->size + src->size) new_cap = dst->size + src->size;
        Status st = bh_resize(dst, new_cap);
        if (st != OK) return st;
    }

    for (size_t i = 0; i < src->size; i++) {
        dst->nodes[dst->size++] = src->nodes[i];
    }
    src->size = 0;

    if (dst->size > 1) {
        for (size_t i = dst->size / 2; i > 0; i--) {
            sift_down(dst, i - 1);
        }
    }

    return OK;
}

static Status bh_merge_cpy(const void *a_impl, const void *b_impl, void **out_impl) {
    const BinaryHeap *a = (const BinaryHeap *)a_impl;
    const BinaryHeap *b = (const BinaryHeap *)b_impl;

    if (!a || !b || !out_impl) return ERR_ARGS;

    size_t total_size = a->size + b->size;
    size_t new_cap = (total_size < 16) ? 16 : total_size;

    BinaryHeap *res = malloc(sizeof(BinaryHeap));
    if (!res) return ERR_ALLOC;

    res->nodes = malloc(new_cap * sizeof(Request *));
    if (!res->nodes) {
        free(res);
        return ERR_ALLOC;
    }
    
    res->size = total_size;
    res->cap = new_cap;

    if (a->size > 0)    
        memcpy(res->nodes, a->nodes, sizeof(Request*) * a->size);
    if (b->size > 0)
        memcpy(res->nodes + a->size, b->nodes, sizeof(Request*) * b->size);
    
    if (res->size > 1) {
        for (size_t i = res->size / 2; i > 0; i--) {
            sift_down(res, i - 1);
        }
    }

    *out_impl = res;

    return OK;
}

static size_t bh_size(const void *impl) {
    const BinaryHeap *heap = (const BinaryHeap *)impl;
    return heap ? heap->size : 0;
}

static const PQVTable BINARY_HEAP_VTABLE = {
    .insert = bh_insert,
    .get_max = bh_get_max,
    .pop_max = bh_pop_max,
    .merge = bh_merge,
    .merge_cpy = bh_merge_cpy,
    .size = bh_size,
    .free = bh_free
};

const PQVTable *binary_heap_get_vtable(void) {
    return &BINARY_HEAP_VTABLE;
}