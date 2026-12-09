#include "style.h"
#include <string.h>
#include <limits.h>
#include "duoplay.h"
#include "round.h"
#include "ui.h"
static int valid_session(
    const PsDuoSession *session
)
{
    return session &&
           session->configured &&
           session->chooser < 2 &&
           session->guesser < 2 &&
           session->chooser != session->guesser;
}
static int valid_display(
    const PsDisplay *display
)
{
    return display &&
           (ps_display_is_visual(display) ||
            ps_display_is_accessible(display));
}
int ps_duoplay_finish_round(
    PsDuoSession *session
)
{
    if (!valid_session(session) ||
        !session->round_ready) {
        return 0;
    }
    PsGameState state = session->game.state;
    if (state != PS_GAME_WON &&
        state != PS_GAME_LOST &&
        state != PS_GAME_ABANDONED) {
        return 0;
    }
    if (session->rounds_completed == UINT_MAX) {
        return 0;
    }
    if (state == PS_GAME_WON &&
        session->victories[session->guesser] == UINT_MAX) {
        return 0;
    }
    if (state == PS_GAME_LOST &&
        session->victories[session->chooser] == UINT_MAX) {
        return 0;
    }
    if (state == PS_GAME_WON) {
        session->victories[
            session->guesser
        ]++;
    } else if (state == PS_GAME_LOST) {
        session->victories[
            session->chooser
        ]++;
    }
    session->rounds_completed++;
    size_t previous_chooser = session->chooser;
    session->chooser = session->guesser;
    session->guesser = previous_chooser;
    session->round_ready = 0;
    return 1;
}
void ps_duoplay_scoreboard(
    FILE *output,
    const PsDuoSession *session
)
{
    if (!output ||
        !valid_session(session)) {
        return;
    }
    fprintf(output, "\nResultados da sessão\n");
    fprintf(
        output,
        "Partidas terminadas: %u.\n",
        session->rounds_completed
    );
    for (size_t i = 0; i < 2; i++) {
        fprintf(
            output,
            "%s: %u %s.\n",
            session->players[i],
            session->victories[i],
            session->victories[i] == 1
                ? "vitória"
                : "vitórias"
        );
    }
    if (session->victories[0] ==
        session->victories[1]) {
        fprintf(output, "Resultado: empate.\n");
    } else {
        size_t leader =
            session->victories[0] >
            session->victories[1] ? 0 : 1;
        fprintf(
            output,
            "Jogador em vantagem: %s.\n",
            session->players[leader]
        );
    }
}
int ps_duoplay_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display
)
{
    if (!input || !output ||
        !valid_session(session) ||
        !valid_display(display) ||
        !session->round_ready ||
        session->game.state != PS_GAME_PLAYING) {
        return 0;
    }
    size_t chooser = session->chooser;
    size_t guesser = session->guesser;
    fprintf(
        output,
        "\nPartida de dois jogadores\n"
    );
    fprintf(
        output,
        "Jogador que escolheu: %s.\n",
        session->players[chooser]
    );
    fprintf(
        output,
        "Jogador que tenta descobrir: %s.\n",
        session->players[guesser]
    );
    if (!ps_round_play_display(
            input,
            output,
            &session->game,
            display)) {
        return 0;
    }
    PsGameState state = session->game.state;
    if (!ps_duoplay_finish_round(session)) {
        return 0;
    }
    if (state == PS_GAME_WON) {
        ps_style_printf(
            output,
            PS_STYLE_SUCCESS, "Vencedor da partida: %s.\n",
            session->players[guesser]
        );
    } else if (state == PS_GAME_LOST) {
        ps_style_printf(
            output,
            PS_STYLE_SUCCESS, "Vencedor da partida: %s.\n",
            session->players[chooser]
        );
    } else {
        fprintf(
            output,
            "Partida abandonada. "
            "Não foi atribuída nenhuma vitória.\n"
        );
    }
    ps_duoplay_scoreboard(output, session);
    fprintf(
        output,
        "\nFunções trocadas para a próxima partida.\n"
    );
    fprintf(
        output,
        "Quem escolhe: %s.\n",
        ps_duo_chooser(session)
    );
    fprintf(
        output,
        "Quem tenta descobrir: %s.\n",
        ps_duo_guesser(session)
    );
    return 1;
}
int ps_duoplay_session(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display
)
{
    if (!input || !output ||
        !session ||
        !valid_display(display)) {
        return 0;
    }
    if (!ps_duo_prepare(
            input, output, session)) {
        return 0;
    }
    for (;;) {
        if (!ps_duo_prepare_round(
                input, output, session)) {
            fprintf(
                output,
                "Preparação da partida cancelada.\n"
            );
            break;
        }
        if (!ps_duoplay_round(
                input, output, session, display)) {
            return 0;
        }
        fprintf(output, "\nContinuar a sessão?\n");
        fprintf(output, "1. Jogar outra partida\n");
        fprintf(output, "0. Terminar sessão\n");
        int option;
        if (!ps_ui_read_option(
                input, output, 0, 1, &option) ||
            option == 0) {
            break;
        }
    }
    fprintf(
        output,
        "\nSessão de dois jogadores terminada.\n"
    );
    ps_duoplay_scoreboard(output, session);
    fprintf(
        output,
        "Regresso ao menu principal.\n"
    );
    return 1;
}