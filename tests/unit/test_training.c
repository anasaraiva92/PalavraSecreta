#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "training.h"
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
static int prepare(
    const PsDictionary *dictionary,
    PsSoloSession *session,
    const char *commands,
    char *buffer,
    size_t capacity
)
{
    FILE *input = new_stream();
    FILE *output = new_stream();
    fputs(commands, input);
    rewind(input);
    int result = ps_training_prepare(
        input, output, dictionary, session
    );
    capture(output, buffer, capacity);
    fclose(input);
    fclose(output);
    return result;
}
static int play(
    PsSoloSession *session,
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
    int result = ps_training_play(
        input, output, session, display
    );
    capture(output, buffer, capacity);
    fclose(input);
    fclose(output);
    return result;
}
static void fixed_session(
    PsSoloSession *session,
    int training
)
{
    *session = (PsSoloSession){0};
    strcpy(session->player, "Jogador Teste");
    session->category = PS_CATEGORY_GENERAL;
    session->difficulty = PS_UI_EASY;
    if (!ps_game_init(
            &session->game,
            "casa",
            5,
            4,
            training)) {
        exit(EXIT_FAILURE);
    }
}
int main(int argc, char **argv)
{
    PsDictionary dictionary;
    PsDictionary empty;
    PsDictionaryReport report = {0};
    PsSoloSession session;
    PsDisplay display;
    char buffer[65536];
    srand(12345);
    if (argc != 2) {
        fprintf(stderr, "Indicar dicionario.\n");
        return EXIT_FAILURE;
    }
    ps_dictionary_init(&dictionary);
    ps_dictionary_init(&empty);
    int loaded = ps_dictionary_load_file(
        &dictionary,
        argv[1],
        PS_CATEGORY_GENERAL,
        &report
    );
    check(loaded, "Carregar dicionario ampliado");
    if (!loaded) {
        ps_dictionary_free(&dictionary);
        ps_dictionary_free(&empty);
        return EXIT_FAILURE;
    }
    check(
        dictionary.count == 1790,
        "Dicionario com 1790 palavras"
    );
    for (int category = PS_CATEGORY_ALL;
         category < PS_CATEGORY_COUNT;
         category++) {
        for (int difficulty = PS_UI_EASY;
             difficulty <= PS_UI_HARD;
             difficulty++) {
            int valid = 1;
            PsSoloDifficulty config;
            if (!ps_solo_difficulty(
                    (PsUiDifficulty)difficulty,
                    &config)) {
                valid = 0;
            } else {
                for (int i = 0; i < 20; i++) {
                    if (!ps_training_start(
                            &session,
                            &dictionary,
                            "Jogador Teste",
                            (PsCategory)category,
                            (PsUiDifficulty)difficulty)) {
                        valid = 0;
                        break;
                    }
                    if (!session.game.training ||
                        session.game.state != PS_GAME_PLAYING ||
                        session.game.length < config.minimum ||
                        session.game.length > config.maximum ||
                        session.game.max_hints != session.game.length ||
                        session.game.errors != 0 ||
                        session.game.hints_used != 0 ||
                        session.category != (PsCategory)category ||
                        session.difficulty != (PsUiDifficulty)difficulty ||
                        strcmp(session.player, "Jogador Teste") != 0) {
                        valid = 0;
                        break;
                    }
                }
            }
            char label[160];
            snprintf(
                label,
                sizeof(label),
                "Treino: %s, dificuldade %d, 20 inicializacoes",
                ps_category_name((PsCategory)category),
                difficulty
            );
            check(valid, label);
        }
    }
    check(
        !ps_training_start(
            &session, &empty, "Jogador",
            PS_CATEGORY_ALL, PS_UI_EASY
        ),
        "Rejeitar dicionario vazio"
    );
    check(
        !ps_training_start(
            &session, &dictionary, "123",
            PS_CATEGORY_ALL, PS_UI_EASY
        ),
        "Rejeitar nome invalido"
    );
    check(
        !ps_training_start(
            &session, &dictionary, "Jogador",
            PS_CATEGORY_COUNT, PS_UI_EASY
        ),
        "Rejeitar categoria invalida"
    );
    check(
        !ps_training_start(
            &session, &dictionary, "Jogador",
            PS_CATEGORY_ALL, (PsUiDifficulty)99
        ),
        "Rejeitar dificuldade invalida"
    );
    check(
        !ps_training_start(
            NULL, &dictionary, "Jogador",
            PS_CATEGORY_ALL, PS_UI_EASY
        ),
        "Rejeitar sessao nula"
    );
    check(
        !ps_training_start(
            &session, NULL, "Jogador",
            PS_CATEGORY_ALL, PS_UI_EASY
        ),
        "Rejeitar dicionario nulo"
    );
    check(
        !ps_training_start(
            &session, &dictionary, NULL,
            PS_CATEGORY_ALL, PS_UI_EASY
        ),
        "Rejeitar nome nulo"
    );
    check(
        prepare(
            &dictionary, &session,
            "Jogador Teste\n5\n2\n",
            buffer, sizeof(buffer)
        ),
        "Preparar treino pelo menu"
    );
    check(
        session.game.training == 1,
        "Modo de treino ativo"
    );
    check(
        session.category == PS_CATEGORY_MUSIC,
        "Categoria musical selecionada"
    );
    check(
        session.difficulty == PS_UI_MEDIUM,
        "Dificuldade media selecionada"
    );
    check(
        strstr(buffer, "Erros: sem limite.") != NULL,
        "Informacao de erros ilimitados"
    );
    check(
        strstr(buffer, "Treino preparado.") != NULL,
        "Confirmacao da preparacao"
    );
    check(
        strstr(buffer, "pontuação competitiva") != NULL,
        "Informacao sobre pontuacao"
    );
    check(
        !prepare(
            &dictionary, &session,
            "Jogador\n13\n",
            buffer, sizeof(buffer)
        ),
        "Cancelar na categoria"
    );
    check(
        !prepare(
            &dictionary, &session,
            "Jogador\n0\n0\n",
            buffer, sizeof(buffer)
        ),
        "Cancelar na dificuldade"
    );
    check(
        !prepare(
            &dictionary, &session,
            "",
            buffer, sizeof(buffer)
        ),
        "Tratar fim de entrada"
    );
    check(
        prepare(
            &dictionary, &session,
            "Jogador\n99\n1\n9\n1\n",
            buffer, sizeof(buffer)
        ),
        "Recuperar de opcoes invalidas"
    );
    ps_display_init(&display);
    fixed_session(&session, 1);
    check(
        play(
            &session, &display,
            "1\nx\n1\nz\n1\nb\n1\nd\n1\nf\n1\ng\n1\nh\n1\nj\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Executar treino com oito erros"
    );
    check(
        session.game.state == PS_GAME_WON,
        "Vitoria apos ultrapassar limite normal"
    );
    check(
        session.game.errors == 8,
        "Registar oito erros"
    );
    check(
        strstr(buffer, "8 erros, sem limite") != NULL,
        "Apresentar erros sem limite"
    );
    check(
        strstr(buffer, "(x_x)") != NULL,
        "Boneco completo durante treino"
    );
    check(
        strstr(buffer, "Erros restantes:") == NULL,
        "Nao apresentar limite de erros"
    );
    check(
        strstr(buffer, "Treino terminado.") != NULL,
        "Resumo final do treino"
    );
    fixed_session(&session, 1);
    check(
        play(
            &session, &display,
            "3\n3\n3\n3\n",
            buffer, sizeof(buffer)
        ),
        "Executar treino utilizando pistas"
    );
    check(
        session.game.state == PS_GAME_WON,
        "Descobrir palavra atraves de pistas"
    );
    check(
        session.game.hints_used <= 4,
        "Pistas dentro do comprimento da palavra"
    );
    check(
        session.game.revealed_count == 4,
        "Todas as letras descobertas"
    );
    fixed_session(&session, 1);
    ps_display_set_mode(
        &display, PS_DISPLAY_VISUAL
    );
    check(
        play(
            &session, &display,
            "1\nx\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Treino no modo visual"
    );
    check(
        strstr(buffer, "+-------+") != NULL &&
        strstr(buffer, "Descrição do boneco") == NULL,
        "Treino visual apresenta apenas desenho"
    );
    fixed_session(&session, 1);
    ps_display_set_mode(
        &display, PS_DISPLAY_ACCESSIBLE
    );
    check(
        play(
            &session, &display,
            "1\nx\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Treino no modo acessivel"
    );
    check(
        strstr(buffer, "+-------+") == NULL &&
        strstr(buffer, "Cabeça desenhada.") != NULL,
        "Treino acessivel apresenta descricao"
    );
    fixed_session(&session, 1);
    ps_display_set_mode(
        &display, PS_DISPLAY_COMBINED
    );
    check(
        play(
            &session, &display,
            "1\nx\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Treino no modo combinado"
    );
    check(
        strstr(buffer, "+-------+") != NULL &&
        strstr(buffer, "Cabeça desenhada.") != NULL,
        "Treino combinado apresenta ambas as componentes"
    );
    fixed_session(&session, 1);
    check(
        play(
            &session, &display,
            "7\n2\n2\ncasa\n",
            buffer, sizeof(buffer)
        ),
        "Alterar apresentacao durante treino"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Preservar modo escolhido"
    );
    fixed_session(&session, 1);
    check(
        play(
            &session, &display,
            "0\ns\n",
            buffer, sizeof(buffer)
        ),
        "Abandonar treino"
    );
    check(
        session.game.state == PS_GAME_ABANDONED,
        "Estado de abandono correto"
    );
    fixed_session(&session, 1);
    check(
        play(
            &session, &display,
            "",
            buffer, sizeof(buffer)
        ),
        "Tratar fim de entrada durante treino"
    );
    check(
        session.game.state == PS_GAME_ABANDONED,
        "Fim de entrada termina treino"
    );
    fixed_session(&session, 0);
    check(
        !ps_training_play(
            stdin, stdout, &session, &display
        ),
        "Rejeitar partida competitiva"
    );
    fixed_session(&session, 1);
    check(
        !ps_training_play(
            NULL, stdout, &session, &display
        ),
        "Rejeitar entrada nula"
    );
    check(
        !ps_training_play(
            stdin, NULL, &session, &display
        ),
        "Rejeitar saida nula"
    );
    check(
        !ps_training_play(
            stdin, stdout, NULL, &display
        ),
        "Rejeitar sessao nula durante jogo"
    );
    check(
        !ps_training_play(
            stdin, stdout, &session, NULL
        ),
        "Rejeitar apresentacao nula"
    );
    printf("\n===== DEMONSTRACAO DO TREINO =====\n");
    fixed_session(&session, 1);
    ps_display_init(&display);
    if (play(
            &session, &display,
            "1\nx\n1\nz\n3\n2\ncasa\n",
            buffer, sizeof(buffer))) {
        printf("%s", buffer);
    }
    ps_dictionary_free(&dictionary);
    ps_dictionary_free(&empty);
    printf("\n===== RESULTADOS TRAINING =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}