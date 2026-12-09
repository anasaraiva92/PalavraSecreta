#include "competition.h"
#include "round.h"
#include "input.h"
#include <stdlib.h>
#include <string.h>
static PsCompetitionResult save_win(
    FILE *output,
    PsScores *scores,
    const char *player,
    const char *path
)
{
    PsScores *temporary;
    const PsScoreEntry *entry;
    temporary = malloc(sizeof(*temporary));
    if (!temporary) {
        fputs(
            "Não foi possível preparar a pontuação.\n",
            output
        );
        return PS_COMPETITION_ERROR;
    }
    *temporary = *scores;
    if (!ps_scores_record_win(temporary, player)) {
        free(temporary);
        fputs(
            "Não foi possível registar a vitória.\n",
            output
        );
        return PS_COMPETITION_ERROR;
    }
    if (ps_scores_save(temporary, path) != PS_SCOREFILE_OK) {
        free(temporary);
        fputs(
            "Não foi possível guardar a pontuação.\n",
            output
        );
        fputs(
            "A classificação anterior foi preservada.\n",
            output
        );
        return PS_COMPETITION_ERROR;
    }
    *scores = *temporary;
    free(temporary);
    entry = ps_scores_find(scores, player);
    fputs(
        "\nVitória registada na classificação.\n",
        output
    );
    fprintf(
        output,
        "Foram atribuídos %lu pontos.\n",
        PS_SCORE_WIN_POINTS
    );
    if (entry) {
        fprintf(
            output,
            "Jogador: %s.\n",
            entry->name
        );
        fprintf(
            output,
            "Pontuação acumulada: %lu pontos.\n",
            entry->points
        );
        fprintf(
            output,
            "Total de vitórias: %lu.\n",
            entry->wins
        );
    }
    fflush(output);
    return PS_COMPETITION_SAVED;
}
PsCompetitionResult ps_competition_solo(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *path
)
{
    if (!input ||
        !output ||
        !session ||
        !display ||
        !scores ||
        !path ||
        !*path ||
        scores->count > PS_SCORE_MAX_PLAYERS) {
        return PS_COMPETITION_ERROR;
    }
    if (!ps_display_is_visual(display) &&
        !ps_display_is_accessible(display)) {
        return PS_COMPETITION_ERROR;
    }
    if (!memchr(
        session->player,
        '\0',
        sizeof(session->player)
    ) ||
        !ps_validate_name(session->player)) {
        return PS_COMPETITION_ERROR;
    }
    if (session->game.training) {
        fputs(
            "O treino não pertence à competição.\n",
            output
        );
        return PS_COMPETITION_ERROR;
    }
    if (session->game.state != PS_GAME_PLAYING) {
        fputs(
            "Esta partida já terminou.\n",
            output
        );
        return PS_COMPETITION_ERROR;
    }
    if (!ps_round_play_display(
        input,
        output,
        &session->game,
        display
    )) {
        return PS_COMPETITION_ERROR;
    }
    if (session->game.state == PS_GAME_WON) {
        return save_win(
            output,
            scores,
            session->player,
            path
        );
    }
    if (session->game.state == PS_GAME_LOST ||
        session->game.state == PS_GAME_ABANDONED) {
        fputs(
            "Não foram atribuídos pontos.\n",
            output
        );
        fflush(output);
        return PS_COMPETITION_NO_POINTS;
    }
    return PS_COMPETITION_ERROR;
}