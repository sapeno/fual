#include "simulator.h"
#include "Department.h"
#include "iso_time.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    FILE *log_file;
    time_t cur_time;
    int min_proc_min;
    int max_proc_min;
    Status status;
} StepContext;

typedef struct {
    const Department *overloaded_dept;
    Department *best_target;
    double best_load_ratio;
} OverloadSearchCtx;

static void write_log(FILE *log_file, time_t t, const char *code, const char *desc) {
    if (!log_file || !code || !desc) return;
    char time_buf[ISO_TIME_LEN];
    if (iso_time_format(t, time_buf, sizeof(time_buf)) != OK) {
        strcpy(time_buf, "0000-00-00T00:00:00");
    }
    fprintf(log_file, "[%s] [%s]: %s\n", time_buf, code, desc);
}

static char *int_to_key(int val) {
    int len = snprintf(NULL, 0, "%d", val);
    if (len < 0) return NULL;

    char *key = malloc((size_t)len + 1);
    if (!key) return NULL;

    snprintf(key, (size_t)len + 1, "%d", val);
    return key;
}

static int rand_proc_minutes(int min_m, int max_m) {
    if (max_m <= min_m) return min_m;
    return min_m + rand() % (max_m - min_m + 1);
}

static int finish_requests_visitor(const char *key, Department *dept, void *user_data) {
    (void)key;
    StepContext *ctx = (StepContext*)user_data;

    for (size_t i = 0;i < dept->operator_count; i++) {
        Operator *op = &dept->opertors[i];
        if (op->is_busy && op->finish_time <= ctx->cur_time) {
            Request *req = op->cur_req;
            int len = snprintf(NULL, 0, "Заявка ID=%d обработана за %d мин. оператором %s (отделение ID=%d)", req->id, op->proc_duration_min, op->name, dept->id);
            if (len >= 0) {
                char *msg = malloc((size_t)len + 1);
                if (msg) {
                    snprintf(msg, (size_t)len + 1, "Заявка ID=%d обработана за %d мин. оператором %s (отделение ID=%d)", req->id, op->proc_duration_min, op->name, dept->id);
                    write_log(ctx->log_file, ctx->cur_time, "REQUEST_HANDLING_FINISHED", msg);
                    free(msg);
                }
            }
            free(req->text);
            free(req);
            op->cur_req = NULL;
            op->is_busy = false;
            op->finish_time = 0;
            op->proc_duration_min = 0;

        }
    }
    return 0;
}

static int find_least_loaded_visitor(const char *key, Department *cand, void *user_data) {
    (void)key;
    OverloadSearchCtx *sctx = (OverloadSearchCtx*)user_data;
    const Department *src = sctx->overloaded_dept;

    if (cand == src || cand->operator_count == 0) return 0;

    size_t src_sz = department_queue_size(src);
    size_t cand_sz = department_queue_size(cand);
    double new_load = (double)(cand_sz + src_sz) / (double)cand->operator_count;

    if (dbl_cmp(new_load, cand->overload_coef, cand->eps) >= 0) return 0;

    double cur_loaded = (double)cand_sz / (double)cand->operator_count;

    if (!sctx->best_target || dbl_cmp(cur_loaded, sctx->best_load_ratio, cand->eps) < 0) {
        sctx->best_target = cand;
        sctx->best_load_ratio = cur_loaded;
    }
    return 0;
}

static Status handle_overload(SimConfig *cfg, Department *dept, int trigger_req_id, time_t cur_time, FILE *log_file) {
    OverloadSearchCtx sctx = {
        .overloaded_dept = dept,
        .best_target = NULL,
        .best_load_ratio = 0.0
    };

    map_foreach(cfg->departments, find_least_loaded_visitor, &sctx);

    if (sctx.best_target != NULL) {
        Status st = department_merge_queue(sctx.best_target, dept);
        if (st != OK) return st;

        int len = snprintf(NULL, 0, "Перегрузка отделения ID=%d после заявки ID=%d; очередь передана в отделение ID=%d", dept->id, trigger_req_id, sctx.best_target->id);
        if (len < 0) return ERR_ALLOC;
        char *msg = malloc((size_t)len + 1);
        if (!msg) return ERR_ALLOC;
        snprintf(msg, (size_t)len + 1, "Перегрузка отделения ID=%d после заявки ID=%d; очередь передана в отделение ID=%d", dept->id, trigger_req_id, sctx.best_target->id);
        write_log(log_file, cur_time, "DEPARTMENT_OVERLOADED", msg);
        free(msg);
    } else {
        int len = snprintf(NULL, 0, "Перегрузка отделения ID=%d после заявки ID=%d; подходящего отделения для передачи очереди не найдено", dept->id, trigger_req_id);
        if (len < 0) return ERR_ALLOC;
        char *msg = malloc((size_t)len + 1);
        if (!msg) return ERR_ALLOC;
        snprintf(msg, (size_t)len + 1, "Перегрузка отделения ID=%d после заявки ID=%d; подходящего отделения для передачи очереди не найдено", dept->id, trigger_req_id);
        write_log(log_file, cur_time, "DEPARTMENT_OVERLOADED", msg);
        free(msg);
    }

    return OK;
}

