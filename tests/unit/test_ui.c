
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui.h"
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
    if (!stream) {
        fprintf(stderr, "Erro ao criar ficheiro temporario.\n");
        exit(EXIT_FAILURE);
    }
    fputs(text, stream);
    rewind(stream);
    return stream;
}
static void read_output(
    FILE *stream,
    char *buffer,
    size_t capacity
)
{
    fflush(stream);
    rewind(stream);
    size_t n = fread(buffer, 1, capacity - 1, stream);
    buffer[n] = '\0';
}
int main(void)
{
    char buffer[8192];
    char name[128];
    int option = -1;
    FILE *output = tmpfile();
    if (!output) return EXIT_FAILURE;
    ps_ui_main_menu(output);
    read_output(output, buffer, sizeof(buffer));
    check(strstr(buffer, "Palavra Secreta") != NULL,
          "Titulo do jogo");
    check(strstr(buffer, "1. Jogar individualmente") != NULL,
          "Menu individual");
    check(strstr(buffer, "2. Jogar com dois jogadores") != NULL,
          "Menu dois jogadores");
    check(strstr(buffer, "3. Modo de treino") != NULL,
          "Menu treino");
    check(strstr(buffer, "4. Consultar classificações") != NULL,
          "Menu pontuacoes");
    check(strstr(buffer, "5. Consultar hist") != NULL,
          "Menu historico");
    check(strstr(buffer, "6. Ajuda e instruções") != NULL,
          "Menu instrucoes");
    check(strstr(buffer, "0. Sair da aplicação") != NULL,
          "Menu sair");
    check(strstr(buffer, "7. Configurar apresentação") != NULL, "Menu apresentação");
    check(strstr(buffer, "8. Recuperar resultado pendente") != NULL, "Menu recuperação");
    check(PS_UI_END == -1 && PS_UI_BACK == 0 && PS_UI_SOLO == 1 &&
          PS_UI_TWO_PLAYERS == 2 && PS_UI_TRAINING == 3 && PS_UI_SCORES == 4 &&
          PS_UI_HISTORY == 5 && PS_UI_HELP == 6, "Enumeração anterior preservada");
    check(PS_UI_DISPLAY == 7 && PS_UI_RETRY == 8, "Novas constantes");
    check(strchr(buffer, '\x1b') == NULL,
          "Menu sem codigos ANSI");
    fclose(output);
    output = tmpfile();
    if (!output) return EXIT_FAILURE;
    ps_ui_category_menu(output);
    read_output(output, buffer, sizeof(buffer));
    check(strstr(buffer, "0. Todas as categorias") != NULL,
          "Todas as categorias");
    for (int i = 1; i < PS_CATEGORY_COUNT; i++) {
        char expected[256];
        snprintf(
            expected,
            sizeof(expected),
            "%d. %s",
            i,
            ps_category_name((PsCategory)i)
        );
        check(strstr(buffer, expected) != NULL,
              expected);
    }
    fclose(output);
    output = tmpfile();
    if (!output) return EXIT_FAILURE;
    ps_ui_difficulty_menu(output);
    read_output(output, buffer, sizeof(buffer));
    check(strstr(buffer, "4 a 6 letras") != NULL,
          "Dificuldade facil");
    check(strstr(buffer, "7 a 9 letras") != NULL,
          "Dificuldade media");
    check(strstr(buffer, "10 a 64 letras") != NULL,
          "Dificuldade dificil");
    check(strstr(buffer, "0. Voltar") != NULL,
          "Voltar da dificuldade");
    fclose(output);
    output = tmpfile();
    if (!output) return EXIT_FAILURE;
    ps_ui_help(output);
    read_output(output, buffer, sizeof(buffer));
    check(strstr(buffer, "Enter") != NULL,
          "Instrucoes de teclado");
    check(strstr(buffer, "rato") != NULL,
          "Instrucoes sem rato");
    fclose(output);
    output = tmpfile();
    if (!output) return EXIT_FAILURE;
    FILE *input = make_input("2\n");
    check(ps_ui_read_option(input, output, 0, 6, &option),
          "Ler opcao valida");
    check(option == 2,
          "Valor da opcao");
    fclose(input);
    input = make_input("abc\n99\n3\n");
    check(ps_ui_read_option(input, output, 0, 6, &option),
          "Recuperar de opcoes invalidas");
    check(option == 3,
          "Opcao correta apos erros");
    fclose(input);
    input = make_input("");
    check(!ps_ui_read_option(input, output, 0, 6, &option),
          "Fim de entrada no menu");
    fclose(input);
    input = make_input("0\n");
    check(ps_ui_read_option(input, output, 0, 6, &option),
          "Opcao zero permitida");
    check(option == 0,
          "Valor da opcao zero");
    fclose(input);
    input = make_input("Jogador\n");
    check(ps_ui_read_name(input, output, name, sizeof(name)),
          "Ler nome valido");
    check(strcmp(name, "Jogador") == 0,
          "Nome preservado");
    fclose(input);
    input = make_input("\nJogador\n");
    check(ps_ui_read_name(input, output, name, sizeof(name)),
          "Recuperar de nome vazio");
    check(strcmp(name, "Jogador") == 0,
          "Nome correto apos erro");
    fclose(input);
    input = make_input("");
    check(!ps_ui_read_name(input, output, name, sizeof(name)),
          "Fim de entrada no nome");
    fclose(input);
    check(!ps_ui_read_option(NULL, output, 0, 6, &option),
          "Protecao contra entrada nula");
    check(!ps_ui_read_name(NULL, output, name, sizeof(name)),
          "Protecao do nome contra entrada nula");
    fclose(output);
    output = tmpfile();
    if (!output) return EXIT_FAILURE;
    input = make_input("7\n8\n9\n-1\n0\n");
    check(ps_ui_read_option(input, output, 0, 8, &option) && option == 7, "Aceitar opção 7");
    check(ps_ui_read_option(input, output, 0, 8, &option) && option == 8, "Aceitar opção 8");
    check(ps_ui_read_option(input, output, 0, 8, &option) && option == 0, "Rejeitar 9 e -1");
    check(!ps_ui_read_option(input, output, 0, 8, &option), "EOF no intervalo completo");
    read_output(output, buffer, sizeof(buffer));
    check(strstr(buffer, "Opção inválida. Introduz um número entre 0 e 8.") != NULL, "Diagnóstico do intervalo");
    fclose(input);
    fclose(output);
    printf("\n===== RESULTADOS UI =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}