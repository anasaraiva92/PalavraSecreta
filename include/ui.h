#ifndef PS_UI_H
#define PS_UI_H
#include <stdio.h>
#include "dictionary.h"
typedef enum {
    PS_UI_END = -1,
    PS_UI_BACK = 0,
    PS_UI_SOLO = 1,
    PS_UI_TWO_PLAYERS = 2,
    PS_UI_TRAINING = 3,
    PS_UI_SCORES = 4,
    PS_UI_HISTORY = 5,
    PS_UI_HELP = 6,
    PS_UI_DISPLAY = 7,
    PS_UI_RETRY = 8
} PsUiMenu;
typedef enum {
    PS_UI_EASY = 1,
    PS_UI_MEDIUM = 2,
    PS_UI_HARD = 3
} PsUiDifficulty;
void ps_ui_menu_begin(
    FILE *output,
    const char *title
);
void ps_ui_menu_add(
    FILE *output,
    int option,
    const char *description
);
void ps_ui_menu_finish(void);
void ps_ui_main_menu(FILE *output);
void ps_ui_category_menu(FILE *output);
void ps_ui_difficulty_menu(FILE *output);
void ps_ui_help(FILE *output);
int ps_ui_read_option(
    FILE *input,
    FILE *output,
    int minimum,
    int maximum,
    int *option
);
int ps_ui_read_name(
    FILE *input,
    FILE *output,
    char *name,
    size_t capacity
);
void ps_ui_information_clear(void);
int ps_ui_information_add(
    FILE *output,
    const char *text
);
void ps_ui_information_flush(FILE *output);
#endif