#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "round.h"
#include "display.h"
static int passed = 0;
static int failed = 0;
static void check(int condition, const char *name)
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
static void init_game(
    PsGame *game,
    unsigned int errors,
    unsigned int hints,
    int training
)
{
    if (!ps_game_init(
            game, "casa", errors, hints, training)) {
        exit(EXIT_FAILURE);
    }
}
static int run_round(
    PsGame *game,
    PsDisplay *display,
    const char *commands,
    char *buffer,
    size_t capacity
)
{
    FILE *input = new_stream();
    FILE *output = new_stream();
    fputs(commands, input);
    rewind(input);
    int result = ps_round_play_display(
        input, output, game, display
    );
    fflush(output);
    rewind(output);
    size_t n = fread(
        buffer, 1, capacity - 1, output
    );
    buffer[n] = '\0';
    fclose(input);
    fclose(output);
    return result;
}
int main(void)
{
    PsGame game;
    PsDisplay display;
    char buffer[65536];
    srand(12345);
    ps_display_init(&display);
    init_game(&game, 5, 3, 0);
    ps_display_set_mode(
        &display, PS_DISPLAY_VISUAL
    );
    check(
        run_round(
            &game, &display,
            "1\nx\n1\nc\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Executar partida visual"
    );
    check(
        game.state == PS_GAME_WON,
        "Vitoria no modo visual"
    );
    check(
        strstr(buffer, "+-------+") != NULL,
        "Modo visual apresenta forca"
    );
    check(
        strstr(buffer, "[_] [_] [_] [_]") != NULL,
        "Palavra inicialmente oculta"
    );
    check(
        strstr(buffer, "[c] [_] [_] [_]") != NULL,
        "Letras atualizadas apos resposta correta"
    );
    check(
        strstr(buffer, "[c] [a] [s] [a]") != NULL,
        "Palavra visual completa na vitoria"
    );
    check(
        strstr(buffer, "Descrição do boneco") == NULL,
        "Visual omite descricao do boneco"
    );
    check(
        strstr(buffer, "Descrição da palavra") == NULL,
        "Visual omite descricao das letras"
    );
    check(
        game.errors == 1,
        "Contagem de erros preservada"
    );
    init_game(&game, 5, 3, 0);
    ps_display_set_mode(
        &display, PS_DISPLAY_ACCESSIBLE
    );
    check(
        run_round(
            &game, &display,
            "1\nx\n1\nc\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Executar partida acessivel"
    );
    check(
        game.state == PS_GAME_WON,
        "Vitoria no modo acessivel"
    );
    check(
        strstr(buffer, "+-------+") == NULL,
        "Acessivel nao apresenta desenho"
    );
    check(
        strstr(buffer, "[_]") == NULL,
        "Acessivel nao apresenta caixas"
    );
    check(
        strstr(buffer, "Cabeça desenhada.") != NULL,
        "Descricao acompanha primeiro erro"
    );
    check(
        strstr(buffer, "Posição 1: letra c.") != NULL,
        "Descricao acompanha letra descoberta"
    );
    check(
        strstr(buffer, "Posição 4: letra a.") != NULL,
        "Descricao final completa"
    );
    init_game(&game, 5, 3, 0);
    ps_display_set_mode(
        &display, PS_DISPLAY_COMBINED
    );
    check(
        run_round(
            &game, &display,
            "1\nx\n1\nc\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Executar partida combinada"
    );
    check(
        strstr(buffer, "+-------+") != NULL &&
        strstr(buffer, "Descrição do boneco") != NULL,
        "Combinado apresenta desenho e descricao"
    );
    check(
        strstr(buffer, "[c]") != NULL &&
        strstr(buffer, "Posição 1: letra c.") != NULL,
        "Combinado apresenta ambas as formas da palavra"
    );
    check(
        strstr(buffer, "7. Alterar o modo") != NULL,
        "Menu permite alterar apresentacao"
    );
    init_game(&game, 5, 3, 0);
    ps_display_set_mode(
        &display, PS_DISPLAY_VISUAL
    );
    check(
        run_round(
            &game, &display,
            "1\nx\n7\n2\n1\nc\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Alterar modo durante partida"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Novo modo permanece selecionado"
    );
    check(
        strstr(buffer, "Modo de apresentação selecionado: Acessível") != NULL,
        "Confirmacao da alteracao"
    );
    check(
        game.state == PS_GAME_WON &&
        game.errors == 1 &&
        game.attempts == 3,
        "Alteracao nao interfere nas jogadas"
    );
    init_game(&game, 5, 3, 0);
    ps_display_set_mode(
        &display, PS_DISPLAY_COMBINED
    );
    check(
        run_round(
            &game, &display,
            "7\n0\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Cancelar alteracao do modo"
    );
    check(
        display.mode == PS_DISPLAY_COMBINED,
        "Cancelamento preserva modo"
    );
    init_game(&game, 5, 3, 0);
    check(
        run_round(
            &game, &display,
            "1\nx\n1\nz\n1\nb\n1\nd\n1\nf\n",
            buffer, sizeof(buffer)
        ),
        "Executar partida perdida"
    );
    check(
        game.state == PS_GAME_LOST,
        "Derrota corretamente registada"
    );
    check(
        strstr(buffer, "Todas as partes principais") != NULL,
        "Boneco completo na derrota"
    );
    check(
        strstr(buffer, "Erros restantes: 0") != NULL,
        "Apresentar ultimo erro"
    );
    check(
        strstr(buffer, "A palavra secreta era: casa") != NULL,
        "Revelar palavra no final"
    );
    init_game(&game, 5, 3, 0);
    check(
        run_round(
            &game, &display,
            "3\n0\ns\n",
            buffer, sizeof(buffer)
        ),
        "Pedir pista na partida integrada"
    );
    check(
        game.hints_used == 1 &&
        game.revealed_count > 0,
        "Pista atualiza estado do jogo"
    );
    check(
        strstr(buffer, "Pistas disponíveis: 2") != NULL,
        "Apresentacao atualiza pistas restantes"
    );
    init_game(&game, 2, 2, 1);
    check(
        run_round(
            &game, &display,
            "1\nx\n1\nz\n1\nb\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Executar treino integrado"
    );
    check(
        game.state == PS_GAME_WON &&
        game.errors == 3,
        "Treino continua apos limite normal"
    );
    check(
        strstr(buffer, "sem limite") != NULL,
        "Treino apresenta informacao correta"
    );
    check(
        strstr(buffer, "Erros restantes:") == NULL,
        "Treino nao apresenta limite"
    );
    init_game(&game, 5, 3, 0);
    check(
        run_round(
            &game, &display,
            "7\n",
            buffer, sizeof(buffer)
        ),
        "Tratar fim de entrada na configuracao"
    );
    check(
        game.state == PS_GAME_ABANDONED,
        "Fim de entrada abandona partida"
    );
    check(
        !ps_round_play_display(
            stdin, stdout, &game, NULL
        ),
        "Rejeitar configuracao nula"
    );
    printf("\n===== DEMONSTRACAO INTEGRADA =====\n");
    init_game(&game, 5, 3, 0);
    ps_display_init(&display);
    if (run_round(
            &game, &display,
            "1\nx\n1\nc\n3\n2\ncasa\n",
            buffer, sizeof(buffer))) {
        printf("%s", buffer);
    }
    printf("\n===== RESULTADOS ROUND DISPLAY =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}