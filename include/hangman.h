#ifndef PS_HANGMAN_H
#define PS_HANGMAN_H
#include <stdio.h>
typedef struct {
    int head;
    int torso;
    int left_arm;
    int right_arm;
    int left_leg;
    int right_leg;
    int face;
} PsHangman;
int ps_hangman_state(
    unsigned int errors,
    unsigned int max_errors,
    PsHangman *state
);
void ps_hangman_draw(
    FILE *output,
    const PsHangman *state
);
void ps_hangman_describe(
    FILE *output,
    const PsHangman *state
);
void ps_hangman_show(
    FILE *output,
    unsigned int errors,
    unsigned int max_errors,
    int training,
    int visual,
    int accessible
);
#endif