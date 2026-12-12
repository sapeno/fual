#include "SkewHeap.h"
#include <stdlib.h>

typedef struct SkewNode{
    Request *req;
    struct SkewNode *left;
    struct SkewNode *right;
} SkewNode;

typedef struct {
    SkewNode *root;
    size_t size;
} SkewHeap;

static SkewNode *sn_create(Request *req) {
    SkewNode *node = malloc(sizeof(SkewNode));
    if (node == NULL) return NULL;
    node->req = req;
    node->left = NULL;
    node->right = NULL;

    return node;
}

static SkewNode *sn_merge(SkewNode *a, SkewNode *b) {
    if (!a) return b;
    if (!b) return a;

    if (!request_is_higher(a->req, b->req)) {
        SkewNode *tmp = a;
        a = b;
        b = tmp;
    }

    a->right = sn_merge(a->right, b);

    SkewNode *tmp = a->left;
    a->left = a->right;
    a->right = tmp;
    
    return a;
}

static void sn_free(SkewNode *node) {
    if (!node) return;

    sn_free(node->left);
    sn_free(node->right);

    free(node);

}

static Status sn_clone(const SkewNode *src, SkewNode **out_dat) {
    if (!src) {
        *out_dat = NULL;
        return OK;
    }

    SkewNode *copy = sn_create(src->req);
    if (!copy) return ERR_ALLOC;

    Status st = sn_clone(src->left, &copy->left);
    if (st != OK) {
        sn_free(copy);
        return st;
    }

    st = sn_clone(src->right, &copy->right);
    if (st != OK) {
        sn_free(copy);
        return st;
    }

    *out_dat = copy;
    
    return OK;
}

static Status sh_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;

    SkewHeap *heap = malloc(sizeof(SkewHeap));
    if (!heap) return ERR_ALLOC;

    heap->root = NULL;
    heap->size = 0;
    *out_impl = heap;

    return OK;
}

static void sh_free(void *impl) {
    SkewHeap *heap = (SkewHeap *)impl;
    if (!heap) return;

    sn_free(heap->root);
    free(heap);
}

static Status sh_insert(void *impl, Request *req) {
    SkewHeap *heap = (SkewHeap*)impl;
    if (!heap || !req) return ERR_ARGS;

    SkewNode *node = sn_create(req);
    if (!node) return ERR_ALLOC;

    heap->root = sn_merge(heap->root, node);
    heap->size++;

    return OK;
}

static Status sh_get_max(const void *impl, Request **out_req) {
    const SkewHeap *heap = (const SkewHeap *)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (!heap->root) return ERR_NOT_FOUND;

    *out_req = heap->root->req;

    return OK;
}

static Status sh_pop_max(void *impl, Request **out_req) {
    SkewHeap *heap = (SkewHeap *)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (!heap->root) return ERR_NOT_FOUND;

    *out_req = heap->root->req;

    SkewNode *old_root = heap->root;

    heap->root = sn_merge(old_root->left, old_root->right);
    free(old_root);
    heap->size--;

    return OK;
}

static Status sh_merge(void *dst_impl, void *src_impl) {
    SkewHeap *dst = (SkewHeap *)dst_impl;
    SkewHeap *src = (SkewHeap *)src_impl;
    if (!dst || !src) return ERR_ARGS;
    if (dst == src) return ERR_ARGS;

    dst->root = sn_merge(dst->root, src->root);
    dst->size += src->size;

    src->root = NULL;
    src->size = 0;

    return OK;
}

static Status sh_merge_cpy(const void *a_impl, const void *b_impl, void **out_impl) {
    const SkewHeap *a = (const SkewHeap *)a_impl;
    const SkewHeap *b = (const SkewHeap *)b_impl;
    if (!a || !b || !out_impl) return ERR_ARGS;

    void *res_impl = NULL;
    Status st = sh_create(&res_impl);
    if (st != OK) return st;

    SkewHeap *res = (SkewHeap*)res_impl;

    if (a) {
        st = sn_clone(a->root, &res->root);
        if (st != OK) {
            sh_free(res);
            return st;
        }
        res->size += a->size;
    }

    if (b) {
        SkewNode *b_copy = NULL;
        st = sn_clone(b->root, &b_copy);
        if (st != OK) {
            sh_free(res);
            return st;
        }
        res->root = sn_merge(res->root, b_copy);
        res->size += b->size;
    }

    *out_impl = res_impl;

    return OK;
}

static size_t sh_size(const void *impl) {
    const SkewHeap *heap = (const SkewHeap *)impl;
    return heap ? heap->size : 0;
}

static const PQVTable SKEW_HEAP_VTABLE = {
    .insert = sh_insert,
    .get_max = sh_get_max,
    .pop_max = sh_pop_max,
    .merge = sh_merge,
    .merge_cpy = sh_merge_cpy,
    .size = sh_size,
    .free = sh_free
};

const PQVTable *skew_heap_get_vtable(void) {
    return &SKEW_HEAP_VTABLE;
}

Status skew_heap_create_impl(void **out_impl) {
    return sh_create(out_impl);
}
