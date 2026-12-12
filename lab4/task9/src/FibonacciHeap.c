#include "FibonacciHeap.h"
#include <stdlib.h>

typedef struct FibNode {
    Request *req;
    int degree;
    struct FibNode *child;
    struct FibNode *left;
    struct FibNode *right;
} FibNode;

typedef struct {
    FibNode *max;
    size_t size;
} FibonacciHeap;

static FibNode *fn_create(Request *req) {
    FibNode *node = malloc(sizeof(FibNode));
    if (node == NULL) return NULL;
    node->req = req;
    node->degree = 0;
    node->child = NULL;
    node->left = node;
    node->right = node;
    return node;
}

static void concat_list(FibNode *a, FibNode *b) {
    FibNode *a_right = a->right;
    FibNode *b_left = b->left;
    a->right = b; 
    b->left = a;
    a_right->left = b_left;
    b_left->right = a_right;
}

static void remove_from_list(FibNode *node) {
    node->left->right = node->right;
    node->right->left = node->left;
    node->left = node;
    node->right = node; 
}

static Status fh_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;
    FibonacciHeap *heap = malloc(sizeof(FibonacciHeap));
    if (!heap) return ERR_ALLOC;
    heap->max = NULL;
    heap->size = 0;
    *out_impl = heap;
    return OK;
}

static void fh_free_nodes(FibNode *node) {
    if (!node) return;
    FibNode *cur = node;
    do {
        FibNode *next = cur->right;
        fh_free_nodes(cur->child);
        free(cur);
        cur = next;
    } while (cur != node);
}

static void fh_free(void *impl) {
    FibonacciHeap *heap = (FibonacciHeap *)impl;
    if (!heap) return;
    fh_free_nodes(heap->max);
    free(heap);
}

static Status fh_insert(void *impl, Request *req) {
    FibonacciHeap *heap = (FibonacciHeap *)impl;
    if (!heap || !req) return ERR_ARGS;

    FibNode *node = fn_create(req);
    if (!node) return ERR_ALLOC;

    if (heap->max == NULL) heap->max = node;
    else {
        concat_list(heap->max, node);
        if (request_is_higher(node->req, heap->max->req)) 
            heap->max = node;
    }
    heap->size++;
    return OK;
}

static Status fh_get_max(const void *impl, Request **out_req) {
    const FibonacciHeap *heap = (const FibonacciHeap *)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (!heap->max) return ERR_NOT_FOUND;

    *out_req = heap->max->req;

    return OK;
}


static void fib_link(FibNode *y, FibNode *x) {
    remove_from_list(y);
    if (x->child == NULL) {
        x->child = y;
    } else {
        concat_list(x->child, y);
    }
    x->degree++;
}

static Status consolidate(FibonacciHeap *heap) {
    if (!heap || !heap->max) return OK;

    size_t root_count = 0;
    FibNode *curr = heap->max;
    do {
        root_count++;
        curr = curr->right;
    } while (curr != heap->max);

    // FibNode *A[64] = {NULL};
    FibNode **A = calloc(64, sizeof(FibNode *));
    if (A == NULL) return ERR_ALLOC;

    FibNode **roots = malloc(sizeof(FibNode*) * root_count);
    if (roots == NULL) {
        free(A);
        return ERR_ALLOC;
    }

    curr = heap->max;
    for (size_t i = 0; i < root_count; i++) {
        roots[i] = curr;
        curr = curr->right;
    }

    for (size_t i = 0; i < root_count; i++) {
        FibNode *x = roots[i];
        size_t d = x->degree;

        while (A[d] != NULL) {
            FibNode *y = A[d];
            if (request_is_higher(y->req, x->req)) {
                FibNode *tmp = y;
                y = x;
                x = tmp;
            }
            fib_link(y, x);
            A[d] = NULL;
            d++;
        }
        A[d] = x;
    }

    free(roots);

    heap->max = NULL;
    for (size_t i = 0; i < 64; i++) {
        if (A[i] != NULL) {
            A[i]->left = A[i];
            A[i]->right = A[i];

            if (heap->max == NULL) heap->max = A[i];
            else {
                concat_list(heap->max, A[i]);
                if (request_is_higher(A[i]->req, heap->max->req)) heap->max = A[i];
            }
        }   
    }

    free(A);
    return OK;
}

