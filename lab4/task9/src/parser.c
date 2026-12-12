#include "parser.h"
#include "Department.h"
#include "iso_time.h"
#include "utils.h"
#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>

static Status read_next_line(FILE *f, char **line_buf, size_t *line_cap) {
    while (1) {
        ssize_t read = getline(line_buf, line_cap, f);
        if (read == -1) {
            return feof(f) ? END_FILE : ERR_FILE;
        }

        while (read > 0 && ((*line_buf)[read - 1] == '\n' || (*line_buf)[read - 1] == '\r')) {
            (*line_buf)[--read] = '\0';
        }

        size_t i = 0;
        while ((*line_buf)[i] && isspace((unsigned char)(*line_buf)[i])) 
            i++;
        if ((*line_buf)[i] != '\0') {
            return OK;
        }
    }
}

static Status parse_int(const char **p, int *out_val) {
    const char *s = *p;
    while (*s && isspace((unsigned char)*s)) s++;

    if (*s == '+') s++;
    if (!isdigit((unsigned char)*s)) return ERR_DATA;

    int res = 0;
    while (isdigit((unsigned char)*s)) {
        int digit = *s - '0';
        if (res > (INT_MAX - digit) / 10) 
            return ERR_DATA;
        res = res * 10 + digit;
        s++;
    }

    if (res <= 0) return ERR_DATA;
    *out_val = res;
    *p = s;
    
    return OK;
}
static Status parse_signed_int(const char **p, int *out_val) {
    const char *s = *p;
    while (*s && isspace((unsigned char)*s)) s++;

    int sign = 1;
    if (*s == '-') {
        sign = -1;
        s++;
    } else if (*s == '+') s++;

    if (!isdigit((unsigned char)*s)) return ERR_DATA;

    unsigned int res = 0;
    unsigned int limit = (sign == 1) ? (unsigned int)INT_MAX : ((unsigned int)INT_MAX + 1u);

    while (isdigit((unsigned char)*s)) {
        unsigned int digit = (unsigned int)(*s - '0');
        if (res > (limit - digit) / 10u) return ERR_DATA;
        res = res * 10u + digit;
        s++;
    }

    if (sign == 1) {
        *out_val = (int)res;
    } else if (res == (unsigned char)INT_MAX + 1u) {
        *out_val = INT_MIN;
    } else {
        *out_val = -(int)res;
    }

    *p = s;

    return OK;
}

Status parse_int_str(const char *str, int *out_val) {
    if (!str || !out_val) return ERR_ARGS;
    const char *p = str;
    Status st = parse_int(&p, out_val);
    if (st != OK) return st;

    while (*p && isspace((unsigned char)*p)) p++;
    if (*p != '\0') return ERR_DATA;
    return OK;
}

static Status parse_double_str(const char *str, double *out_val) {
    if (!str || !out_val) return ERR_ARGS;
    const char *s = str;
    while (*s && isspace((unsigned char)*s)) s++;
    if (*s == '\0') return ERR_DATA;

    char *endptr = NULL;
    double val = strtod(s, &endptr);
    if (endptr == s || !isfinite(val)) {
        return ERR_DATA;
    }

    while (*endptr && isspace((unsigned char)*endptr)) endptr++;
    if (*endptr != '\0') return ERR_DATA;

    *out_val = val;
    return OK;
}

static Status map_parse_type(const char *str, MapType *out_type) {
    if (!str || !out_type) return ERR_ARGS;
    if (strcmp(str, "HashSet") == 0) {
        *out_type = MAP_HASH_SET;
    } else if (strcmp(str, "DynamicArray") == 0) {
        *out_type = MAP_DYNAMIC_ARRAY;
    } else if (strcmp(str, "BinarySearchTree") == 0) {
        *out_type = MAP_BST;
    } else if (strcmp(str, "Trie") == 0) {
        *out_type = MAP_TRIE;
    } else {
        return ERR_DATA;
    }

    return OK;
}

static char *int_to_key(int val) {
    int len = snprintf(NULL, 0, "%d", val);
    if (len < 0) return NULL;

    char *key = malloc((size_t)len + 1);
    if (!key) return NULL;

    snprintf(key, (size_t)len + 1, "%d", val);
    return key;
}

static int free_dept_visitor(const char *key, Department *dept, void *user_data) {
    (void)key;
    (void)user_data;
    department_free(dept);
    return 0;
}

void sim_config_free(SimConfig *cfg) {
    if (!cfg) return;
    if (cfg->departments) {
        map_foreach(cfg->departments, free_dept_visitor, NULL);
        map_free(cfg->departments);
        cfg->departments = NULL;
    }
}

