#ifndef DEPARTMENT_H
#define DEPARTMENT_H

#include <stddef.h>
#include <stdbool.h>

#include <time.h>
#include "status.h"
#include "request.h"
#include "priority_queue.h"

typedef struct {
    char *name;
    bool is_busy;
    Request *cur_req;
    time_t finish_time;
    int proc_duration_min;
} Operator;

typedef struct Department{
    int id;
    PriorityQueue *pq;
    Operator *opertors;
    size_t operator_count;
    double overload_coef;
    double eps;
} Department;

Status department_create(int id, size_t operator_count, double overload_coef, double eps, PQType pq_type, Department **out_dept);

void department_free(Department *dept);

Status department_add_request(Department *dept, Request *req);

bool department_is_overloaded(const Department *dept);

Status department_merge_queue(Department *dst, Department *src);

size_t department_queue_size(const Department *dept);
size_t department_free_operators_count(const Department *dept);

#endif
