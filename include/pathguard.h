#ifndef PS_PATHGUARD_H
#define PS_PATHGUARD_H
#define PS_PATHGUARD_LIMIT 4096
typedef enum {
    PS_PATHGUARD_ERROR = -1,
    PS_PATHGUARD_SAME = 0,
    PS_PATHGUARD_DISTINCT = 1
} PsPathGuardResult;
PsPathGuardResult ps_pathguard_compare(
    const char *first,
    const char *second
);
int ps_pathguard_pair_safe(
    const char *score_path,
    const char *history_path
);
#endif