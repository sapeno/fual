#include"utils.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <sys/stat.h>

const char *status_to_str(Status st) {
    switch (st) {
        case OK: return "OK";
        case ERR_FILE: return "Ошибка файла";
        case ERR_ALLOC: return "Ошибка выделения памяти";
        case ERR_ARGS: return "Невалидные аргументы";
        case ERR_DATA: return "Невалидный формат даты и времени";
        case END_FILE: return "Конец файла";
        case ERR_OVERFLOW: return "Переполнение";
        case ERR_DUP: return "Уже существующий аргумент";
        case ERR_NOT_FOUND: return "Не найдено";
        default: return "Неизвестная ошибочка";
    }
}

bool is_same_file(const char *path1, const char *path2) {
    if (!path1 || !path2) return false;

    struct stat st1, st2;
    if (stat(path1, &st1) != 0 || stat(path2, &st2) != 0) {
        return false;
    }

    return (st1.st_dev == st2.st_dev) && (st1.st_ino == st2.st_ino);
}

int dbl_cmp(double a, double b, double eps) {
    if (fabs(a - b) <= eps) return 0;
    return (a < b) ? -1 : 1;
}

static void gen_random_name(size_t len, char *out_name) {
    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    const size_t aplh_len = sizeof(alphabet) - 1;

    for (size_t i = 0; i < len; i++) {
        out_name[i] = alphabet[(size_t)rand() % aplh_len];
    }
    out_name[len] = '\0';
}

void free_operator_names(char **names, size_t count) {
    if (!names) return;
    for (size_t i = 0; i < count; i++) {
        free(names[i]);
    }
    free(names);
}

Status gen_uniq_operator_name(size_t count, size_t name_len, char ***out_name) {
    if (!out_name || count == 0 || name_len == 0) return ERR_ARGS;

    char **names = calloc(count, sizeof(char*));
    if (names == NULL) return ERR_ALLOC;

    char *buf = malloc(name_len + 1);
    if (buf == NULL) {
        free(names);
        return ERR_ALLOC;
    }

    for (size_t i = 0; i < count; i++) {
        bool uniq;
        do {
            uniq = true;
            gen_random_name(name_len, buf);
            for (size_t j = 0; j < i; j++) {
                if (strcmp(names[j], buf) == 0) {
                    uniq = false;
                    break;
                }
            }
        } while (!uniq);

        names[i] = strdup(buf);
        if (names[i] == NULL) {
            free(buf);
            free_operator_names(names, i);
            return ERR_ALLOC;
        } 
    }

    free(buf);
    *out_name = names;

    return OK;
}
