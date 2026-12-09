#ifndef PS_SAVEGUARD_H
#define PS_SAVEGUARD_H
#include <stdio.h>
#include "history.h"
/* Read-only preflight; caller must hold the application lock. */
int ps_saveguard_check(FILE *output, const PsHistory *history,
    const char *score_path, const char *history_path,
    const char *pending_path, const char *transaction_path);
#endif