static Status fh_pop_max(void *impl, Request **out_req) {
    FibonacciHeap *heap = (FibonacciHeap *)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (!heap->max) return ERR_NOT_FOUND;

    FibNode *z = heap->max;
    *out_req = z->req;

    if (z->child != NULL) {
        concat_list(z, z->child);
        z->child = NULL;
    }
    if (z == z->right) {
        heap->max = NULL;
        free(z);
    } else {
        heap->max = z->right;
        remove_from_list(z);
        free(z);
        Status st = consolidate(heap);
        if (st != OK) return st;
    }

    heap->size--;

    return OK;
}

static Status fh_merge(void *dst_impl, void *src_impl) {
    FibonacciHeap *dst = (FibonacciHeap *)dst_impl;
    FibonacciHeap *src = (FibonacciHeap *)src_impl;
    if (!dst || !src) return ERR_ARGS;
    if (src->max == NULL) return OK;
    if (dst->max == NULL) {
        dst->max = src->max;
        dst->size += src->size;
        src->max = NULL;
        src->size = 0;
        return OK;
    }

    concat_list(dst->max, src->max);

    if (request_is_higher(src->max->req, dst->max->req)) dst->max = src->max;

    dst->size += src->size;

    src->max = NULL;
    src->size = 0;

    return OK;
}

static Status fn_clone(const FibNode *start, FibNode **out_copy) {
    if (!start) {
        *out_copy = NULL;
        return OK;
    }

    FibNode *copy_head = NULL;
    const FibNode *cur = start;

    do {
        FibNode *copy_node = fn_create(cur->req);
        if (!copy_node) {
            fh_free_nodes(copy_head);
            return ERR_ALLOC;
        }
        copy_node->degree = cur->degree;

        Status st = fn_clone(cur->child, &copy_node->child);
        if (st != OK) {
            free(copy_node);
            fh_free_nodes(copy_head);
            return st;
        }

        if (copy_head == NULL) {
            copy_head = copy_node;
        } else {
            concat_list(copy_head, copy_node);
        }

        cur = cur->right;
    } while (cur != start);

    *out_copy = copy_head;
    return OK;
}

static Status fh_merge_cpy(const void *a_impl, const void *b_impl, void **out_impl) {
    const FibonacciHeap *a = (const FibonacciHeap *)a_impl;
    const FibonacciHeap *b = (const FibonacciHeap *)b_impl;
    if (!a || !b || !out_impl) return ERR_ARGS;

    void *res_impl = NULL;
    Status st = fh_create(&res_impl);
    if (st != OK) return st;

    FibonacciHeap *res = (FibonacciHeap*)res_impl;

    if (a->max != NULL) {
        st = fn_clone(a->max, &res->max);
        if (st != OK) {
            fh_free(res);
            return st;
        }
        res->size += a->size;
    }

     if (b->max != NULL) {
        FibNode *b_copy = NULL;
        st = fn_clone(b->max, &b_copy);
        if (st != OK) {
            fh_free(res);
            return st;
        }

        if (res->max == NULL) {
            res->max = b_copy;
        } else {
            concat_list(res->max, b_copy);
            if (request_is_higher(b_copy->req, res->max->req)) {
                res->max = b_copy;
            }
        }
        res->size += b->size;
    }
    *out_impl = res;
    return OK;
}


static size_t fh_size(const void *impl) {
    const FibonacciHeap *heap = (const FibonacciHeap *)impl;
    return heap ? heap->size : 0;
}

static const PQVTable FIBONACCI_HEAP_VTABLE = {
    .insert = fh_insert,
    .get_max = fh_get_max,
    .pop_max = fh_pop_max,
    .merge = fh_merge,
    .merge_cpy = fh_merge_cpy,
    .size = fh_size,
    .free = fh_free
};

const PQVTable *fibonacci_heap_get_vtable(void) {
    return &FIBONACCI_HEAP_VTABLE;
}

Status fibonacci_heap_create_impl(void **out_impl) {
    return fh_create(out_impl);
}