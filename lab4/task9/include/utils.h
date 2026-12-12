#ifndef UTILS_H
#define UTILS_H

#include "status.h"
#include <stddef.h>
#include <stdbool.h>

bool is_same_file(const char *path1, const char *path2);
int dbl_cmp(double a, double b, double eps);
Status gen_uniq_operator_name(size_t count, size_t name_len, char ***out);
void free_operator_name(char **names, size_t count);
const char *status_to_str(Status st);

#endif