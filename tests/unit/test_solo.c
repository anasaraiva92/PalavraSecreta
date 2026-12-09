#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "solo.h"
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
static FILE *make_input(const char *text)
{
    FILE *stream = tmpfile();
    if (!stream) exit(EXIT_FAILURE);
    fputs(text, stream);
    rewind(stream);
    return stream;
}
int main(int argc, char **argv)
{
    PsDictionary dictionary;
    PsDictionary empty;
    PsDictionaryReport report;
    PsSoloDifficulty config;
    PsSoloSession session = {0};
    ps_dictionary_init(&dictionary);
    ps_dictionary_init(&empty);
    if (argc != 2) {
        fprintf(stderr, "Caminho do dicionario necessario.\n");
        return EXIT_FAILURE;
    }
    srand(12345);
    check(
        ps_dictionary_load_file(
            &dictionary,
            argv[1],
            PS_CATEGORY_GENERAL,
            &report
        ),
        "Carregar dicionario ampliado"
    );
    check(dictionary.count == 1790,
          "Dicionario com 1790 palavras");
    check(ps_solo_difficulty(PS_UI_EASY, &config),
          "Configurar dificuldade facil");
    check(config.minimum == 4 && config.maximum == 6,
          "Comprimento facil");
    check(config.max_errors == 5 && config.max_hints == 3,
          "Erros e pistas no nivel facil");
    check(ps_solo_difficulty(PS_UI_MEDIUM, &config),
          "Configurar dificuldade media");
    check(config.minimum == 7 && config.maximum == 9,
          "Comprimento medio");
    check(config.max_errors == 6 && config.max_hints == 2,
          "Erros e pistas no nivel medio");
    check(ps_solo_difficulty(PS_UI_HARD, &config),
          "Configurar dificuldade dificil");
    check(config.minimum == 10 && config.maximum == 64,
          "Comprimento dificil");
    check(config.max_errors == 7 && config.max_hints == 1,
          "Erros e pistas no nivel dificil");
    check(!ps_solo_difficulty((PsUiDifficulty)99, &config),
          "Rejeitar dificuldade invalida");
    check(!ps_solo_difficulty(PS_UI_EASY, NULL),
          "Rejeitar configuracao nula");
    for (int c = 0; c < PS_CATEGORY_COUNT; c++) {
        for (int d = 1; d <= 3; d++) {
            char label[256];
            int valid = 1;
            ps_solo_difficulty(
                (PsUiDifficulty)d, &config
            );
            for (int i = 0; i < 20; i++) {
                if (!ps_solo_start(
                        &session,
                        &dictionary,
                        "Jogador Teste",
                        (PsCategory)c,
                        (PsUiDifficulty)d)) {
                    valid = 0;
                    break;
                }
                if (session.game.length < config.minimum ||
                    session.game.length > config.maximum ||
                    session.game.state != PS_GAME_PLAYING ||
                    session.game.max_errors != config.max_errors ||
                    session.game.max_hints != config.max_hints ||
                    session.game.training != 0 ||
                    session.category != (PsCategory)c ||
                    session.difficulty != (PsUiDifficulty)d ||
                    strcmp(session.player, "Jogador Teste") != 0) {
                    valid = 0;
                    break;
                }
            }
            snprintf(
                label,
                sizeof(label),
                "Categoria %d, dificuldade %d: 20 partidas",
                c,
                d
            );
            check(valid, label);
        }
    }
    check(!ps_solo_start(
              &session, &empty, "Jogador",
              PS_CATEGORY_ALL, PS_UI_EASY),
          "Rejeitar dicionario vazio");
    check(!ps_solo_start(
              &session, &dictionary, "123",
              PS_CATEGORY_ALL, PS_UI_EASY),
          "Rejeitar nome invalido");
    check(!ps_solo_start(
              &session, &dictionary, "Jogador",
              (PsCategory)99, PS_UI_EASY),
          "Rejeitar categoria invalida");
    check(!ps_solo_start(
              NULL, &dictionary, "Jogador",
              PS_CATEGORY_ALL, PS_UI_EASY),
          "Rejeitar sessao nula");
    check(!ps_solo_start(
              &session, NULL, "Jogador",
              PS_CATEGORY_ALL, PS_UI_EASY),
          "Rejeitar dicionario nulo");
    check(!ps_solo_start(
              &session, &dictionary, NULL,
              PS_CATEGORY_ALL, PS_UI_EASY),
          "Rejeitar nome nulo");
    FILE *output = tmpfile();
    if (!output) return EXIT_FAILURE;
    FILE *input = make_input("Jogador Teste\n5\n2\n");
    check(ps_solo_prepare(
              input, output, &dictionary, &session),
          "Preparar partida pelos menus");
    check(session.category == PS_CATEGORY_MUSIC,
          "Categoria musica selecionada");
    check(session.difficulty == PS_UI_MEDIUM,
          "Dificuldade media selecionada");
    check(strcmp(session.player, "Jogador Teste") == 0,
          "Nome completo preservado");
    check(session.game.length >= 7 &&
          session.game.length <= 9,
          "Palavra adequada ao nivel escolhido");
    fclose(input);
    input = make_input("Jogador\n13\n");
    check(!ps_solo_prepare(
              input, output, &dictionary, &session),
          "Cancelar na categoria");
    fclose(input);
    input = make_input("Jogador\n0\n0\n");
    check(!ps_solo_prepare(
              input, output, &dictionary, &session),
          "Cancelar na dificuldade");
    fclose(input);
    input = make_input("");
    check(!ps_solo_prepare(
              input, output, &dictionary, &session),
          "Tratar fim de entrada");
    fclose(input);
    input = make_input("Jogador\n99\n1\n9\n1\n");
    check(ps_solo_prepare(
              input, output, &dictionary, &session),
          "Recuperar de opcoes invalidas");
    check(session.category == PS_CATEGORY_ANIMALS &&
          session.difficulty == PS_UI_EASY,
          "Opcoes corrigidas corretamente");
    fclose(input);
    fclose(output);
    ps_dictionary_free(&dictionary);
    ps_dictionary_free(&empty);
    printf("\n===== RESULTADOS SOLO =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}