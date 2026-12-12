#ifndef STATUS_H
#define STATUS_H

typedef enum {
    OK,
    END_FILE,
    ERR_ALLOC,
    ERR_FILE,
    ERR_ARGS,
    ERR_DATA,
    ERR_NOT_FOUND,
    ERR_DUP, 
    ERR_OVERFLOW
} Status;

const char *status_to_str(Status st);

#endif