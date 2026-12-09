#include "ui.h"
#include <string.h>
#include "duo.h"
#include "input.h"
#include "unicode.h"
#include "secret.h"
int ps_duo_names_valid(
    const char *player1,
    const char *player2
)
{
    if (!player1 || !player2) {
        return 0;
    }
    if (strlen(player1) >= PS_SOLO_NAME_CAPACITY ||
        strlen(player2) >= PS_SOLO_NAME_CAPACITY) {
        return 0;
    }
    if (!ps_validate_name(player1) ||
        !ps_validate_name(player2)) {
        return 0;
    }
    char normalized1[PS_SOLO_NAME_CAPACITY];
    char normalized2[PS_SOLO_NAME_CAPACITY];
    if (!ps_utf8_lower(
            player1,
            normalized1,
            sizeof(normalized1)) ||
        !ps_utf8_lower(
            player2,
            normalized2,
            sizeof(normalized2))) {
        return 0;
    }
    ps_trim(normalized1);
    ps_trim(normalized2);
    return strcmp(
        normalized1, normalized2
    ) != 0;
}
int ps_duo_init(
    PsDuoSession *session,
    const char *player1,
    const char *player2,
    PsUiDifficulty difficulty
)
{
    if (!session ||
        !ps_duo_names_valid(player1, player2)) {
        return 0;
    }
    PsSoloDifficulty config;
    if (!ps_solo_difficulty(
            difficulty, &config)) {
        return 0;
    }
    PsDuoSession temporary = {0};
    strcpy(temporary.players[0], player1);
    strcpy(temporary.players[1], player2);
    ps_trim(temporary.players[0]);
    ps_trim(temporary.players[1]);
    temporary.chooser = 0;
    temporary.guesser = 1;
    temporary.difficulty = difficulty;
    temporary.configured = 1;
    temporary.round_ready = 0;
    *session = temporary;
    return 1;
}
const char *ps_duo_chooser(
    const PsDuoSession *session
)
{
    if (!session ||
        !session->configured ||
        session->chooser > 1) {
        return NULL;
    }
    return session->players[
        session->chooser
    ];
}
const char *ps_duo_guesser(
    const PsDuoSession *session
)
{
    if (!session ||
        !session->configured ||
        session->guesser > 1) {
        return NULL;
    }
    return session->players[
        session->guesser
    ];
}
int ps_duo_start_round(
    PsDuoSession *session,
    const char *secret
)
{
    if (!session ||
        !session->configured ||
        session->round_ready ||
        !secret ||
        session->chooser > 1 ||
        session->guesser > 1 ||
        session->chooser == session->guesser) {
        return 0;
    }
    PsSoloDifficulty config;
    if (!ps_solo_difficulty(
            session->difficulty, &config)) {
        return 0;
    }
    if (!ps_secret_validate(
            secret,
            config.minimum,
            config.maximum)) {
        return 0;
    }
    PsGame temporary = {0};
    if (!ps_game_init(
            &temporary,
            secret,
            config.max_errors,
            config.max_hints,
            0)) {
        return 0;
    }
    session->game = temporary;
    session->round_ready = 1;
    return 1;
}
int ps_duo_prepare(
    FILE *input,
    FILE *output,
    PsDuoSession *session
)
{
    if (!input || !output || !session) {
        return 0;
    }
    char player1[PS_SOLO_NAME_CAPACITY];
    char player2[PS_SOLO_NAME_CAPACITY];
    int difficulty;
    fprintf(
        output,
        "\nModo de dois jogadores\n"
    );
    fprintf(output, "Identificação do jogador 1.\n");
    if (!ps_ui_read_name(
            input, output,
            player1, sizeof(player1))) {
        return 0;
    }
    for (;;) {
        fprintf(
            output,
            "Identificação do jogador 2.\n"
        );
        if (!ps_ui_read_name(
                input, output,
                player2, sizeof(player2))) {
            return 0;
        }
        if (ps_duo_names_valid(
                player1, player2)) {
            break;
        }
        fprintf(
            output,
            "Os jogadores devem utilizar nomes diferentes.\n"
        );
    }
    ps_ui_difficulty_menu(output);
    if (!ps_ui_read_option(
            input, output,
            0, 3, &difficulty)) {
        return 0;
    }
    if (difficulty == 0) {
        fprintf(
            output,
            "Preparação cancelada.\n"
        );
        return 0;
    }
    if (!ps_duo_init(
            session,
            player1,
            player2,
            (PsUiDifficulty)difficulty)) {
        return 0;
    }
    fprintf(
        output,
        "\nJogadores preparados.\n"
    );
    fprintf(
        output,
        "Jogador 1: %s.\n",
        session->players[0]
    );
    fprintf(
        output,
        "Jogador 2: %s.\n",
        session->players[1]
    );
    fprintf(
        output,
        "Quem escolhe a palavra: %s.\n",
        ps_duo_chooser(session)
    );
    fprintf(
        output,
        "Quem tenta descobrir: %s.\n",
        ps_duo_guesser(session)
    );
    return 1;
}
int ps_duo_prepare_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session
)
{
    if (!input || !output ||
        !session ||
        !session->configured ||
        session->round_ready) {
        return 0;
    }
    const char *chooser =
        ps_duo_chooser(session);
    const char *guesser =
        ps_duo_guesser(session);
    if (!chooser || !guesser ||
        session->chooser == session->guesser) {
        return 0;
    }
    PsSoloDifficulty config;
    if (!ps_solo_difficulty(
            session->difficulty, &config)) {
        return 0;
    }
    fprintf(
        output,
        "\nPreparação da partida\n"
    );
    fprintf(
        output,
        "%s escolhe a palavra secreta.\n",
        chooser
    );
    fprintf(
        output,
        "%s deve aguardar sem observar a introdução.\n",
        guesser
    );
    fprintf(
        output,
        "Se utilizares um leitor de ecrã, "
        "confirma que os caracteres escritos "
        "não são anunciados ao outro jogador.\n"
    );
    char role_message[512];
    int role_length = snprintf(
        role_message,
        sizeof(role_message),
        "Preparação da partida. "
        "%s escolhe a palavra secreta. "
        "%s deve aguardar sem observar a introdução. "
        "Confirma que os caracteres escritos "
        "não são anunciados ao outro jogador. ",
        chooser,
        guesser
    );
    if (role_length > 0 &&
        (size_t)role_length < sizeof(role_message)) {
        (void)ps_ui_information_add(
            output,
            role_message
        );
    }
    fflush(output);
    ps_ui_information_flush(output);
    char secret[PS_SECRET_CAPACITY] = {0};
    if (!ps_secret_read(
            input,
            output,
            secret,
            sizeof(secret),
            config.minimum,
            config.maximum)) {
        memset(secret, 0, sizeof(secret));
        return 0;
    }
    int result = ps_duo_start_round(
        session, secret
    );
    memset(secret, 0, sizeof(secret));
    if (!result) {
        return 0;
    }
    fprintf(
        output,
        "Partida preparada.\n"
    );
    fprintf(
        output,
        "É a vez de %s jogar.\n",
        guesser
    );
    fprintf(
        output,
        "Comprimento da palavra: %zu letras.\n",
        session->game.length
    );
    fprintf(
        output,
        "Erros permitidos: %u.\n",
        session->game.max_errors
    );
    fprintf(
        output,
        "Pistas disponíveis: %u.\n",
        session->game.max_hints
    );
    return 1;
}