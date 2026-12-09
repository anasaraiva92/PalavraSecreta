#ifndef PS_SECRET_H
#define PS_SECRET_H
#include <stdio.h>
#include <stddef.h>
#define PS_SECRET_MAX_LETTERS 64
#define PS_SECRET_CAPACITY 257
int ps_secret_validate(
    const char *secret,
    size_t minimum,
    size_t maximum
);
int ps_secret_read(
    FILE *input,
    FILE *output,
    char *secret,
    size_t capacity,
    size_t minimum,
    size_t maximum
);
#endif