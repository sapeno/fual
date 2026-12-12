#ifndef ISO_TIME_H
#define ISO_TIME_H

#include <time.h>
#include <stddef.h>
#include "status.h"

#define ISO_TIME_LEN 20 // YYYY-MM-DDTHH:MM:SS\0

Status iso_time_parse(const char *str, time_t *out_time);
Status iso_time_format(time_t t, char *buf, size_t buf_size);

#endif