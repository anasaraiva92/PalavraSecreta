#ifndef PS_HISTORYFILE_H
#define PS_HISTORYFILE_H
#include "history.h"
#define PS_HISTORYFILE_DEFAULT "runtime/historico.txt"
#define PS_HISTORYFILE_SIGNATURE "PALAVRA_SECRETA_HISTORY_V1"
#define PS_HISTORYFILE_SIGNATURE_V1 PS_HISTORYFILE_SIGNATURE
#define PS_HISTORYFILE_SIGNATURE_V2 "PALAVRA_SECRETA_HISTORY_V2"
typedef enum {
    PS_HISTORYFILE_OK = 1,
    PS_HISTORYFILE_NOT_FOUND = 0,
    PS_HISTORYFILE_IO_ERROR = -1,
    PS_HISTORYFILE_INVALID = -2
} PsHistoryFileResult;
PsHistoryFileResult ps_history_save(
    const PsHistory *history,
    const char *path
);
PsHistoryFileResult ps_history_load(
    PsHistory *history,
    const char *path
);
#endif