#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hangman.h"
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
static int parts(const PsHangman *state)
{
    return state->head +
           state->torso +
           state->left_arm +
           state->right_arm +
           state->left_leg +
           state->right_leg +
           state->face;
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
int main(void)
{
    PsHangman state;
    char buffer[8192];
    check(ps_hangman_state(0, 5, &state),
          "Inicializar boneco");
    check(parts(&state) == 0,
          "Boneco inicialmente vazio");
    for (unsigned int limit = 5;
         limit <= 7;
         limit++) {
        int previous = -1;
        for (unsigned int error = 0;
             error <= limit;
             error++) {
            char label[128];
            int valid = ps_hangman_state(
                error, limit, &state
            );
            int expected = (int)error;
            if (limit == 5 && error == 5) {
                expected = 6;
            }
            snprintf(
                label,
                sizeof(label),
                "Limite %u, erros %u: partes corretas",
                limit,
                error
            );
            check(
                valid && parts(&state) == expected,
                label
            );
            snprintf(
                label,
                sizeof(label),
                "Limite %u, erros %u: evolucao progressiva",
                limit,
                error
            );
            check(parts(&state) > previous, label);
            previous = parts(&state);
        }
    }
    ps_hangman_state(1, 7, &state);
    check(state.head && !state.torso,
          "Primeiro erro desenha cabeca");
    ps_hangman_state(2, 7, &state);
    check(state.head && state.torso,
          "Segundo erro desenha tronco");
    ps_hangman_state(3, 7, &state);
    check(state.left_arm && !state.right_arm,
          "Terceiro erro desenha braco esquerdo");
    ps_hangman_state(4, 7, &state);
    check(state.left_arm && state.right_arm,
          "Quarto erro desenha braco direito");
    ps_hangman_state(5, 7, &state);
    check(state.left_leg && !state.right_leg,
          "Quinto erro desenha perna esquerda");
    ps_hangman_state(6, 7, &state);
    check(state.left_leg && state.right_leg,
          "Sexto erro desenha perna direita");
    ps_hangman_state(7, 7, &state);
    check(state.face,
          "Setimo erro desenha rosto");
    ps_hangman_state(5, 5, &state);
    check(state.left_leg && state.right_leg,
          "Nivel facil termina com ambas as pernas");
    ps_hangman_state(99, 7, &state);
    check(parts(&state) == 7,
          "Limitar evolucao ao boneco completo");
    check(!ps_hangman_state(0, 0, &state),
          "Rejeitar limite zero");
    check(!ps_hangman_state(0, 5, NULL),
          "Rejeitar estado nulo");
    ps_hangman_state(7, 7, &state);
    FILE *output = new_stream();
    ps_hangman_draw(output, &state);
    capture(output, buffer, sizeof(buffer));
    check(strstr(buffer, "+-------+") != NULL,
          "Desenho da estrutura da forca");
    check(strstr(buffer, "(x_x)") != NULL,
          "Desenho do rosto");
    check(strstr(buffer, "/|\\") != NULL,
          "Desenho dos bracos e tronco");
    check(strstr(buffer, "/ \\") != NULL,
          "Desenho das pernas");
    check(strchr(buffer, '\x1b') == NULL,
          "Desenho sem dependencia de ANSI");
    fclose(output);
    output = new_stream();
    ps_hangman_describe(output, &state);
    capture(output, buffer, sizeof(buffer));
    check(strstr(buffer, "Cabeça desenhada.") != NULL,
          "Descricao da cabeca");
    check(strstr(buffer, "Tronco desenhado.") != NULL,
          "Descricao do tronco");
    check(strstr(buffer, "Braço esquerdo") != NULL,
          "Descricao do braco esquerdo");
    check(strstr(buffer, "Braço direito") != NULL,
          "Descricao do braco direito");
    check(strstr(buffer, "Perna esquerda") != NULL,
          "Descricao da perna esquerda");
    check(strstr(buffer, "Perna direita") != NULL,
          "Descricao da perna direita");
    check(strstr(buffer, "Rosto desenhado.") != NULL,
          "Descricao do rosto");
    fclose(output);
    output = new_stream();
    ps_hangman_show(output, 0, 5, 0, 0, 1);
    capture(output, buffer, sizeof(buffer));
    check(strstr(buffer, "nenhuma parte do corpo") != NULL,
          "Descricao acessivel do boneco vazio");
    check(strstr(buffer, "+-------+") == NULL,
          "Modo acessivel sem desenho");
    check(strstr(buffer, "Erros restantes: 5") != NULL,
          "Erros restantes no modo acessivel");
    fclose(output);
    output = new_stream();
    ps_hangman_show(output, 3, 6, 0, 1, 0);
    capture(output, buffer, sizeof(buffer));
    check(strstr(buffer, "+-------+") != NULL,
          "Modo visual apresenta desenho");
    check(strstr(buffer, "Descrição do boneco") == NULL,
          "Modo visual sem descricao detalhada");
    fclose(output);
    output = new_stream();
    ps_hangman_show(output, 4, 7, 0, 1, 1);
    capture(output, buffer, sizeof(buffer));
    check(strstr(buffer, "+-------+") != NULL &&
          strstr(buffer, "Descrição do boneco") != NULL,
          "Modo combinado apresenta ambas as componentes");
    fclose(output);
    output = new_stream();
    ps_hangman_show(output, 15, 5, 1, 1, 1);
    capture(output, buffer, sizeof(buffer));
    check(strstr(buffer, "15 erros, sem limite") != NULL,
          "Treino sem limite de erros");
    check(strstr(buffer, "(x_x)") != NULL,
          "Treino preserva boneco completo");
    check(strstr(buffer, "Erros restantes:") == NULL,
          "Treino nao apresenta limite de erros");
    fclose(output);
    printf("\n===== DEMONSTRACAO VISUAL =====\n");
    for (unsigned int limit = 5;
         limit <= 7;
         limit++) {
        printf("\nNivel com %u erros permitidos\n", limit);
        for (unsigned int error = 0;
             error <= limit;
             error++) {
            printf("\n--- Fase %u ---\n", error);
            ps_hangman_show(
                stdout, error, limit, 0, 1, 1
            );
        }
    }
    printf("\n===== RESULTADOS HANGMAN =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}