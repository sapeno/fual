#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <stddef.h>
#include "status.h"
#include "parser.h"
#include "request.h"

Status run_simulation(SimConfig *cfg, Request **reqs, size_t req_count, const char *log_filename);

#endif
