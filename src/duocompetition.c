#include "duocompetition.h"
#include "duoplay.h"
#include "ui.h"
#include "input.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
static int valid_arguments(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *path
)
{
    return input &&
        output &&
        session &&
        display &&
        scores &&
        path &&
        *path &&
        scores->count <= PS_SCORE_MAX_PLAYERS &&
        (
            ps_display_is_visual(display) ||
            ps_display_is_accessible(display)
        );
}
static PsCompetitionResult save_winner(
    FILE *output,
    PsScores *scores,
    const char *winner,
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
    if (!ps_scores_record_win(temporary, winner)) {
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
        fflush(output);
        return PS_COMPETITION_ERROR;
    }
    *scores = *temporary;
    free(temporary);
    entry = ps_scores_find(scores, winner);
    fputs(
        "\nVitória registada na classificação permanente.\n",
        output
    );
    fprintf(
        output,
        "Vencedor: %s.\n",
        winner
    );
    fprintf(
        output,
        "Foram atribuídos %lu pontos.\n",
        PS_SCORE_WIN_POINTS
    );
    if (entry) {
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
PsCompetitionResult ps_duocompetition_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *path
)
{
    char chooser[PS_SOLO_NAME_CAPACITY];
    char guesser[PS_SOLO_NAME_CAPACITY];
    const char *winner;
    if (!valid_arguments(
        input,
        output,
        session,
        display,
        scores,
        path
    )) {
        return PS_COMPETITION_ERROR;
    }
    if (!session->configured ||
        !session->round_ready ||
        session->chooser >= 2 ||
        session->guesser >= 2 ||
        session->chooser == session->guesser ||
        session->game.state != PS_GAME_PLAYING ||
        session->game.training) {
        return PS_COMPETITION_ERROR;
    }
    if (session->rounds_completed == UINT_MAX ||
        session->victories[0] == UINT_MAX ||
        session->victories[1] == UINT_MAX) {
        return PS_COMPETITION_ERROR;
    }
    if (!memchr(
        session->players[0],
        '\0',
        sizeof(session->players[0])
    ) ||
        !memchr(
            session->players[1],
            '\0',
            sizeof(session->players[1])
        )) {
        return PS_COMPETITION_ERROR;
    }
    if (!ps_duo_names_valid(
        session->players[0],
        session->players[1]
    )) {
        return PS_COMPETITION_ERROR;
    }
    strcpy(
        chooser,
        session->players[session->chooser]
    );
    strcpy(
        guesser,
        session->players[session->guesser]
    );
    if (!ps_duoplay_round(
        input,
        output,
        session,
        display
    )) {
        return PS_COMPETITION_ERROR;
    }
    if (session->game.state == PS_GAME_ABANDONED) {
        fputs(
            "Não foram atribuídos pontos competitivos.\n",
            output
        );
        fflush(output);
        return PS_COMPETITION_NO_POINTS;
    }
    if (session->game.state == PS_GAME_WON) {
        winner = guesser;
    }
    else if (session->game.state == PS_GAME_LOST) {
        winner = chooser;
    }
    else {
        return PS_COMPETITION_ERROR;
    }
    return save_winner(
        output,
        scores,
        winner,
        path
    );
}
int ps_duocompetition_session(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *path
)
{
    int option;
    PsCompetitionResult result;
    if (!valid_arguments(
        input,
        output,
        session,
        display,
        scores,
        path
    )) {
        return 0;
    }
    if (!ps_duo_prepare(input, output, session)) {
        return 0;
    }
    for (;;) {
        if (!ps_duo_prepare_round(
            input,
            output,
            session
        )) {
            fputs(
                "Preparação da partida cancelada.\n",
                output
            );
            break;
        }
        result = ps_duocompetition_round(
            input,
            output,
            session,
            display,
            scores,
            path
        );
        if (result == PS_COMPETITION_ERROR) {
            fputs(
                "Sessão interrompida por erro competitivo.\n",
                output
            );
            ps_duoplay_scoreboard(output, session);
            fflush(output);
            return 0;
        }
        fputs(
            "\nContinuar a sessão?\n",
            output
        );
        fputs(
            "1. Jogar outra partida\n",
            output
        );
        fputs(
            "0. Terminar sessão\n",
            output
        );
        if (!ps_ui_read_option(
            input,
            output,
            0,
            1,
            &option
        ) || option == 0) {
            break;
        }
    }
    fputs(
        "\nSessão competitiva terminada.\n",
        output
    );
    ps_duoplay_scoreboard(output, session);
    fputs(
        "Regresso ao menu principal.\n",
        output
    );
    fflush(output);
    return 1;
}