static int assign_operators_visitor(const char *key, Department *dept, void *user_data) {
    (void)key;
    StepContext *ctx = (StepContext *)user_data;

    for (size_t i = 0; i < dept->operator_count; i++) {
        Operator *op = &dept->opertors[i];
        if (!op->is_busy && department_queue_size(dept) > 0) {
            Request *req = NULL;
            Status st = pq_pop_max(dept->pq, &req);
            if (st != OK) {
                ctx->status = st;
                return 1;
            }

            int dur = rand_proc_minutes(ctx->min_proc_min, ctx->max_proc_min);
            op->is_busy = true;
            op->cur_req = req;
            op->proc_duration_min = dur;
            op->finish_time = ctx->cur_time + (time_t)dur * 60;

            int len = snprintf(NULL, 0, "Начата обработка заявки ID=%d оператором %s (отделение ID=%d)", req->id, op->name, dept->id);
            if (len >= 0) {
                char *msg = malloc((size_t)len + 1);
                if (msg) {
                    snprintf(msg, (size_t)len + 1, "Начата обработка заявки ID=%d оператором %s (отделение ID=%d)", req->id, op->name, dept->id);
                    write_log(ctx->log_file, ctx->cur_time, "REQUEST_HANDLING_STARTED", msg);
                    free(msg);
                }
            }
        }
    }
    return 0;
}

Status run_simulation(SimConfig *cfg, Request **reqs, size_t req_count, const char *log_filename) {
    if (!cfg || !cfg->departments || !log_filename) return ERR_ARGS;
    if (req_count > 0 && !reqs) return ERR_ARGS;

    FILE *log_file = fopen(log_filename, "w");
    if (!log_file) return ERR_FILE;

    size_t next_req_idx = 0;

    while (next_req_idx < req_count && reqs[next_req_idx]->arrival_time < cfg->start_time)
        next_req_idx++;
    
    StepContext ctx = {
        .log_file = log_file,
        .cur_time = cfg->start_time,
        .min_proc_min = cfg->min_proc_min,
        .max_proc_min = cfg->max_proc_min,
        .status = OK
    };

    for (time_t t = cfg->start_time; t <= cfg->end_time; t += 60) {
        ctx.cur_time = t;

        map_foreach(cfg->departments, finish_requests_visitor, &ctx);

        while (next_req_idx < req_count && reqs[next_req_idx]->arrival_time <= t) {
            Request *req = reqs[next_req_idx];
            char *key = int_to_key(req->dept_id);
            if (!key) {
                fclose(log_file);
                return ERR_ALLOC;
            }

            Department *dept = NULL;
            Status st = map_get(cfg->departments, key, &dept);
            free(key);
            if (st != OK) {
                fclose(log_file);
                return st;
            }

            st = department_add_request(dept, req);
            if (st != OK) {
                fclose(log_file);
                return st;
            }

            reqs[next_req_idx] = NULL;
            next_req_idx++;

            int len = snprintf(NULL, 0, "Поступила заявка ID=%d (приоритет=%d) в отделение ID=%d", req->id, req->priority, dept->id);
            if (len >= 0) {
                char *msg = malloc((size_t)len + 1);
                if (msg) {
                    snprintf(msg, (size_t)len + 1, "Поступила заявка ID=%d (приоритет=%d) в отделение ID=%d", req->id, req->priority, dept->id);
                    write_log(log_file, t, "NEW_REQUEST", msg);
                    free(msg);
                }
            } 

            if (department_is_overloaded(dept)) {
                st = handle_overload(cfg, dept, req->id, t, log_file);
                if (st != OK) {
                    fclose(log_file);
                    return st;
                }
            }
        }

        map_foreach(cfg->departments, assign_operators_visitor, &ctx);
        if (ctx.status != OK) {
            fclose(log_file);
            return ctx.status;
        }
    }
    fclose(log_file);

    return OK;
}