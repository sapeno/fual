#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>

typedef enum {
    OK,
    ERR_ALLOC,
    ERR_FILE,
    ERR_ARGS,
    NOT_INITIALIZED,
    ERR_RUNTIME,
    ERR_OVERFLOW
} Status;

typedef struct {
    char *name;
    int value;
} MemoryCell;

typedef struct {
    MemoryCell *vars;
    size_t size;
    size_t cap;
} Array;

Array *create() {
    Array *arr = malloc(sizeof(Array));
    if (arr == NULL) return NULL;
    
    arr->vars = NULL;
    arr->size = arr->cap = 0;

    return arr;
}

void arr_free(Array *arr) {
    if (!arr) return;
    
    for (size_t i = 0; i < arr->size; i++) {
        free(arr->vars[i].name);
    }
    free(arr->vars);
    free(arr);
}


int cell_cmp(const void *a, const void *b) {
    const MemoryCell *a_mc = (const MemoryCell*)a;
    const MemoryCell *b_mc = (const MemoryCell*)b;

    return strcmp(a_mc->name, b_mc->name);
}

int binary_search(const Array *arr, const char *name) {
    if (!arr || !name || !arr->vars) return -1;
    
    int left = 0;
    int right = (int)arr->size - 1;
    
    while (left <= right) {
        int mid = left + (right - left) / 2;
        int cmp = strcmp(name, arr->vars[mid].name);

        if (cmp == 0) return mid;
        else if (cmp < 0) right = mid - 1;
        else left = mid + 1;
    }

    return -1;
}

void skip_space(char **ptr) {
    while (**ptr && isspace((unsigned char )**ptr)) (*ptr)++;
}

void print_st(Status st) {
    if (!st) return;

    switch (st) {
        case ERR_ALLOC: {printf("Ошибка выделения памяти\n"); break;}
        case ERR_ARGS: {printf("Невалидные аргументы\n"); break;}
        case ERR_RUNTIME: {printf("Ошибка выполнения\n"); break;}
        case ERR_FILE: {printf("Ошибка работы с файлом\n"); break;}
        case NOT_INITIALIZED: {printf("Ошибка: переменная не инициализирована\n"); break;}
        case ERR_OVERFLOW: {printf("Ошибка перепоолнения\n"); break;}
        default: {printf("Ошибка выделения памяти\n"); break;}
    }

}

Status parse_operand(const Array *arr, const char **ptr, int *out_val) {
    while (**ptr && isspace((unsigned char)**ptr)) (*ptr)++;

    if (isdigit((unsigned char)**ptr) || ((**ptr == '-' || **ptr == '+') && isdigit((unsigned char)*(*ptr + 1)))) {
        char *endptr = NULL;
        long long val = strtoll(*ptr, &endptr, 10);
        if (val > INT_MAX || val < INT_MIN) return ERR_RUNTIME;
        *out_val = (int)val;
        *ptr = endptr;
        return OK;
    }

    if (isalpha((unsigned char)**ptr)) {
        const char *start = *ptr;
        while (isalpha((unsigned char)**ptr)) (*ptr)++;
        size_t len = *ptr - start;

        char *var_name = malloc(len + 1);
        if (!var_name) return ERR_ALLOC;
        memcpy(var_name, start, len);
        var_name[len] = '\0';

        int idx = binary_search(arr, var_name);
        free(var_name);

        if (idx == -1) return NOT_INITIALIZED;
        *out_val = arr->vars[idx].value;
        return OK;
    }

    return ERR_ARGS;
}

int is_op(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '%';
}

Status init(Array *arr, char *str_name, const char *str_exp) {
    if (!arr || !str_name || !str_exp) {
        free(str_name);
        return ERR_ARGS;
    }

    const char *ptr = str_exp;
    int left_val = 0;

    Status st = parse_operand(arr, &ptr, &left_val);
    if (st != OK) {
        free(str_name);
        return st;
    }

    while (*ptr && isspace((unsigned char)*ptr)) ptr++;

    int result = left_val;

    if (*ptr != '\0') {
        char op = *ptr;
        if (!is_op(op)) {
            free(str_name);
            return ERR_ARGS;
        }
        ptr++;

        int right_val = 0;
        st = parse_operand(arr, &ptr, &right_val);
        if (st != OK) {
            free(str_name);
            return st;
        }

        while (*ptr && isspace((unsigned char)*ptr)) ptr++;
        if (*ptr != '\0') {
            free(str_name);
            return ERR_ARGS;
        }

                long long res_ll = 0;
        switch (op) {
            case '+': res_ll = (long long)left_val + right_val; break;
            case '-': res_ll = (long long)left_val - right_val; break;
            case '*': res_ll = (long long)left_val * right_val; break;
            case '/':
                if (right_val == 0) { free(str_name); return ERR_RUNTIME; }
                res_ll = (long long)left_val / right_val;
                break;
            case '%':
                if (right_val == 0) { free(str_name); return ERR_RUNTIME; }
                res_ll = (long long)left_val % right_val;
                break;
        }

        if (res_ll > INT_MAX || res_ll < INT_MIN) {
            free(str_name);
            return ERR_OVERFLOW;
        }
        result = (int)res_ll;

    }

    int idx = binary_search(arr, str_name);
    if (idx != -1) {
        arr->vars[idx].value = result;
        free(str_name);
    } else {
        if (arr->size == arr->cap) {
            size_t new_cap = arr->cap == 0 ? 16 : arr->cap * 2;
            MemoryCell *new_arr = realloc(arr->vars, sizeof(MemoryCell) * new_cap);
            if (new_arr == NULL) {
                free(str_name);
                return ERR_ALLOC;
            } 
            arr->vars = new_arr;
            arr->cap = new_cap;
        }

        arr->vars[arr->size].name = str_name;
        arr->vars[arr->size].value = result;
        arr->size++;
        qsort(arr->vars, arr->size, sizeof(MemoryCell), cell_cmp);
    }
    return OK;
}

