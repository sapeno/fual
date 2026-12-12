#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "status.h"
#include "utils.h"
#include "parser.h"
#include "simulator.h"

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Использование: %s <max_priority> <config_file> <requests_file1> [requests_file2 ...]\n", argc > 0 ? argv[0] : "app");
        return 1;
    }
    
    srand((unsigned int)time(NULL));
    const double eps = 1e-9;
    
    int max_priority = 0;
    Status st = parse_int_str(argv[1], &max_priority);
    if (st != OK) {
        fprintf(stderr, "Ошибка валидации max_priority: %s\n", status_to_str(st));
        return 1;
    }

    SimConfig cfg;
    st = parse_config(argv[2], max_priority, eps, &cfg);
    if (st != OK) {
        fprintf(stderr, "Ошибка чтения файла настроек: %s\n", status_to_str(st));
        return 1;
    }
    
    Request **reqs = NULL;
    size_t req_count = 0;
    st = parse_requests_files(argc - 3, (const char *const *)(argv + 3), max_priority, cfg.dept_count, &reqs, &req_count);
    if (st != OK) {
        fprintf(stderr, "Ошибка чтения файлов заявок: %s\n", status_to_str(st));
        sim_config_free(&cfg);
        return 1;
    }

    const char *log_path = "simulation.log";

    if (is_same_file(log_path, argv[2])) {
        fprintf(stderr, "Ошибка: выходной лог-файл совпадает с файлом настроек!\n");
        free_req_arr(reqs, req_count);
        sim_config_free(&cfg);
        return 1;
    }

    for (int i = 3; i < argc; i++) {
        if (is_same_file(log_path, argv[i])) {
            fprintf(stderr, "Ошибка: выходной лог-файл совпадает с входным файлом заявок (%s)!\n", argv[i]);
            free_req_arr(reqs, req_count);
            sim_config_free(&cfg);
            return 1;
        }
    }

    st = run_simulation(&cfg, reqs, req_count, log_path);
    if (st != OK) {
        fprintf(stderr, "Ошибка во время моделирования: %s\n", status_to_str(st));
        free_req_arr(reqs, req_count);
        sim_config_free(&cfg);
        return 1;
    }
    
    
    printf("Моделирование успешно завершено. Лог записан в simulation.log\n");

    free_req_arr(reqs, req_count);
    sim_config_free(&cfg);
    return 0;
}