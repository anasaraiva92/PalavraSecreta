#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wordview.h"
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
static size_t occurrences(
    const char *text,
    const char *pattern
)
{
    size_t count = 0;
    size_t length = strlen(pattern);
    if (length == 0) {
        return 0;
    }
    while ((text = strstr(text, pattern)) != NULL) {
        count++;
        text += length;
    }
    return count;
}
static void init_game(
    PsGame *game,
    const char *word
)
{
    if (!ps_game_init(game, word, 5, 3, 0)) {
        fprintf(stderr, "Falha na inicializacao.\n");
        exit(EXIT_FAILURE);
    }
}
int main(void)
{
    PsGame game;
    char buffer[32768];
    srand(12345);
    init_game(&game, "coração");
    FILE *output = new_stream();
    ps_wordview_visual(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "[_] [_] [_] [_] [_] [_] [_]") != NULL,
        "Palavra inicialmente oculta"
    );
    check(
        occurrences(buffer, "[_]") == 7,
        "Sete espacos visuais"
    );
    check(
        strstr(buffer, "coração") == NULL,
        "Nao revelar segredo inicial"
    );
    check(
        strstr(buffer, "0 de 7") != NULL,
        "Contagem inicial de letras"
    );
    check(
        strchr(buffer, '\x1b') == NULL,
        "Representacao sem ANSI"
    );
    fclose(output);
    ps_game_guess_letter(&game, 'c');
    ps_game_guess_letter(&game, 'r');
    ps_game_guess_letter(&game, 0x00E3);
    output = new_stream();
    ps_wordview_visual(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "[c] [_] [r] [_] [_] [ã] [_]") != NULL,
        "Representacao visual parcialmente descoberta"
    );
    check(
        occurrences(buffer, "[_]") == 4,
        "Quatro letras ainda ocultas"
    );
    check(
        strstr(buffer, "[ã]") != NULL,
        "Letra portuguesa com til"
    );
    check(
        strstr(buffer, "3 de 7") != NULL,
        "Contagem de letras descobertas"
    );
    check(
        strstr(buffer, "[ç]") == NULL,
        "Cedilha ainda oculta"
    );
    fclose(output);
    output = new_stream();
    ps_wordview_accessible(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "A palavra tem 7 letras.") != NULL,
        "Comprimento acessivel"
    );
    check(
        strstr(buffer, "Posição 1: letra c.") != NULL,
        "Descricao da primeira letra"
    );
    check(
        strstr(buffer, "Posição 2: letra oculta.") != NULL,
        "Descricao de letra oculta"
    );
    check(
        strstr(buffer, "Posição 3: letra r.") != NULL,
        "Descricao da terceira letra"
    );
    check(
        strstr(buffer, "Posição 6: letra ã.") != NULL,
        "Descricao de letra acentuada"
    );
    check(
        occurrences(buffer, "letra oculta.") == 4,
        "Descricao de todas as letras ocultas"
    );
    check(
        strstr(buffer, "[_]") == NULL,
        "Modo acessivel sem simbolos visuais"
    );
    fclose(output);
    output = new_stream();
    ps_wordview_show(output, &game, 1, 0);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "[c]") != NULL,
        "Modo visual apresenta letras"
    );
    check(
        strstr(buffer, "Descrição da palavra") == NULL,
        "Modo visual sem descricao detalhada"
    );
    fclose(output);
    output = new_stream();
    ps_wordview_show(output, &game, 0, 1);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "Descrição da palavra") != NULL,
        "Modo acessivel apresenta descricao"
    );
    check(
        strstr(buffer, "[c]") == NULL,
        "Modo acessivel sem caixas visuais"
    );
    fclose(output);
    output = new_stream();
    ps_wordview_show(output, &game, 1, 1);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "[c]") != NULL &&
        strstr(buffer, "Descrição da palavra") != NULL,
        "Modo combinado apresenta ambas as componentes"
    );
    fclose(output);
    ps_game_guess_letter(&game, 'o');
    output = new_stream();
    ps_wordview_visual(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        occurrences(buffer, "[o]") == 2,
        "Revelar todas as ocorrencias da mesma letra"
    );
    fclose(output);
    ps_game_guess_letter(&game, 0x00E7);
    output = new_stream();
    ps_wordview_visual(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "[ç]") != NULL,
        "Representar cedilha descoberta"
    );
    fclose(output);
    ps_game_guess_word(&game, "coração");
    output = new_stream();
    ps_wordview_show(output, &game, 1, 1);
    capture(output, buffer, sizeof(buffer));
    check(
        game.state == PS_GAME_WON,
        "Palavra completamente descoberta"
    );
    check(
        strstr(buffer, "[c] [o] [r] [a] [ç] [ã] [o]") != NULL,
        "Representacao visual completa"
    );
    check(
        occurrences(buffer, "[_]") == 0,
        "Nenhum espaco oculto apos vitoria"
    );
    check(
        occurrences(buffer, "letra oculta.") == 0,
        "Nenhuma letra oculta na descricao final"
    );
    check(
        strstr(buffer, "7 de 7") != NULL,
        "Contagem final completa"
    );
    fclose(output);
    init_game(&game, "casa");
    ps_game_hint(&game);
    output = new_stream();
    ps_wordview_visual(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        game.revealed_count > 0,
        "Pista revela letras"
    );
    check(
        occurrences(buffer, "[_]") ==
        game.length - game.revealed_count,
        "Representacao acompanha a pista"
    );
    fclose(output);
    init_game(&game, "casa");
    ps_game_guess_letter(&game, 'x');
    output = new_stream();
    ps_wordview_visual(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        occurrences(buffer, "[_]") == 4,
        "Erro nao revela letras"
    );
    check(
        strstr(buffer, "[x]") == NULL,
        "Letra incorreta nao aparece na palavra"
    );
    fclose(output);
    char long_word[65];
    memset(long_word, 'a', 64);
    long_word[64] = '\0';
    init_game(&game, long_word);
    output = new_stream();
    ps_wordview_visual(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        occurrences(buffer, "[_]") == 64,
        "Suportar palavras de 64 letras"
    );
    check(
        strstr(buffer, "0 de 64") != NULL,
        "Contagem de palavra longa"
    );
    check(
        occurrences(buffer, "\n") == 9,
        "Quebra visual de linha a cada 12 letras"
    );
    fclose(output);
    output = new_stream();
    ps_wordview_accessible(output, &game);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "Posição 64: letra oculta.") != NULL,
        "Descricao acessivel da posicao 64"
    );
    check(
        occurrences(buffer, "letra oculta.") == 64,
        "Descrever todas as 64 posicoes"
    );
    fclose(output);
    output = new_stream();
    ps_wordview_show(output, NULL, 1, 1);
    capture(output, buffer, sizeof(buffer));
    check(
        strlen(buffer) == 0,
        "Tratar jogo nulo"
    );
    fclose(output);
    output = new_stream();
    ps_wordview_show(output, &game, 0, 0);
    capture(output, buffer, sizeof(buffer));
    check(
        strlen(buffer) == 0,
        "Respeitar componentes desativadas"
    );
    fclose(output);
    ps_wordview_show(NULL, &game, 1, 1);
    check(1, "Tratar saida nula sem falha");
    printf("\n===== DEMONSTRACAO VISUAL E ACESSIVEL =====\n");
    init_game(&game, "coração");
    printf("\n--- Palavra inicialmente oculta ---\n");
    ps_wordview_show(stdout, &game, 1, 1);
    ps_game_guess_letter(&game, 'c');
    ps_game_guess_letter(&game, 'r');
    ps_game_guess_letter(&game, 0x00E3);
    printf("\n--- Palavra parcialmente descoberta ---\n");
    ps_wordview_show(stdout, &game, 1, 1);
    ps_game_guess_word(&game, "coração");
    printf("\n--- Palavra completamente descoberta ---\n");
    ps_wordview_show(stdout, &game, 1, 1);
    printf("\n===== RESULTADOS WORDVIEW =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}