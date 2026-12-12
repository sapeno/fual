#ifndef PARSER_H
#define PARSER_H

#include "priority_queue.h"
#include "request.h"
#include "map.h"
#include "status.h"
#include <time.h>
#include <stddef.h>

typedef struct {
    int max_priority;
    PQType pq_type;
    MapType map_type;
    time_t start_time;
    time_t end_time;
    int min_proc_min;
    int max_proc_min;
    int dept_count;
    double overload_coef;
    Map *departments;
} SimConfig;

Status parse_int_str(const char *str, int *out_val);
Status parse_config(const char *filename, int max_priority, double eps, SimConfig *out_cfg);
void sim_config_free(SimConfig *cfg);
Status parse_requests_files(int file_count, const char *const *filenames, int max_priority, int dept_count, Request ***out_reqs, size_t *out_count);
void free_req_arr(Request **reqs, size_t count);

#endif