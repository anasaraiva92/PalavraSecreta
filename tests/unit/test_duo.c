#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "duo.h"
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
static int simulate(
    PsDuoSession *session,
    const char *commands,
    int round,
    char *buffer,
    size_t capacity
)
{
    FILE *input = new_stream();
    FILE *output = new_stream();
    fputs(commands, input);
    rewind(input);
    int result;
    if (round) {
        result = ps_duo_prepare_round(
            input, output, session
        );
    } else {
        result = ps_duo_prepare(
            input, output, session
        );
    }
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
    PsDuoSession session = {0};
    char buffer[32768];
    check(
        ps_duo_names_valid("Ana", "Rita"),
        "Aceitar nomes diferentes"
    );
    check(
        ps_duo_names_valid("João", "Inês"),
        "Aceitar nomes portugueses"
    );
    check(
        !ps_duo_names_valid("Ana", "Ana"),
        "Rejeitar nomes iguais"
    );
    check(
        !ps_duo_names_valid("Ana", "ANA"),
        "Rejeitar nomes iguais em maiusculas"
    );
    check(
        !ps_duo_names_valid("JOÃO", "João"),
        "Comparar nomes Unicode"
    );
    check(
        !ps_duo_names_valid("Ana", "123"),
        "Rejeitar nome numerico"
    );
    check(
        !ps_duo_names_valid("", "Rita"),
        "Rejeitar nome vazio"
    );
    check(
        !ps_duo_names_valid(NULL, "Rita"),
        "Rejeitar primeiro nome nulo"
    );
    check(
        !ps_duo_names_valid("Ana", NULL),
        "Rejeitar segundo nome nulo"
    );
    char long_name[200];
    memset(long_name, 'a', 199);
    long_name[199] = '\0';
    check(
        !ps_duo_names_valid(long_name, "Rita"),
        "Rejeitar nome excessivamente longo"
    );
    check(
        ps_duo_init(
            &session, "Ana", "Rita", PS_UI_EASY
        ),
        "Inicializar dois jogadores"
    );
    check(
        session.configured,
        "Sessao configurada"
    );
    check(
        !session.round_ready,
        "Partida ainda nao preparada"
    );
    check(
        strcmp(session.players[0], "Ana") == 0,
        "Guardar primeiro jogador"
    );
    check(
        strcmp(session.players[1], "Rita") == 0,
        "Guardar segundo jogador"
    );
    check(
        session.chooser == 0,
        "Primeiro jogador escolhe"
    );
    check(
        session.guesser == 1,
        "Segundo jogador adivinha"
    );
    check(
        strcmp(ps_duo_chooser(&session), "Ana") == 0,
        "Consultar jogador que escolhe"
    );
    check(
        strcmp(ps_duo_guesser(&session), "Rita") == 0,
        "Consultar jogador que adivinha"
    );
    check(
        session.rounds_completed == 0,
        "Contagem inicial de partidas"
    );
    check(
        session.victories[0] == 0 &&
        session.victories[1] == 0,
        "Vitorias inicialmente a zero"
    );
    check(
        !ps_duo_init(
            &session, "Ana", "ANA", PS_UI_EASY
        ),
        "Inicializacao rejeita nomes iguais"
    );
    check(
        !ps_duo_init(
            &session, "Ana", "Rita",
            (PsUiDifficulty)99
        ),
        "Rejeitar dificuldade invalida"
    );
    check(
        session.difficulty == PS_UI_EASY,
        "Preservar configuracao valida"
    );
    check(
        !ps_duo_init(
            NULL, "Ana", "Rita", PS_UI_EASY
        ),
        "Rejeitar sessao nula"
    );
    check(
        ps_duo_chooser(NULL) == NULL,
        "Consultar primeiro jogador nulo"
    );
    check(
        ps_duo_guesser(NULL) == NULL,
        "Consultar segundo jogador nulo"
    );
    check(
        !ps_duo_start_round(&session, "sol"),
        "Rejeitar palavra demasiado curta"
    );
    check(
        !ps_duo_start_round(&session, "1234"),
        "Rejeitar palavra invalida"
    );
    check(
        !session.round_ready,
        "Entrada invalida nao prepara partida"
    );
    check(
        ps_duo_start_round(&session, "casa"),
        "Preparar partida facil"
    );
    check(
        session.round_ready,
        "Partida preparada"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Motor do jogo inicializado"
    );
    check(
        session.game.length == 4,
        "Comprimento correto"
    );
    check(
        session.game.max_errors == 5,
        "Cinco erros na dificuldade facil"
    );
    check(
        session.game.max_hints == 3,
        "Tres pistas na dificuldade facil"
    );
    check(
        !session.game.training,
        "Partida competitiva"
    );
    check(
        session.game.revealed_count == 0,
        "Palavra inicialmente oculta"
    );
    check(
        !ps_duo_start_round(&session, "mesa"),
        "Impedir substituicao de partida preparada"
    );
    check(
        ps_duo_init(
            &session, "Ana", "Rita", PS_UI_MEDIUM
        ),
        "Inicializar dificuldade media"
    );
    check(
        ps_duo_start_round(&session, "coração"),
        "Preparar palavra portuguesa"
    );
    check(
        session.game.length == 7,
        "Comprimento Unicode correto"
    );
    check(
        session.game.max_errors == 6 &&
        session.game.max_hints == 2,
        "Configuracao da dificuldade media"
    );
    check(
        ps_duo_init(
            &session, "Ana", "Rita", PS_UI_HARD
        ),
        "Inicializar dificuldade dificil"
    );
    check(
        ps_duo_start_round(&session, "computador"),
        "Preparar partida dificil"
    );
    check(
        session.game.max_errors == 7 &&
        session.game.max_hints == 1,
        "Configuracao da dificuldade dificil"
    );
    check(
        simulate(
            &session,
            "Ana\nRita\n2\n",
            0, buffer, sizeof(buffer)
        ),
        "Preparar jogadores pelo menu"
    );
    check(
        session.difficulty == PS_UI_MEDIUM,
        "Selecionar dificuldade pelo menu"
    );
    check(
        strstr(buffer, "Jogadores preparados.") != NULL,
        "Confirmar preparacao"
    );
    check(
        strstr(buffer, "Quem escolhe a palavra: Ana.") != NULL,
        "Informar quem escolhe"
    );
    check(
        strstr(buffer, "Quem tenta descobrir: Rita.") != NULL,
        "Informar quem adivinha"
    );
    check(
        simulate(
            &session,
            "Ana\nANA\nRita\n1\n",
            0, buffer, sizeof(buffer)
        ),
        "Recuperar de nomes iguais"
    );
    check(
        strstr(buffer, "nomes diferentes") != NULL,
        "Informar erro de nomes iguais"
    );
    check(
        simulate(
            &session,
            "Ana\nRita\n99\n2\n",
            0, buffer, sizeof(buffer)
        ),
        "Recuperar de dificuldade invalida"
    );
    check(
        !simulate(
            &session,
            "Ana\nRita\n0\n",
            0, buffer, sizeof(buffer)
        ),
        "Cancelar preparacao"
    );
    check(
        session.difficulty == PS_UI_MEDIUM,
        "Cancelamento preserva sessao anterior"
    );
    check(
        !simulate(
            &session,
            "",
            0, buffer, sizeof(buffer)
        ),
        "Tratar fim de entrada"
    );
    check(
        simulate(
            &session,
            "CORAÇÃO\n",
            1, buffer, sizeof(buffer)
        ),
        "Preparar palavra secreta privada"
    );
    check(
        session.round_ready,
        "Partida privada pronta"
    );
    check(
        strstr(buffer, "CORAÇÃO") == NULL &&
        strstr(buffer, "coração") == NULL,
        "Nao revelar palavra secreta"
    );
    check(
        strstr(buffer, "É a vez de Rita jogar.") != NULL,
        "Entregar partida ao segundo jogador"
    );
    check(
        strstr(buffer, "Comprimento da palavra: 7 letras.") != NULL,
        "Informar comprimento sem revelar segredo"
    );
    check(
        strstr(buffer, "Erros permitidos: 6.") != NULL,
        "Informar erros permitidos"
    );
    check(
        strstr(buffer, "Pistas disponíveis: 2.") != NULL,
        "Informar pistas disponiveis"
    );
    check(
        !simulate(
            &session,
            "palavra\n",
            1, buffer, sizeof(buffer)
        ),
        "Impedir nova palavra durante partida preparada"
    );
    check(
        ps_duo_init(
            &session, "Ana", "Rita", PS_UI_EASY
        ),
        "Preparar nova sessao"
    );
    check(
        simulate(
            &session,
            "1234\nsol\ncasa\n",
            1, buffer, sizeof(buffer)
        ),
        "Recuperar de palavras invalidas"
    );
    check(
        strstr(buffer, "casa") == NULL &&
        strstr(buffer, "1234") == NULL,
        "Proteger entradas secretas"
    );
    check(
        ps_duo_init(
            &session, "Ana", "Rita", PS_UI_EASY
        ),
        "Preparar sessao para cancelamento"
    );
    check(
        !simulate(
            &session,
            "",
            1, buffer, sizeof(buffer)
        ),
        "Cancelar introducao privada"
    );
    check(
        !session.round_ready,
        "Cancelamento nao inicia partida"
    );
    PsDuoSession empty = {0};
    check(
        !ps_duo_start_round(&empty, "casa"),
        "Rejeitar sessao nao configurada"
    );
    check(
        !ps_duo_start_round(NULL, "casa"),
        "Rejeitar sessao nula na partida"
    );
    check(
        !ps_duo_start_round(&session, NULL),
        "Rejeitar segredo nulo"
    );
    check(
        !ps_duo_prepare(NULL, stdout, &session),
        "Rejeitar entrada nula"
    );
    check(
        !ps_duo_prepare(stdin, NULL, &session),
        "Rejeitar saida nula"
    );
    check(
        !ps_duo_prepare(stdin, stdout, NULL),
        "Rejeitar destino nulo"
    );
    printf(
        "\n===== DEMONSTRACAO DOS DOIS JOGADORES =====\n"
    );
    if (simulate(
            &session,
            "Ana\nRita\n2\n",
            0, buffer, sizeof(buffer))) {
        printf("%s", buffer);
    }
    if (simulate(
            &session,
            "coração\n",
            1, buffer, sizeof(buffer))) {
        printf("%s", buffer);
    }
    printf("\n===== RESULTADOS DUO =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}