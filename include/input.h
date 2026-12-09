#ifndef PS_INPUT_H
#define PS_INPUT_H
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
typedef enum {
    PS_INPUT_OK = 1,
    PS_INPUT_EOF = 0,
    PS_INPUT_ERROR = -1,
    PS_INPUT_TOO_LONG = -2,
    PS_INPUT_INVALID = -3
} PsInputResult;
PsInputResult ps_read_line(
    FILE *stream,
    char *buffer,
    size_t capacity
);
void ps_trim(char *text);
int ps_parse_int(
    const char *text,
    int minimum,
    int maximum,
    int *result
);
int ps_validate_name(const char *name);
int ps_parse_letter(
    const char *text,
    uint32_t *letter
);
int ps_validate_secret(
    const char *word,
    size_t minimum,
    size_t maximum
);
int ps_parse_yes_no(
    const char *text,
    int *answer
);
#endif