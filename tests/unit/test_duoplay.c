#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "duoplay.h"
static int passed = 0;
static int failed = 0;
static void check(
    int condition,
    const char *name
)
{
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}
static FILE *new_stream(void)
{
    FILE *stream = tmpfile();
    if (!stream) exit(EXIT_FAILURE);
    return stream;
}
static void capture(
    FILE *stream,
    char *buffer,
    size_t capacity
)
{
    fflush(stream);
    rewind(stream);
    size_t n = fread(
        buffer, 1, capacity - 1, stream
    );
    buffer[n] = '\0';
}
static void setup(
    PsDuoSession *session
)
{
    if (!ps_duo_init(
            session,
            "Ana",
            "Rita",
            PS_UI_EASY) ||
        !ps_duo_start_round(
            session, "casa")) {
        exit(EXIT_FAILURE);
    }
}
static int simulate(
    PsDuoSession *session,
    PsDisplay *display,
    const char *commands,
    int full_session,
    char *buffer,
    size_t capacity
)
{
    FILE *input = new_stream();
    FILE *output = new_stream();
    fputs(commands, input);
    rewind(input);
    int result;
    if (full_session) {
        result = ps_duoplay_session(
            input, output, session, display
        );
    } else {
        result = ps_duoplay_round(
            input, output, session, display
        );
    }
    capture(output, buffer, capacity);
    fclose(input);
    fclose(output);
    return result;
}
int main(void)
{
    PsDuoSession session = {0};
    PsDisplay display;
    char buffer[131072];
    srand(12345);
    ps_display_init(&display);
    check(
        !ps_duoplay_finish_round(NULL),
        "Rejeitar sessao nula"
    );
    check(
        !ps_duoplay_finish_round(&session),
        "Rejeitar sessao nao configurada"
    );
    setup(&session);
    check(
        !ps_duoplay_finish_round(&session),
        "Nao terminar partida ainda em curso"
    );
    check(
        session.round_ready,
        "Preservar partida em curso"
    );
    check(
        session.rounds_completed == 0,
        "Nao contar partida incompleta"
    );
    check(
        ps_game_guess_word(
            &session.game, "casa"
        ) == PS_MOVE_WON,
        "Descobrir palavra secreta"
    );
    check(
        ps_duoplay_finish_round(&session),
        "Registar vitoria do jogador que adivinha"
    );
    check(
        session.victories[0] == 0,
        "Primeiro jogador sem vitorias"
    );
    check(
        session.victories[1] == 1,
        "Segundo jogador recebe vitoria"
    );
    check(
        session.rounds_completed == 1,
        "Contabilizar primeira partida"
    );
    check(
        session.chooser == 1,
        "Segundo jogador passa a escolher"
    );
    check(
        session.guesser == 0,
        "Primeiro jogador passa a adivinhar"
    );
    check(
        !session.round_ready,
        "Libertar partida terminada"
    );
    check(
        !ps_duoplay_finish_round(&session),
        "Impedir dupla contabilizacao"
    );
    check(
        session.victories[1] == 1,
        "Preservar vitoria sem duplicacao"
    );
    check(
        ps_duo_start_round(&session, "mesa"),
        "Preparar segunda partida"
    );
    check(
        session.game.errors == 0 &&
        session.game.attempts == 0 &&
        session.game.revealed_count == 0,
        "Reiniciar estado da partida"
    );
    check(
        ps_game_guess_word(
            &session.game, "mesa"
        ) == PS_MOVE_WON,
        "Primeiro jogador descobre palavra"
    );
    check(
        ps_duoplay_finish_round(&session),
        "Registar segunda vitoria"
    );
    check(
        session.victories[0] == 1 &&
        session.victories[1] == 1,
        "Ambos os jogadores com uma vitoria"
    );
    check(
        session.rounds_completed == 2,
        "Contabilizar duas partidas"
    );
    check(
        session.chooser == 0 &&
        session.guesser == 1,
        "Restaurar ordem inicial das funcoes"
    );
    setup(&session);
    check(
        simulate(
            &session, &display,
            "1\nx\n1\nz\n1\nb\n1\nd\n1\nf\n",
            0, buffer, sizeof(buffer)
        ),
        "Executar partida ate derrota"
    );
    check(
        session.game.state == PS_GAME_LOST,
        "Estado de derrota correto"
    );
    check(
        session.victories[0] == 1 &&
        session.victories[1] == 0,
        "Vitoria atribuida a quem escolheu"
    );
    check(
        strstr(
            buffer,
            "Vencedor da partida: Ana."
        ) != NULL,
        "Anunciar vencedor correto"
    );
    check(
        strstr(buffer, "+-------+") != NULL,
        "Apresentar boneco durante partida"
    );
    check(
        strstr(
            buffer,
            "Todas as partes principais"
        ) != NULL,
        "Boneco completo apos derrota"
    );
    setup(&session);
    check(
        simulate(
            &session, &display,
            "2\ncasa\n",
            0, buffer, sizeof(buffer)
        ),
        "Executar partida ate vitoria"
    );
    check(
        session.game.state == PS_GAME_WON,
        "Estado de vitoria correto"
    );
    check(
        session.victories[1] == 1,
        "Contabilizar vitoria do segundo jogador"
    );
    check(
        strstr(
            buffer,
            "Vencedor da partida: Rita."
        ) != NULL,
        "Anunciar vitoria do segundo jogador"
    );
    check(
        strstr(buffer, "Rita: 1 vitória.") != NULL,
        "Apresentar contador no singular"
    );
    check(
        strstr(buffer, "Ana: 0 vitórias.") != NULL,
        "Apresentar contador no plural"
    );
    check(
        strstr(
            buffer,
            "Jogador em vantagem: Rita."
        ) != NULL,
        "Apresentar jogador em vantagem"
    );
    check(
        strstr(
            buffer,
            "Quem escolhe: Rita."
        ) != NULL,
        "Anunciar troca de funcoes"
    );
    setup(&session);
    check(
        simulate(
            &session, &display,
            "0\ns\n",
            0, buffer, sizeof(buffer)
        ),
        "Abandonar partida"
    );
    check(
        session.game.state == PS_GAME_ABANDONED,
        "Estado de abandono correto"
    );
    check(
        session.victories[0] == 0 &&
        session.victories[1] == 0,
        "Abandono nao atribui vitorias"
    );
    check(
        session.rounds_completed == 1,
        "Contabilizar partida abandonada"
    );
    check(
        session.chooser == 1 &&
        session.guesser == 0,
        "Alternar funcoes apos abandono"
    );
    check(
        strstr(
            buffer,
            "Não foi atribuída nenhuma vitória."
        ) != NULL,
        "Informar ausencia de vencedor"
    );
    check(
        strstr(
            buffer,
            "Resultado: empate."
        ) != NULL,
        "Apresentar empate"
    );
    setup(&session);
    ps_display_set_mode(
        &display, PS_DISPLAY_VISUAL
    );
    check(
        simulate(
            &session, &display,
            "1\nx\n2\ncasa\n",
            0, buffer, sizeof(buffer)
        ),
        "Executar partida no modo visual"
    );
    check(
        strstr(buffer, "+-------+") != NULL &&
        strstr(buffer, "Descrição do boneco") == NULL,
        "Modo visual sem descricao detalhada"
    );
    setup(&session);
    ps_display_set_mode(
        &display, PS_DISPLAY_ACCESSIBLE
    );
    check(
        simulate(
            &session, &display,
            "1\nx\n2\ncasa\n",
            0, buffer, sizeof(buffer)
        ),
        "Executar partida no modo acessivel"
    );
    check(
        strstr(buffer, "+-------+") == NULL &&
        strstr(buffer, "Cabeça desenhada.") != NULL,
        "Modo acessivel sem desenho"
    );
    setup(&session);
    ps_display_set_mode(
        &display, PS_DISPLAY_COMBINED
    );
    check(
        simulate(
            &session, &display,
            "1\nx\n2\ncasa\n",
            0, buffer, sizeof(buffer)
        ),
        "Executar partida no modo combinado"
    );
    check(
        strstr(buffer, "+-------+") != NULL &&
        strstr(buffer, "Cabeça desenhada.") != NULL,
        "Modo combinado apresenta ambas as componentes"
    );
    setup(&session);
    check(
        simulate(
            &session, &display,
            "7\n2\n2\ncasa\n",
            0, buffer, sizeof(buffer)
        ),
        "Alterar modo durante partida"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Preservar modo escolhido"
    );
    setup(&session);
    check(
        simulate(
            &session, &display,
            "3\n2\ncasa\n",
            0, buffer, sizeof(buffer)
        ),
        "Utilizar pista na modalidade de dois jogadores"
    );
    check(
        session.game.hints_used == 1,
        "Contabilizar pista utilizada"
    );
    setup(&session);
    check(
        simulate(
            &session, &display,
            "",
            0, buffer, sizeof(buffer)
        ),
        "Tratar fim de entrada durante partida"
    );
    check(
        session.game.state == PS_GAME_ABANDONED,
        "Fim de entrada abandona partida"
    );
    check(
        session.victories[0] == 0 &&
        session.victories[1] == 0,
        "Fim de entrada nao atribui vitorias"
    );
    ps_display_init(&display);
    check(
        simulate(
            &session, &display,
            "Ana\nRita\n1\n"
            "casa\n2\ncasa\n1\n"
            "mesa\n2\nmesa\n0\n",
            1, buffer, sizeof(buffer)
        ),
        "Executar sessao completa com duas partidas"
    );
    check(
        session.rounds_completed == 2,
        "Sessao completa contabiliza duas partidas"
    );
    check(
        session.victories[0] == 1 &&
        session.victories[1] == 1,
        "Sessao completa termina empatada"
    );
    check(
        session.chooser == 0 &&
        session.guesser == 1,
        "Alternancia completa das funcoes"
    );
    check(
        strstr(
            buffer,
            "Sessão de dois jogadores terminada."
        ) != NULL,
        "Confirmar fim da sessao"
    );
    check(
        strstr(
            buffer,
            "Regresso ao menu principal."
        ) != NULL,
        "Informar regresso ao menu"
    );
    check(
        strstr(
            buffer,
            "Rita escolhe a palavra secreta."
        ) != NULL,
        "Segundo jogador escolhe nova palavra"
    );
    check(
        strstr(
            buffer,
            "É a vez de Ana jogar."
        ) != NULL,
        "Primeiro jogador recebe segunda partida"
    );
    check(
        strchr(buffer, 27) == NULL,
        "Sessao sem dependencia de ANSI"
    );
    printf(
        "\n===== DEMONSTRACAO DE DUAS PARTIDAS =====\n"
    );
    printf("%s", buffer);
    check(
        simulate(
            &session, &display,
            "Ana\nRita\n0\n",
            1, buffer, sizeof(buffer)
        ) == 0,
        "Cancelar configuracao da sessao"
    );
    check(
        simulate(
            &session, &display,
            "Ana\nRita\n1\n",
            1, buffer, sizeof(buffer)
        ),
        "Cancelar introducao da palavra"
    );
    check(
        session.rounds_completed == 0,
        "Cancelamento nao contabiliza partida"
    );
    check(
        simulate(
            &session, &display,
            "Ana\nRita\n1\n"
            "casa\n2\ncasa\n",
            1, buffer, sizeof(buffer)
        ),
        "Terminar sessao por fim de entrada"
    );
    check(
        session.rounds_completed == 1 &&
        session.victories[1] == 1,
        "Preservar resultados ao terminar entrada"
    );
    check(
        simulate(
            &session, &display,
            "Ana\nRita\n1\n"
            "casa\n2\ncasa\n99\n0\n",
            1, buffer, sizeof(buffer)
        ),
        "Recuperar de opcao de continuacao invalida"
    );
    setup(&session);
    check(
        !ps_duoplay_round(
            NULL, stdout, &session, &display
        ),
        "Rejeitar entrada nula"
    );
    check(
        !ps_duoplay_round(
            stdin, NULL, &session, &display
        ),
        "Rejeitar saida nula"
    );
    check(
        !ps_duoplay_round(
            stdin, stdout, NULL, &display
        ),
        "Rejeitar sessao nula durante partida"
    );
    check(
        !ps_duoplay_round(
            stdin, stdout, &session, NULL
        ),
        "Rejeitar apresentacao nula"
    );
    check(
        !ps_duoplay_session(
            stdin, stdout, NULL, &display
        ),
        "Rejeitar destino nulo da sessao"
    );
    check(
        !ps_duoplay_session(
            stdin, stdout, &session, NULL
        ),
        "Rejeitar apresentacao nula da sessao"
    );
    setup(&session);
    session.chooser = 1;
    session.guesser = 1;
    check(
        !ps_duoplay_finish_round(&session),
        "Rejeitar funcoes iguais"
    );
    setup(&session);
    ps_game_guess_word(
        &session.game, "casa"
    );
    session.rounds_completed = UINT_MAX;
    check(
        !ps_duoplay_finish_round(&session),
        "Impedir excesso do contador de partidas"
    );
    check(
        session.round_ready &&
        session.victories[1] == 0,
        "Preservar estado apos excesso do contador"
    );
    setup(&session);
    ps_game_guess_word(
        &session.game, "casa"
    );
    session.victories[1] = UINT_MAX;
    check(
        !ps_duoplay_finish_round(&session),
        "Impedir excesso do contador de vitorias"
    );
    ps_duoplay_scoreboard(NULL, &session);
    ps_duoplay_scoreboard(stdout, NULL);
    check(
        1,
        "Tratar argumentos nulos na classificacao"
    );
    printf("\n===== RESULTADOS DUOPLAY =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}