#include "LeftistHeap.h"
#include <stdlib.h>
// нпл.л > нпл.р
typedef struct LeftistNode {
    Request *req;
    struct LeftistNode *right;
    struct LeftistNode *left;
    int npl;
} LeftistNode;

typedef struct {
    LeftistNode *root;
    size_t size;
} LeftistHeap;

static LeftistNode* create(Request *req) {
    LeftistNode *node = malloc(sizeof(LeftistNode));
    if (node == NULL) return NULL;

    node->req = req;
    node->left = NULL;
    node->right = NULL;
    node->npl = 1;

    return node;
}

static void ln_free(LeftistNode *node) {
    if (!node) return;

    ln_free(node->left);
    ln_free(node->right);

    free(node);
}

static int get_npl(const LeftistNode *node) {
    return node ? node->npl : 0;
}


static LeftistNode* merge(LeftistNode *a, LeftistNode *b) {
    if (!a) return b;
    if (!b) return a;

    if (!request_is_higher(a->req, b->req)) {
        LeftistNode *tmp = a;
        a = b;
        b = tmp;
    }

    a->right = merge(a->right, b);

    if (get_npl(a->left) < get_npl(a->right)) {
        LeftistNode *tmp = a->left;
        a->left = a->right;
        a->right = tmp;
    }
    a->npl = get_npl(a->right) + 1;

    return a;
}

static Status lh_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;

    LeftistHeap *heap = malloc(sizeof(LeftistHeap));
    if (heap == NULL) return ERR_ALLOC;

    heap->root = NULL;
    heap->size = 0;

    *out_impl = heap;

    return OK;
}

static void lh_free(void *impl) {
    LeftistHeap *heap = (LeftistHeap*)impl;
    if (!heap) return;

    ln_free(heap->root);
    free(heap);
}

static Status lh_insert(void *impl, Request *req) {
    LeftistHeap *heap = (LeftistHeap*)impl;

    if (!heap || !req) return ERR_ARGS;

    LeftistNode *node = create(req);
    if (!node) return ERR_ALLOC;

    heap->root = merge(heap->root, node);
    heap->size++;

    return OK;
}

static Status lh_get_max(const void *impl, Request **out_req) {
    const LeftistHeap *heap = (const LeftistHeap*)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (!heap->root) return ERR_NOT_FOUND;

    *out_req = heap->root->req;

    return OK;
}

static Status lh_pop_max(void *impl, Request **out_req) {
    LeftistHeap *heap = (LeftistHeap*)impl;
    if (!heap || !out_req) return ERR_ARGS;
    if (!heap->root) return ERR_NOT_FOUND;

    *out_req = heap->root->req;

    LeftistNode *old_root = heap->root;

    heap->root = merge(heap->root->left, heap->root->right);
    free(old_root);
    heap->size--;

    return OK;
}

static Status ln_clone(const LeftistNode *src, LeftistNode **out_dat) {
    if (!src) {
        *out_dat = NULL;
        return OK;
    }

    LeftistNode *copy = create(src->req);
    if (!copy) return ERR_ALLOC;

    Status st = ln_clone(src->left, &copy->left);
    if (st != OK) {
        ln_free(copy);
        return st;
    }

    st = ln_clone(src->right, &copy->right);
    if (st != OK) {
        ln_free(copy);
        return st;
    }

    copy->npl = src->npl;

    *out_dat = copy;
    
    return OK;
}

static Status lh_merge(void *dst, void *src) {
    LeftistHeap *dst_heap = (LeftistHeap*)dst;
    LeftistHeap *src_heap = (LeftistHeap*)src;

    if (!dst_heap || !src_heap) return ERR_ARGS;
    if (dst_heap == src_heap) return ERR_ARGS;

    dst_heap->root = merge(dst_heap->root, src_heap->root);
    dst_heap->size += src_heap->size;

    src_heap->size = 0;
    src_heap->root = NULL;

    return OK;
}

static Status lh_merge_cpy(const void *a_impl, const void *b_impl, void **out_impl) {
    const LeftistHeap *a = (const LeftistHeap *)a_impl;
    const LeftistHeap *b = (const LeftistHeap *)b_impl;
    if (!a || !b || !out_impl) return ERR_ARGS;

    void *res_impl = NULL;
    Status st = lh_create(&res_impl);
    if (st != OK) return st;

    LeftistHeap *res = (LeftistHeap*)res_impl;

    if (a) {
        st = ln_clone(a->root, &res->root);
        if (st != OK) {
            lh_free(res);
            return st;
        }
        res->size += a->size;
    }

    if (b) {
        LeftistNode *b_copy = NULL;
        st = ln_clone(b->root, &b_copy);
        if (st != OK) {
            lh_free(res);
            return st;
        }
        res->root = merge(res->root, b_copy);
        res->size += b->size;
    }

    *out_impl = res_impl;

    return OK;
}

static size_t lh_size(const void *impl) {
    const LeftistHeap *heap = (const LeftistHeap *)impl;
    return heap ? heap->size : 0;
}

static const PQVTable LEFTIST_HEAP_VTABLE = {
    .insert = lh_insert,
    .get_max = lh_get_max,
    .pop_max = lh_pop_max,
    .merge = lh_merge,
    .merge_cpy = lh_merge_cpy,
    .size = lh_size,
    .free = lh_free
};

const PQVTable *leftist_heap_get_vtable(void) {
    return &LEFTIST_HEAP_VTABLE;
}

Status leftist_heap_create_impl(void **out_impl) {
    return lh_create(out_impl);
}