Status print_val(const Array *arr, const char *name) {
    if (!arr) return ERR_ARGS;

    if (name == NULL) {
        for (size_t i = 0; i < arr->size; i++) {
            printf("%s: %d\n", arr->vars[i].name, arr->vars[i].value);
        }
    } else {
        int idx = binary_search(arr, name);
        if (idx != -1) {
            printf("%s: %d\n", arr->vars[idx].name, arr->vars[idx].value);
        } else return NOT_INITIALIZED;
    }
    return OK;
}


Status load_fl(const char *file_name) {
    FILE *f = fopen(file_name, "r");
    if (!f) return ERR_FILE;

    Array *arr = create();
    if (!arr) {
        fclose(f);
        return ERR_ALLOC;
    }

    Status st = OK;

    char *line = NULL;
    size_t len = 0;

    while (getline(&line, &len, f) != -1) {

        char *ptr = line;
        
        skip_space(&ptr);
        
        char *start = ptr;
        while (isalpha((unsigned char)*ptr)) ptr++;

        size_t name_len = ptr - start;
        if (name_len == 0) continue;

        char *name = malloc(sizeof(char) * (name_len + 1));
        if (name == NULL) {
            free(line);
            fclose(f);
            arr_free(arr);
            return ERR_ALLOC;
        }
        memcpy(name, start, name_len * sizeof(char));
        name[name_len] = '\0';

        skip_space(&ptr);

        if (strcmp(name, "print") == 0) {
            free(name);
            skip_space(&ptr);
            if (*ptr == ';') {
                st = print_val(arr, NULL);
            } else {
                char *start = ptr;
                while (isalpha((unsigned char)*ptr)) ptr++;

                size_t var_len = ptr - start;
                if (var_len == 0) {
                    continue;
                }

                skip_space(&ptr);
                if (*ptr != ';') {
                    free(line);
                    fclose(f);
                    arr_free(arr);
                    return ERR_ARGS;
                }

                char *var = malloc(sizeof(char) * (var_len + 1));
                if (var == NULL) {
                    free(line);
                    fclose(f);
                    arr_free(arr);
                    return ERR_ALLOC;
                }
                memcpy(var, start, sizeof(char) * var_len);
                var[var_len] = '\0';

                st = print_val(arr, var);
                free(var);
            }

            if (st != OK) {
                free(line);
                fclose(f);
                arr_free(arr);
                return st;
            }
            continue;
        } else if (*ptr == '=') {
            ptr++;
            char *start_exp = ptr;
            while (*ptr && *ptr != ';') ptr++;
            if (*ptr != ';') {
                free(name);
                free(line);
                fclose(f);
                arr_free(arr);
                return ERR_RUNTIME;
            }

            size_t len_exp = ptr - start_exp;
            if (len_exp == 0) {
                free(name);
                free(line);
                fclose(f);
                arr_free(arr);
                return ERR_RUNTIME;
            }
            char *exp = malloc(sizeof(char) * (len_exp + 1));
            if (exp == NULL) {
                free(name);
                free(line);
                fclose(f);
                arr_free(arr);
                return ERR_ALLOC;
            }
            memcpy(exp, start_exp, sizeof(char) * (len_exp));
            exp[len_exp] = '\0';

            st = init(arr, name, exp);
            free(exp);
            if (st != OK) {
                free(line);
                fclose(f);
                arr_free(arr);
                return st;
            }
        } else {
            free(name);
            free(line);
            fclose(f);
            arr_free(arr);
            return ERR_RUNTIME;
        }
    }

    free(line);
    fclose(f);
    arr_free(arr);

    return OK;
}


int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("файл\n");
        return ERR_ARGS;
    }

    Status st = load_fl(argv[1]);

    if (st != OK) {
        print_st(st);
        return st;
    }

    return OK;
}



/*

print;

maxval = 2147483647;
minval = -2147483648;
zero = maxval - maxval;
one = -2147483647 + maxval;

Var = 10;
var = 20;
VAR = 30;
sum = Var + var;
print Var;
print var;
print VAR;

   spaced   =   -15   *   -4   ;
negdiv = -17 / 5;
negmod = -17 % 5;

a = 1; b = 2;
c = 3;
d = 4;
e = 5;
f = 6;
g = 7;
h = 8;
i = 9;
j = 10;
k = 11;
l = 12;
m = 13;
n = 14;
o = 15;
p = 16;
q = 17;
r = 18;
print;

*/