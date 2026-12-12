#include "Treap.h"
#include <stdlib.h>
#include <limits.h>

typedef struct TreapNode {
    Request *req;
    int rp;
    struct TreapNode *left;
    struct TreapNode *right;
} TreapNode;

typedef struct {
    TreapNode *root;
    size_t size;
} Treap;

static TreapNode* create(Request *req) {
    if (!req) return NULL;
    TreapNode *node = malloc(sizeof(TreapNode));
    if (node == NULL) return NULL;

    node->req = req;
    node->left = NULL;
    node->right = NULL;
    node->rp = rand() % INT_MAX;

    return node;
}

static void tn_free(TreapNode *node) {
    if (!node) return;

    tn_free(node->left);
    tn_free(node->right);

    free(node);
}

static void split (TreapNode *t, const Request *key, TreapNode **out_l, TreapNode **out_r) {
    if (!t) {
        *out_l = NULL;
        *out_r = NULL;
        return;
    }

    if (request_is_higher(key, t->req)) {
        split(t->right, key, &t->right, out_r);
        *out_l = t;
    } else {
        split(t->left, key, out_l, &t->left);
        *out_r = t;
    }
}

static TreapNode *merge(TreapNode *l, TreapNode *r) {
    if (!l) return r;
    if (!r) return l;


    if (l->rp > r->rp) {
        l->right = merge(l->right, r);
        return l;
    } else {
        r->left = merge(r->left, l);
        return r;
    }
}

static TreapNode *unite(TreapNode *a, TreapNode *b) {
    if (!a) return b;
    if (!b) return a;

    if (a->rp < b->rp) {
        TreapNode *tmp = a;
        a = b;
        b = tmp;
    }

    TreapNode *b_left = NULL, *b_right = NULL;
    split(b, a->req, &b_left, &b_right);

    a->left = unite(a->left, b->left);
    a->right = unite(a->right, b_right);

    return a;
}

static Status tr_create(void **out_impl) {
    if (!out_impl) return ERR_ARGS;

    Treap *treap = malloc(sizeof(Treap));
    if (treap == NULL) return ERR_ALLOC;

    treap->root = NULL;
    treap->size = 0;

    *out_impl = treap;

    return OK;
}

static void tr_free(void *impl) {
    Treap *treap = (Treap*)impl;
    if (!treap) return;

    tn_free(treap->root);
    free(treap);
}

static Status tr_insert(void *impl, Request *req) {
    Treap *treap = (Treap*)impl;

    if (!treap || !req) return ERR_ARGS;

    TreapNode *node = create(req);
    if (!node) return ERR_ALLOC;

    TreapNode *l = NULL, *r = NULL;
    split(treap->root, req, &l, &r);

    treap->root = merge(merge(l, node), r);
    treap->size++;

    return OK;
}

static Status tr_get_max(const void *impl, Request **out_req) {
    const Treap *treap = (const Treap*)impl;
    if (!treap || !out_req) return ERR_ARGS;
    if (!treap->root) return ERR_NOT_FOUND;

    TreapNode *cur = treap->root;
    while (cur->right) cur = cur->right;

    *out_req = cur->req;

    return OK;
}

static Status tr_pop_max(void *impl, Request **out_req) {
    Treap *treap = (Treap*)impl;
    if (!treap || !out_req) return ERR_ARGS;
    if (!treap->root) return ERR_NOT_FOUND;

    TreapNode *cur = treap->root, *prev = NULL;
    while (cur->right) {
        prev = cur;
        cur = cur->right;
    }
    *out_req = cur->req;

    if (prev == NULL) 
        treap->root = cur->left;
    else 
        prev->right = cur->left;

    free(cur);
    treap->size--;

    return OK;
}

static Status tn_clone(const TreapNode *src, TreapNode **out_dat) {
    if (!src) {
        *out_dat = NULL;
        return OK;
    }

    TreapNode *copy = create(src->req);
    if (!copy) return ERR_ALLOC;

    Status st = tn_clone(src->left, &copy->left);
    if (st != OK) {
        tn_free(copy);
        return st;
    }

    st = tn_clone(src->right, &copy->right);
    if (st != OK) {
        tn_free(copy);
        return st;
    }
    copy->rp = src->rp;

    *out_dat = copy;
    
    return OK;
}

static Status tr_merge(void *dst_impl, void *src_impl) {
    Treap *dst = (Treap*)dst_impl;
    Treap *src = (Treap*)src_impl;

    if (!dst || !src) return ERR_ARGS;
    if (dst == src) return ERR_ARGS;

    dst->root = unite(dst->root, src->root);
    dst->size += src->size;

    src->size = 0;
    src->root = NULL;

    return OK;
}

static Status tr_merge_cpy(const void *a_impl, const void *b_impl, void **out_impl) {
    const Treap *a = (const Treap *)a_impl;
    const Treap *b = (const Treap *)b_impl;
    if (!a || !b || !out_impl) return ERR_ARGS;

    void *res_impl = NULL;
    Status st = tr_create(&res_impl);
    if (st != OK) return st;

    Treap *res = (Treap*)res_impl;

    if (a) {
        st = tn_clone(a->root, &res->root);
        if (st != OK) {
            tr_free(res);
            return st;
        }
        res->size += a->size;
    }

    if (b) {
        TreapNode *b_copy = NULL;
        st = tn_clone(b->root, &b_copy);
        if (st != OK) {
            tr_free(res);
            return st;
        }
        res->root = unite(res->root, b_copy);
        res->size += b->size;
    }

    *out_impl = res_impl;

    return OK;
}

static size_t tr_size(const void *impl) {
    const Treap *treap = (const Treap *)impl;
    return treap ? treap->size : 0;
}

static const PQVTable TREAP_VTABLE = {
    .insert = tr_insert,
    .get_max = tr_get_max,
    .pop_max = tr_pop_max,
    .merge = tr_merge,
    .merge_cpy = tr_merge_cpy,
    .size = tr_size,
    .free = tr_free
};

const PQVTable *treap_get_vtable(void) {
    return &TREAP_VTABLE;
}

Status treap_create_impl(void **out_impl) {
    return tr_create(out_impl);
}