static Status build_departments(SimConfig *cfg, const int *op_counts, double eps) {
    Status st = map_create(&cfg->departments, cfg->map_type);
    if (st != OK) return st;

    for (int i = 0; i < cfg->dept_count; i++) {
        int dept_id = i + 1;
        char *key = int_to_key(dept_id);
        if (!key) return ERR_ALLOC;

        Department *dept = NULL;
        st = department_create(dept_id, (size_t)op_counts[i], cfg->overload_coef, eps, cfg->pq_type, &dept);
        if (st != OK) {
            free(key);
            return st;
        }

        st = map_put(cfg->departments, key, dept);
        free(key);
        if (st != OK) {
            department_free(dept);
            return st;
        }
    }
    return OK;
}

static Status parse_config_stream(FILE *f, char **line, size_t *cap, SimConfig *cfg, double eps) {
    Status st;

    if ((st = read_next_line(f, line, cap)) != OK) return (st == END_FILE) ? ERR_DATA : st;
    if (pq_parse_type(*line, &cfg->pq_type) != OK) return ERR_DATA;

    if ((st = read_next_line(f, line, cap)) != OK) return (st == END_FILE) ? ERR_DATA : st;
    if (map_parse_type(*line, &cfg->map_type) != OK) return ERR_DATA;

    if ((st = read_next_line(f, line, cap)) != OK) return (st == END_FILE) ? ERR_DATA : st;
    if ((st = iso_time_parse(*line, &cfg->start_time)) != OK) return st;

    if ((st = read_next_line(f, line, cap)) != OK) return (st == END_FILE) ? ERR_DATA : st;
    if ((st = iso_time_parse(*line, &cfg->end_time)) != OK) return st;
    if (cfg->end_time <= cfg->start_time) return ERR_DATA;

    if ((st = read_next_line(f, line, cap)) != OK) return (st == END_FILE) ? ERR_DATA : st;
    if ((st = parse_int_str(*line, &cfg->min_proc_min)) != OK) return st;

    if ((st = read_next_line(f, line, cap)) != OK) return (st == END_FILE) ? ERR_DATA : st;
    if ((st = parse_int_str(*line, &cfg->max_proc_min)) != OK) return st;
    if (cfg->max_proc_min < cfg->min_proc_min) return ERR_DATA;

    if ((st = read_next_line(f, line, cap)) != OK) return (st == END_FILE) ? ERR_DATA : st;
    if ((st = parse_int_str(*line, &cfg->dept_count)) != OK) return st;
    if (cfg->dept_count < 1 || cfg->dept_count > 100) return ERR_DATA;

    if ((st = read_next_line(f, line, cap)) != OK) return (st == END_FILE) ? ERR_DATA : st;
    int *op_counts = malloc((size_t)cfg->dept_count * sizeof(int));
    if (!op_counts) return ERR_ALLOC;

    const char *p = *line;
    for (int i = 0; i < cfg->dept_count; i++) {
        if (i > 0 && !isspace((unsigned char)*p)) {
            free(op_counts);
            return ERR_DATA;
        }
        int ops = 0;
        if (parse_int(&p, &ops) != OK || ops < 10 || ops > 50) {
            free(op_counts);
            return ERR_DATA;
        }
        op_counts[i] = ops;
    }
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p != '\0') {
        free(op_counts);
        return ERR_DATA;
    }

    if ((st = read_next_line(f, line, cap)) != OK) {
        free(op_counts);
        return (st == END_FILE) ? ERR_DATA : st;
    }
    if ((st = parse_double_str(*line, &cfg->overload_coef)) != OK || dbl_cmp(cfg->overload_coef, 1.0, eps) < 0) {
        free(op_counts);
        return ERR_DATA;
    }

    st = build_departments(cfg, op_counts, eps);
    free(op_counts);
    return st;
    
}

Status parse_config(const char *filename, int max_priority, double eps, SimConfig *out_cfg) {
    if (!filename || !out_cfg || max_priority <= 0 || eps <= 0) return ERR_ARGS;
    
    memset(out_cfg, 0, sizeof(SimConfig));
    out_cfg->max_priority = max_priority;

    FILE *f = fopen(filename, "r");
    if (!f) return ERR_FILE;

    char *line = NULL;
    size_t cap = 0;
    Status st = parse_config_stream(f, &line, &cap, out_cfg, eps);

    free(line);
    fclose(f);

    if (st != OK) 
        sim_config_free(out_cfg);

    return st;
}

void free_req_arr(Request **reqs, size_t count) {
    if (!reqs) return;
    for (size_t i = 0; i < count; i++) {
        if (reqs[i]) {
            free(reqs[i]->text);
            free(reqs[i]);
        }
    }
    free(reqs);
}

