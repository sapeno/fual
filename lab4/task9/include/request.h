#ifndef REQUEST_H
#define REQUEST_H

#include <time.h>
#include <stdbool.h>

typedef struct {
    int id;
    int priority;
    char *text;
    time_t arrival_time;
    int dept_id;
} Request;

static inline bool request_is_higher(const Request *a, const Request *b) {
    if (a->priority != b->priority) {
        return a->priority > b->priority;
    }
    if (a->arrival_time != b->arrival_time) {
        return a->arrival_time < b->arrival_time;
    }
    return a->id < b->id;
}

#endif
