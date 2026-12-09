#ifndef PS_HISTORYMENU_H
#define PS_HISTORYMENU_H
#include <stdio.h>
#include "historyview.h"
void ps_historymenu_options(FILE *output);
void ps_historymenu_filters(
    FILE *output,
    const PsHistoryFilter *filter
);
int ps_historymenu_run(
    FILE *input,
    FILE *output,
    const PsHistory *history,
    PsDisplay *display
);
#endif