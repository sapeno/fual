#include "BinomialHeap.h"
#include <stdlib.h>
#include <stdio.h>

typedef struct BinNode {
    Request *req;
    size_t degree;             
    struct BinNode *parent;
    struct BinNode *child;  
    struct BinNode *sibling;
} BinNode;

typedef struct {
    BinNode *head;
    size_t size;
} BinomialHeap;

static BinNode *bn_create(Request *req) {
    BinNode *node = malloc(sizeof(BinNode));
    if (node == NULL) return NULL;

    node->req = req;
    node->degree = 0;
    node->child = NULL;
    node->parent = NULL;
    node->sibling = NULL;
    
    return node;
}


static void link_trees(BinNode *h1, BinNode *h2) {
    h2->parent = h1;
    h2->sibling = h1->child;
    h1->child = h2;
    h1->degree++;
}

static BinNode *merge_root_list(BinNode *h1, BinNode *h2) {
    if (!h1) return h2;
    if (!h2) return h1;

    BinNode *head = NULL;
    if (h1->degree <= h2->degree) {
        head = h1;
        h1 = h1->sibling;
    } else {
        head = h2;
        h2 = h2->sibling;
    }
    
    BinNode *tail = head;

    while (h1 && h2) {
        if (h1->degree <= h2->degree) {
            tail->sibling = h1;
            h1 = h1->sibling;
        } else {
            tail->sibling = h2;
            h2 = h2->sibling;
        }
        tail = tail->sibling;
    }

    if (h1 != NULL) {
        tail->sibling = h1;
    } else {
        tail->sibling = h2;
    }

    return head;
}

static BinNode *union_roots(BinNode *h1, BinNode *h2) {
    BinNode *head = merge_root_list(h1, h2);
    if (!head) return NULL;

    BinNode *prev = NULL;
    BinNode *cur = head;
    BinNode *next = cur->sibling;

    while (next) {
        if (cur->degree != next->degree || (next->sibling != NULL && next->sibling->degree == cur->degree)) {
            prev = cur;
            cur = next;
        } else if (request_is_higher(cur->req, next->req)) {
            cur->sibling = next->sibling;
            link_trees(cur, next);
        } else {
            if (!prev) head = next;
            else prev->sibling = next;
            link_trees(next, cur);
            cur = next;
        }

        next = cur->sibling;
    }

    return head;
}

static void free_nodes(BinNode *node) {
    if (!node) return;
    free_nodes(node->child);
    free_nodes(node->sibling);
    free(node);
}

static BinNode *reverse_list(BinNode *node) {
    BinNode *prev = NULL;
    BinNode *cur = node;
    while (cur) {
        BinNode *next = cur->sibling;
        cur->sibling = prev;
        prev = cur;
        cur = next;
    }

    return prev;
}

static Status bh_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;
    BinomialHeap *heap = malloc(sizeof(BinomialHeap));
    if (!heap) return ERR_ALLOC;

    heap->head = NULL;
    heap->size = 0;
    *out_impl = heap;

    return OK;
}

static void bh_free(void *impl) {
    BinomialHeap *heap = (BinomialHeap *)impl;
    if (!heap) return;
    free_nodes(heap->head);
    free(heap);
}

static Status bh_insert(void *impl, Request *req) {
    BinomialHeap *heap = (BinomialHeap *)impl;
    if (!heap || !req) return ERR_ARGS;

    BinNode *node = bn_create(req);
    if (!node) return ERR_ALLOC;

    heap->head = union_roots(heap->head, node);
    heap->size++;
    return OK;
}

static Status bh_get_max(const void *impl, Request **out_req) {
    const BinomialHeap *heap = (const BinomialHeap *)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (!heap->head) return ERR_NOT_FOUND;

    BinNode *max_node = NULL;
    BinNode *curr = heap->head;
    
    while (curr) {
        if (!max_node || request_is_higher(curr->req, max_node->req)) {
            max_node = curr;
        }
        curr = curr->sibling;
    }

    *out_req = max_node->req;
    return OK;
}

static Status bh_pop_max(void *impl, Request **out_req) {
    BinomialHeap *heap = (BinomialHeap *)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (!heap->head) return ERR_NOT_FOUND;

    BinNode *max_node = heap->head;
    BinNode *max_prev = NULL;
    BinNode *curr = heap->head;
    BinNode *prev = NULL;

    while (curr) {
        if (request_is_higher(curr->req, max_node->req)) {
            max_node = curr;
            max_prev = prev;
        }
        prev = curr;
        curr = curr->sibling;
    }

    if (max_prev) max_prev->sibling = max_node->sibling;
    else heap->head = max_node->sibling;

    *out_req = max_node->req;

    BinNode *children = reverse_list(max_node->child);
    free(max_node);
    heap->size--;

    heap->head = union_roots(heap->head, children);

    return OK;
}

static Status bh_merge(void *dst_impl, void *src_impl) {
    BinomialHeap *dst = (BinomialHeap *)dst_impl;
    BinomialHeap *src = (BinomialHeap *)src_impl;
    if (!dst || !src) return ERR_ARGS;
    if (dst == src) return ERR_ARGS;

    dst->head = union_roots(dst->head, src->head);
    dst->size += src->size;
    
    src->head = NULL;
    src->size = 0;
    return OK;
}

static Status bn_clone(BinNode *src, BinNode **out) {
    if (!src) {
        *out = NULL;
        return OK;
    }

    BinNode *copy = bn_create(src->req);
    if (copy == NULL) return ERR_ALLOC;

    Status st = bn_clone(src->child, &copy->child);
    if (st != OK) {
        free_nodes(copy);
        return st;
    }

    if (copy->child) copy->child->parent = copy;

    st = bn_clone(src->sibling, &copy->sibling);
    if (st != OK) {
        free_nodes(copy);
        return st;
    }

    copy->degree = src->degree;
    *out = copy;

    return OK;
}

static Status bh_merge_cpy(const void *a_impl, const void *b_impl, void **out_impl) {
    const BinomialHeap *a = (const BinomialHeap *)a_impl;
    const BinomialHeap *b = (const BinomialHeap *)b_impl;

    if (!a || !b || !out_impl) return ERR_ARGS;

    void *res_impl = NULL;
    Status st = bh_create(&res_impl);
    if (st != OK) return st;

    BinomialHeap *res = (BinomialHeap *)res_impl;

    if (a) {
        st = bn_clone(a->head, &res->head);
        if (st != OK) { 
            bh_free(res);
            return st; 
        }
        res->size += a->size;
    }

    if (b) {
        BinNode *b_copy = NULL;
        st = bn_clone(b->head, &b_copy);
        if (st != OK) { 
            bh_free(res); 
            return st;
        }
        res->head = union_roots(res->head, b_copy);
        res->size += b->size;
    }

    *out_impl = res_impl;
    return OK;
}

static size_t bh_size(const void *impl) {
    const BinomialHeap *heap = (const BinomialHeap *)impl;
    return heap ? heap->size : 0;
}

static const PQVTable BINOMIAL_HEAP_VTABLE = {
    .insert = bh_insert,
    .get_max = bh_get_max,
    .pop_max = bh_pop_max,
    .merge = bh_merge,
    .merge_cpy = bh_merge_cpy,
    .size = bh_size,
    .free = bh_free
};

const PQVTable *binomial_heap_get_vtable(void) {
    return &BINOMIAL_HEAP_VTABLE;
}

Status binomial_heap_create_impl(void **out_impl) {
    return bh_create(out_impl);
}