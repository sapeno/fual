#include "iso_time.h"
#include <stdio.h>
#include <string.h>

Status iso_time_parse(const char *str, time_t *out_time) {
    if (!str || !out_time) return ERR_ARGS;
    if (strlen(str) != 19) return ERR_DATA;

    int y, m, d, H, M, S;
    char tail;

    if (sscanf(str, "%4d-%2d-%2dT%2d:%2d:%2d%c", &y, &m, &d, &H, &M, &S, &tail) != 6)
        return ERR_DATA;

    if (y < 1970 || m < 1 || m > 12 || d < 1 || d > 31 || H < 0 || H > 23 || M < 0 || M > 59 || S < 0 || S > 59) 
        return ERR_DATA;

    struct tm tm_val = {0};
    tm_val.tm_year = y - 1900;
    tm_val.tm_mon = m - 1;
    tm_val.tm_mday = d;
    tm_val.tm_hour = H;
    tm_val.tm_min = M;
    tm_val.tm_sec = S;
    tm_val.tm_isdst = -1;

    time_t res = mktime(&tm_val);
    if (res == (time_t)-1) return ERR_DATA;

    if (tm_val.tm_year != y - 1900 || tm_val.tm_mon != m - 1 || tm_val.tm_mday != d) {
        return ERR_DATA;
    }

    *out_time = res;

    return OK;
}

Status iso_time_format(time_t t, char *buf, size_t buf_size) {
    if (!buf || buf_size < ISO_TIME_LEN) return ERR_ARGS;

    struct tm *tm_info = localtime(&t);
    if (!tm_info) return ERR_DATA;

    if (strftime(buf, buf_size, "%Y-%m-%dT%H:%M:%S", tm_info) != 19) {
        return ERR_DATA;
    }
    return OK;
}