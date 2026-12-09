#ifndef PS_SCOREFILE_H
#define PS_SCOREFILE_H
#include "scores.h"
#define PS_SCOREFILE_DEFAULT "runtime/pontuacoes.txt"
#define PS_SCOREFILE_SIGNATURE "PALAVRA_SECRETA_SCORES_V1"
typedef enum {
    PS_SCOREFILE_OK = 1,
    PS_SCOREFILE_NOT_FOUND = 0,
    PS_SCOREFILE_IO_ERROR = -1,
    PS_SCOREFILE_INVALID = -2
} PsScoreFileResult;
PsScoreFileResult ps_scores_save(
    const PsScores *scores,
    const char *path
);
PsScoreFileResult ps_scores_load(
    PsScores *scores,
    const char *path
);
#endif