static int cmp_requests_by_time(const void *a, const void *b) {
    const Request *ra = *(const Request *const *)a;
    const Request *rb = *(const Request *const *)b;
    if (ra->arrival_time < rb->arrival_time) return -1;
    if (ra->arrival_time > rb->arrival_time) return 1;
    return (ra->id > rb->id) - (ra->id < rb->id);
}

static Status parse_req_line(const char *line, int req_id, int max_priority, int dept_count, Request **out_req) {
    if (!isspace((unsigned char)line[ISO_TIME_LEN - 1])) return ERR_DATA;

    char *time_str = malloc(sizeof(char) * ISO_TIME_LEN);
    if (!time_str) return ERR_ALLOC;
    memcpy(time_str, line, ISO_TIME_LEN - 1);
    time_str[ISO_TIME_LEN - 1] = '\0';

    time_t arrival = 0;
    Status st = iso_time_parse(time_str, &arrival);
    free(time_str);
    if (st != OK) return st;

    const char *p = line + ISO_TIME_LEN;
    int priority = 0;
    if (parse_signed_int(&p, &priority) != OK || priority < 0 || priority > max_priority)
        return ERR_DATA;

    if (!isspace((unsigned char)*p)) return ERR_DATA;

    int dept_id = 0;
    if (parse_int(&p, &dept_id) != OK || dept_id < 1 || dept_id > dept_count)
        return ERR_DATA;

    if (!isspace((unsigned char)*p)) return ERR_DATA;
    while (*p && isspace((unsigned char)*p)) p++;

    size_t txt_len = strlen(p);
    if (txt_len < 2 || p[0] != '"' || p[txt_len - 1] != '"') 
        return ERR_DATA;

    const char *text_start = p + 1;
    size_t text_len = txt_len - 2;

    Request *req = malloc(sizeof(Request));
    if (!req) return ERR_ALLOC;

    req->text = malloc(text_len + 1);
    if (!req->text) {
        free(req);
        return ERR_ALLOC;
    }

    memcpy(req->text, text_start, text_len);
    req->text[text_len] = '\0';

    req->id = req_id;
    req->priority = priority;
    req->arrival_time = arrival;
    req->dept_id = dept_id;

    *out_req = req;

    return OK;
}

static Status parse_single_requests_stream(FILE *f, char **line, size_t *line_cap, int max_priority, int dept_count, Request ***reqs, size_t *count, size_t *cap, int *next_id) {
    Status st;

    while ((st = read_next_line(f, line, line_cap)) == OK) {
        if (*next_id == INT_MAX) return ERR_DATA;

        Request *req = NULL;
        Status line_st = parse_req_line(*line, (*next_id)++, max_priority, dept_count, &req);
        if (line_st != OK) return line_st;

        if (*count == *cap) {
            if (*cap > SIZE_MAX / (2 * sizeof(Request*))) {
                free(req->text);
                free(req);
                return ERR_ALLOC;
            }
            size_t new_cap = (*cap == 0) ? 16 : (*cap) * 2;
            Request *new_reqs = realloc(*reqs, new_cap * sizeof(Request*));
            if (!new_reqs) {
                free(req->text);
                free(req);
                return ERR_ALLOC;
            }
            *reqs = (Request **)new_reqs;
            *cap = new_cap;
        }

        (*reqs)[(*count)++] = req;
    }
    return (st == END_FILE) ? OK : st;
}

Status parse_requests_files(int file_count, const char *const *filenames, int max_priority, int dept_count, Request ***out_reqs, size_t *out_count) {
    if (file_count <= 0 || !filenames || !out_reqs || !out_count || max_priority <= 0 || dept_count <=0) 
        return ERR_ARGS;
    
    Request **reqs = NULL;
    size_t count = 0;
    size_t cap = 0;
    int next_id = 1;

    char *line = NULL;
    size_t line_cap = 0;

    for(int fi = 0; fi < file_count; fi++) {
        FILE *f = fopen(filenames[fi], "r");
        if (!f) {
            free(line);
            free_req_arr(reqs, count);
            return ERR_FILE;
        }

        Status st = parse_single_requests_stream(f, &line, &line_cap, max_priority, dept_count, &reqs, &count, &cap, &next_id);
        fclose(f);

        if (st != OK) {
            free(line);
            free_req_arr(reqs, count);
            return st;
        }
    }

    free(line);
    if (count > 1) {
        qsort(reqs, count, sizeof(Request*), cmp_requests_by_time);
    }

    *out_count = count;
    *out_reqs = reqs;

    return OK;
}