#ifndef PS_MATCHID_H
#define PS_MATCHID_H
#include <stddef.h>
#define PS_MATCHID_LENGTH 36
#define PS_MATCHID_CAPACITY 37
int ps_matchid_generate(
    char *output,
    size_t capacity
);
int ps_matchid_validate(
    const char *identifier
);
int ps_matchid_equal(
    const char *first,
    const char *second
);
#endif