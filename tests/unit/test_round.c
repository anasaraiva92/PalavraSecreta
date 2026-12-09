#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "round.h"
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
    if (!stream) {
        exit(EXIT_FAILURE);
    }
    return stream;
}
static FILE *make_input(const char *text)
{
    FILE *stream = new_stream();
    fputs(text, stream);
    rewind(stream);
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
static int run_round(
    PsGame *game,
    const char *commands,
    char *buffer,
    size_t capacity
)
{
    FILE *input = make_input(commands);
    FILE *output = new_stream();
    int result = ps_round_play(
        input, output, game
    );
    capture(output, buffer, capacity);
    fclose(input);
    fclose(output);
    return result;
}
static void init_game(
    PsGame *game,
    const char *word,
    unsigned int errors,
    unsigned int hints,
    int training
)
{
    if (!ps_game_init(
            game, word, errors, hints, training)) {
        fprintf(stderr, "Falha ao inicializar partida de teste.\n");
        exit(EXIT_FAILURE);
    }
}
int main(void)
{
    PsGame game;
    char buffer[65536];
    srand(12345);
    FILE *output = new_stream();
    ps_round_menu(output);
    capture(output, buffer, sizeof(buffer));
    check(strstr(buffer, "1. Tentar uma letra") != NULL,
          "Menu tentar letra");
    check(strstr(buffer, "2. Tentar a palavra completa") != NULL,
          "Menu palavra completa");
    check(strstr(buffer, "3. Pedir uma pista") != NULL,
          "Menu pistas");
    check(strstr(buffer, "4. Consultar o estado") != NULL,
          "Menu estado");
    check(strstr(buffer, "5. Consultar as letras tentadas") != NULL,
          "Menu letras tentadas");
    check(strstr(buffer, "6. Consultar as instru") != NULL,
          "Menu instrucoes");
    check(strstr(buffer, "0. Abandonar a partida") != NULL,
          "Menu abandono");
    check(strchr(buffer, '\x1b') == NULL,
          "Menu sem codigos ANSI");
    fclose(output);
    init_game(&game, "coração", 5, 3, 0);
    output = new_stream();
    ps_round_status(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(strstr(buffer, "7 letras") != NULL,
          "Comprimento Unicode correto");
    check(strstr(buffer, "Posição 1: letra oculta.") != NULL,
          "Descricao textual da posicao");
    check(strstr(buffer, "Posição 7: letra oculta.") != NULL,
          "Descricao da ultima posicao");
    check(strstr(buffer, "coração") == NULL,
          "Nao revelar palavra secreta");
    check(strstr(buffer, "Erros restantes: 5") != NULL,
          "Erros restantes apresentados");
    check(strstr(buffer, "Pistas disponíveis: 3") != NULL,
          "Pistas disponiveis apresentadas");
    fclose(output);
    init_game(&game, "casa", 5, 3, 0);
    check(run_round(
              &game,
              "1\nc\n1\na\n1\ns\n",
              buffer,
              sizeof(buffer)),
          "Executar partida por letras");
    check(game.state == PS_GAME_WON,
          "Vitoria por letras");
    check(strstr(buffer, "Vitória!") != NULL,
          "Mensagem de vitoria");
    check(strstr(buffer, "A palavra secreta era: casa") != NULL,
          "Revelar palavra no final");
    check(game.errors == 0,
          "Vitoria sem erros");
    init_game(&game, "coração", 5, 3, 0);
    check(run_round(
              &game,
              "2\ncoração\n",
              buffer,
              sizeof(buffer)),
          "Executar tentativa de palavra completa");
    check(game.state == PS_GAME_WON,
          "Vitoria por palavra completa");
    check(strstr(buffer, "coração") != NULL,
          "Palavra final com acentos");
    init_game(&game, "casa", 2, 0, 0);
    check(run_round(
              &game,
              "1\nx\n1\nz\n",
              buffer,
              sizeof(buffer)),
          "Executar partida com erros");
    check(game.state == PS_GAME_LOST,
          "Derrota por limite de erros");
    check(strstr(buffer, "Derrota.") != NULL,
          "Mensagem de derrota");
    check(game.errors == 2,
          "Contagem final de erros");
    init_game(&game, "casa", 5, 2, 0);
    check(run_round(
              &game,
              "1\nc\n1\nc\n5\n0\ns\n",
              buffer,
              sizeof(buffer)),
          "Executar tentativa repetida");
    check(game.guess_count == 1,
          "Letra repetida nao duplicada");
    check(game.errors == 0,
          "Letra repetida nao gera erro");
    check(strstr(buffer, "Já tentaste essa letra.") != NULL,
          "Mensagem de letra repetida");
    check(strstr(buffer, "Letra 1: c.") != NULL,
          "Consulta de letras tentadas");
    check(game.state == PS_GAME_ABANDONED,
          "Abandono confirmado");
    init_game(&game, "casa", 5, 1, 0);
    check(run_round(
              &game,
              "3\n3\n0\ns\n",
              buffer,
              sizeof(buffer)),
          "Executar pedidos de pista");
    check(game.hints_used == 1,
          "Limite de pistas respeitado");
    check(game.revealed_count > 0,
          "Pista revela letras");
    check(strstr(buffer, "Pista utilizada com sucesso.") != NULL,
          "Mensagem de pista utilizada");
    check(strstr(buffer, "Não tens mais pistas") != NULL,
          "Mensagem de pistas esgotadas");
    init_game(&game, "casa", 5, 2, 0);
    check(run_round(
              &game,
              "0\nn\n4\n5\n6\n2\ncasa\n",
              buffer,
              sizeof(buffer)),
          "Cancelar abandono e continuar");
    check(game.state == PS_GAME_WON,
          "Vitoria apos cancelar abandono");
    check(strstr(buffer, "Abandono cancelado.") != NULL,
          "Mensagem de cancelamento");
    check(strstr(buffer, "Ainda não tentaste nenhuma letra.") != NULL,
          "Consulta sem letras tentadas");
    check(strstr(buffer, "Instruções da partida") != NULL,
          "Consulta de instrucoes");
    check(game.attempts == 1,
          "Consultas nao gastam tentativas");
    init_game(&game, "casa", 5, 2, 0);
    check(run_round(
              &game,
              "99\n1\n123\n1\nab\n2\ncasa\n",
              buffer,
              sizeof(buffer)),
          "Recuperar de entradas invalidas");
    check(game.state == PS_GAME_WON,
          "Vitoria apos entradas invalidas");
    check(game.errors == 0,
          "Entradas invalidas nao gastam erros");
    check(strstr(buffer, "Opção inválida") != NULL,
          "Mensagem de opcao invalida");
    check(strstr(buffer, "Entrada inválida.") != NULL,
          "Mensagem de letra invalida");
    init_game(&game, "casa", 5, 2, 0);
    check(run_round(
              &game, "", buffer, sizeof(buffer)),
          "Tratar fim de entrada");
    check(game.state == PS_GAME_ABANDONED,
          "Fim de entrada abandona partida");
    init_game(&game, "casa", 5, 2, 0);
    check(run_round(
              &game,
              "1\n",
              buffer,
              sizeof(buffer)),
          "Tratar fim de entrada durante letra");
    check(game.state == PS_GAME_ABANDONED,
          "Abandono durante introducao de letra");
    init_game(&game, "casa", 5, 2, 0);
    check(run_round(
              &game,
              "0\n",
              buffer,
              sizeof(buffer)),
          "Tratar fim de entrada na confirmacao");
    check(game.state == PS_GAME_ABANDONED,
          "Abandono apos fim de entrada");
    init_game(&game, "casa", 2, 2, 1);
    check(run_round(
              &game,
              "1\nx\n1\nz\n1\nb\n2\ncasa\n",
              buffer,
              sizeof(buffer)),
          "Executar partida de treino");
    check(game.state == PS_GAME_WON,
          "Treino permite ultrapassar limite de erros");
    check(strstr(buffer, "sem limite de erros") != NULL,
          "Informacao acessivel do modo de treino");
    check(strchr(buffer, '\x1b') == NULL,
          "Partida sem codigos ANSI");
    FILE *input = make_input("");
    output = new_stream();
    check(!ps_round_play(NULL, output, &game),
          "Rejeitar entrada nula");
    check(!ps_round_play(input, NULL, &game),
          "Rejeitar saida nula");
    check(!ps_round_play(input, output, NULL),
          "Rejeitar jogo nulo");
    check(!ps_round_play(input, output, &game),
          "Rejeitar partida ja terminada");
    fclose(input);
    fclose(output);
    printf("\n===== RESULTADOS ROUND =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}