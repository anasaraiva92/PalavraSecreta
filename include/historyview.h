#ifndef PS_HISTORYVIEW_H
#define PS_HISTORYVIEW_H
#include <stdio.h>
#include <stddef.h>
#include "historyfilter.h"
#include "display.h"
#define PS_HISTORYVIEW_PAGE_SIZE 10
size_t ps_historyview_pages(
    const PsHistory *history,
    const PsHistoryFilter *filter
);
void ps_historyview_detail(
    FILE *output,
    const PsHistoryEntry *entry,
    size_t number
);
int ps_historyview_page(
    FILE *output,
    const PsHistory *history,
    const PsHistoryFilter *filter,
    const PsDisplay *display,
    size_t page
);
#endif