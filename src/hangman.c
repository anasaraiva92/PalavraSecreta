#include "hangman.h"
#include "style.h"
int ps_hangman_state(
    unsigned int errors,
    unsigned int max_errors,
    PsHangman *state
)
{
    if (!state || max_errors == 0) {
        return 0;
    }
    if (errors > max_errors) {
        errors = max_errors;
    }
    unsigned int stage;
    if (max_errors == 5) {
        stage = errors;
        if (errors == 5) {
            stage = 6;
        }
    } else if (max_errors == 6 ||
               max_errors == 7) {
        stage = errors;
    } else {
        stage = (unsigned int)(
            ((unsigned long long)errors * 6ULL)
            / max_errors
        );
    }
    *state = (PsHangman){0};
    state->head = stage >= 1;
    state->torso = stage >= 2;
    state->left_arm = stage >= 3;
    state->right_arm = stage >= 4;
    state->left_leg = stage >= 5;
    state->right_leg = stage >= 6;
    state->face = stage >= 7;
    return 1;
}
void ps_hangman_draw(
    FILE *output,
    const PsHangman *state
)
{
    if (!output || !state) return;
    PsStyle body_style =
        (state->head &&
         state->torso &&
         state->left_arm &&
         state->right_arm &&
         state->left_leg &&
         state->right_leg)
        ? PS_STYLE_ERROR
        : PS_STYLE_WARNING;
    fprintf(output, "\n");
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "  +-------+\n"
    );
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "  |       |\n"
    );
    ps_style_write(output, PS_STYLE_TITLE, "  |");
    if (state->face) {
        ps_style_write(
            output,
            body_style,
            "      (x_x)\n"
        );
    } else if (state->head) {
        ps_style_write(
            output,
            body_style,
            "       O\n"
        );
    } else {
        fprintf(output, "\n");
    }
    ps_style_write(output, PS_STYLE_TITLE, "  |");
    ps_style_printf(
        output,
        body_style,
        "      %c%c%c\n",
        state->left_arm ? '/' : ' ',
        state->torso ? '|' : ' ',
        state->right_arm ? '\\' : ' '
    );
    ps_style_write(output, PS_STYLE_TITLE, "  |");
    ps_style_printf(
        output,
        body_style,
        "      %c %c\n",
        state->left_leg ? '/' : ' ',
        state->right_leg ? '\\' : ' '
    );
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "  |\n"
    );
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "=======\n"
    );
}
void ps_hangman_describe(
    FILE *output,
    const PsHangman *state
)
{
    if (!output || !state) return;
    ps_style_write(output, PS_STYLE_TITLE, "\nDescrição do boneco:\n");
    if (!state->head &&
        !state->torso &&
        !state->left_arm &&
        !state->right_arm &&
        !state->left_leg &&
        !state->right_leg &&
        !state->face) {
        fprintf(
            output,
            "Ainda não foi desenhada nenhuma parte do corpo.\n"
        );
        return;
    }
    if (state->head) {
        fprintf(output, "Cabeça desenhada.\n");
    }
    if (state->torso) {
        fprintf(output, "Tronco desenhado.\n");
    }
    if (state->left_arm) {
        fprintf(output, "Braço esquerdo desenhado.\n");
    }
    if (state->right_arm) {
        fprintf(output, "Braço direito desenhado.\n");
    }
    if (state->left_leg) {
        fprintf(output, "Perna esquerda desenhada.\n");
    }
    if (state->right_leg) {
        fprintf(output, "Perna direita desenhada.\n");
    }
    if (state->face) {
        fprintf(output, "Rosto desenhado.\n");
    }
    if (state->head &&
        state->torso &&
        state->left_arm &&
        state->right_arm &&
        state->left_leg &&
        state->right_leg) {
        fprintf(
            output,
            "Todas as partes principais do corpo estão desenhadas.\n"
        );
    }
}
void ps_hangman_show(
    FILE *output,
    unsigned int errors,
    unsigned int max_errors,
    int training,
    int visual,
    int accessible
)
{
    if (!output) return;
    PsHangman state;
    unsigned int limit =
        training ? 7 : max_errors;
    if (!ps_hangman_state(
            errors, limit, &state)) {
        return;
    }
    if (visual) {
        ps_hangman_draw(output, &state);
    }
    if (accessible) {
        ps_hangman_describe(output, &state);
    }
    if (training) {
        fprintf(
            output,
            "Modo de treino: %u erros, sem limite.\n",
            errors
        );
    } else {
        unsigned int remaining =
            errors >= max_errors
                ? 0
                : max_errors - errors;
        PsStyle errors_style =
            remaining == 0
                ? PS_STYLE_ERROR
                : (errors > 0
                    ? PS_STYLE_WARNING
                    : PS_STYLE_NORMAL);
        PsStyle remaining_style =
            remaining == 0
                ? PS_STYLE_ERROR
                : (remaining == 1
                    ? PS_STYLE_WARNING
                    : PS_STYLE_NORMAL);
        ps_style_printf(
            output,
            errors_style,
            "Erros cometidos: %u de %u.\n",
            errors,
            max_errors
        );
        ps_style_printf(
            output,
            remaining_style,
            "Erros restantes: %u.\n",
            remaining
        );
    }
}