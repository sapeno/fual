#include "utils.h"
#include "Department.h"
#include <stdlib.h>
#include <string.h>

#define OPERATOR_NAME_LEN 8

static void free_request(Request *req) {
    if (!req) return;
    free(req->text);
    free(req);
}

Status department_create(int id, size_t operator_count, double overload_coeff, double eps, PQType pq_type, Department **out_dept) {
    if (!out_dept || operator_count == 0 || overload_coeff <= 0.0 || eps <= 0.0) return ERR_ARGS;

    Department *dept = calloc(1, sizeof(Department));
    if (!dept) return ERR_ALLOC;

    dept->id = id;
    dept->overload_coef = overload_coeff;
    dept->operator_count = operator_count;
    dept->eps = eps;

    Status st = pq_create(pq_type, &dept->pq);
    if (st != OK) {
        free(dept);
        return ERR_ALLOC;
    }

    dept->opertors = calloc(operator_count, sizeof(Operator));
    if (!dept->opertors) {
        pq_free(dept->pq);
        free(dept);
        return ERR_ALLOC;
    }

    char **names = NULL;
    st = gen_uniq_operator_name(operator_count, OPERATOR_NAME_LEN, &names);
    if (st != OK) {
        free(dept->opertors);
        pq_free(dept->pq);
        free(dept);
        return st;
    }

    for (size_t i = 0; i < operator_count; i++) {
        dept->opertors[i].name = names[i];
        dept->opertors[i].is_busy = false;
        dept->opertors[i].cur_req = NULL;
        dept->opertors[i].finish_time = 0;
        dept->opertors[i].proc_duration_min = 0;
    }

    free(names);

    *out_dept = dept;

    return OK;
}


void department_free(Department *dept) {
    if (!dept) return;

    if (dept->opertors) {
        for (size_t i = 0; i < dept->operator_count; i++) {
            free(dept->opertors[i].name);
            free_request(dept->opertors[i].cur_req);
        }
        free(dept->opertors);
    }

    if (dept->pq) {
        Request *req = NULL;
        while (pq_pop_max(dept->pq, &req) == OK) {
            free_request(req);
        }
        pq_free(dept->pq);
    }

    free(dept);
}

Status department_add_request(Department *dept, Request *req) {
    if (!dept || !req) return ERR_ARGS;
    return pq_insert(dept->pq, req);
}

bool department_is_overloaded(const Department *dept) {
    if (!dept || dept->operator_count == 0) return false;
    double threshold = (double)dept->operator_count * dept->overload_coef;
    return dbl_cmp((double)pq_size(dept->pq), threshold, dept->eps) > 0;
}

Status department_merge_queue(Department *dst, Department *src) {
    if (!dst || !src || dst == src) return ERR_ARGS;
    return pq_merge(dst->pq, src->pq);
}

size_t department_queue_size(const Department *dept) {
    return dept ? pq_size(dept->pq) : 0;
}

size_t department_free_operators_count(const Department *dept) {
    if (!dept) return 0;
    size_t count = 0;
    for (size_t i = 0; i < dept->operator_count; i++) {
        if (!dept->opertors[i].is_busy) count++;
    }

    return count;
}