#include "game.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
static int total = 0;
static int passed = 0;
#define CHECK(name, condition) do { \
    total++; \
    if (condition) { \
        passed++; \
        printf("PASS: %s\n", name); \
    } else { \
        printf("FAIL: %s\n", name); \
    } \
} while (0)
int main(void) {
    PsGame game = {0};
    char output[1024];
    CHECK("Inicializar partida",
        ps_game_init(&game, "casa", 5, 2, 0));
    CHECK("Comprimento inicial",
        game.length == 4);
    CHECK("Estado inicial",
        game.state == PS_GAME_PLAYING);
    CHECK("Erros iniciais",
        game.errors == 0);
    CHECK("Tentativas iniciais",
        game.attempts == 0);
    CHECK("Pistas iniciais",
        ps_game_hints_remaining(&game) == 2);
    CHECK("Erros restantes iniciais",
        ps_game_errors_remaining(&game) == 5);
    CHECK("Palavra inicialmente oculta",
        ps_game_mask(&game, output,
            sizeof(output)) &&
        strcmp(output, "_ _ _ _") == 0);
    CHECK("Descricao textual inicial",
        ps_game_description(&game, output,
            sizeof(output)) &&
        strcmp(output,
            "Palavra com 4 letras: oculta, oculta, oculta, oculta")
            == 0);
    CHECK("Nao revelar segredo durante partida",
        !ps_game_secret(&game, output,
            sizeof(output)));
    CHECK("Letra correta",
        ps_game_guess_letter(&game, 'c')
            == PS_MOVE_CORRECT);
    CHECK("Revelar primeira letra",
        game.revealed_count == 1);
    CHECK("Registar tentativa correta",
        game.attempts == 1);
    CHECK("Consultar letra tentada",
        ps_game_has_guessed(&game, 'c'));
    CHECK("Consultar letra maiuscula",
        ps_game_has_guessed(&game, 'C'));
    CHECK("Letra ainda nao tentada",
        !ps_game_has_guessed(&game, 'z'));
    CHECK("Letra repetida",
        ps_game_guess_letter(&game, 'c')
            == PS_MOVE_REPEATED);
    CHECK("Repeticao nao conta tentativa",
        game.attempts == 1);
    CHECK("Repeticao nao conta erro",
        game.errors == 0);
    CHECK("Letra maiuscula correta",
        ps_game_guess_letter(&game, 'A')
            == PS_MOVE_CORRECT);
    CHECK("Revelar todas as ocorrencias",
        game.revealed_count == 3);
    CHECK("Mascara parcialmente revelada",
        ps_game_mask(&game, output,
            sizeof(output)) &&
        strcmp(output, "c a _ a") == 0);
    CHECK("Descricao parcialmente revelada",
        ps_game_description(&game, output,
            sizeof(output)) &&
        strcmp(output,
            "Palavra com 4 letras: c, a, oculta, a")
            == 0);
    CHECK("Letra errada",
        ps_game_guess_letter(&game, 'z')
            == PS_MOVE_WRONG);
    CHECK("Contabilizar erro",
        game.errors == 1);
    CHECK("Atualizar erros restantes",
        ps_game_errors_remaining(&game) == 4);
    CHECK("Repetir letra errada",
        ps_game_guess_letter(&game, 'z')
            == PS_MOVE_REPEATED);
    CHECK("Erro repetido sem penalizacao",
        game.errors == 1);
    CHECK("Rejeitar numero",
        ps_game_guess_letter(&game, '1')
            == PS_MOVE_INVALID);
    CHECK("Rejeitar simbolo",
        ps_game_guess_letter(&game, '!')
            == PS_MOVE_INVALID);
    CHECK("Vitoria por letra",
        ps_game_guess_letter(&game, 's')
            == PS_MOVE_WON);
    CHECK("Estado de vitoria",
        game.state == PS_GAME_WON);
    CHECK("Todas as letras reveladas",
        game.revealed_count == game.length);
    CHECK("Mascara final",
        ps_game_mask(&game, output,
            sizeof(output)) &&
        strcmp(output, "c a s a") == 0);
    CHECK("Consultar palavra apos vitoria",
        ps_game_secret(&game, output,
            sizeof(output)) &&
        strcmp(output, "casa") == 0);
    CHECK("Bloquear jogada apos vitoria",
        ps_game_guess_letter(&game, 'b')
            == PS_MOVE_FINISHED);
    CHECK("Bloquear pista apos vitoria",
        ps_game_hint(&game)
            == PS_MOVE_FINISHED);
    CHECK("Bloquear abandono apos vitoria",
        !ps_game_abandon(&game));
    CHECK("Inicializar teste de derrota",
        ps_game_init(&game, "casa", 2, 1, 0));
    CHECK("Primeiro erro",
        ps_game_guess_letter(&game, 'b')
            == PS_MOVE_WRONG);
    CHECK("Ultimo erro",
        ps_game_guess_letter(&game, 'd')
            == PS_MOVE_LOST);
    CHECK("Estado de derrota",
        game.state == PS_GAME_LOST);
    CHECK("Sem erros restantes",
        ps_game_errors_remaining(&game) == 0);
    CHECK("Revelar segredo apos derrota",
        ps_game_secret(&game, output,
            sizeof(output)) &&
        strcmp(output, "casa") == 0);
    CHECK("Bloquear palavra apos derrota",
        ps_game_guess_word(&game, "casa")
            == PS_MOVE_FINISHED);
    CHECK("Inicializar tentativa completa",
        ps_game_init(&game, "coração", 5, 2, 0));
    CHECK("Palavra completa incorreta",
        ps_game_guess_word(&game, "coracao")
            == PS_MOVE_WRONG);
    CHECK("Contabilizar tentativa completa",
        game.word_attempts == 1);
    CHECK("Penalizar palavra incorreta",
        game.errors == 1);
    CHECK("Rejeitar palavra invalida",
        ps_game_guess_word(&game, "123")
            == PS_MOVE_INVALID);
    CHECK("Entrada invalida sem penalizacao",
        game.errors == 1 &&
        game.word_attempts == 1);
    CHECK("Vitoria com palavra completa",
        ps_game_guess_word(&game, "CORAÇÃO")
            == PS_MOVE_WON);
    CHECK("Duas tentativas completas",
        game.word_attempts == 2);
    CHECK("Inicializar teste de pistas",
        ps_game_init(&game, "banana", 5, 2, 0));
    CHECK("Utilizar primeira pista",
        ps_game_hint(&game) == PS_MOVE_HINT);
    CHECK("Primeira pista revela b",
        game.revealed[0] == 1);
    CHECK("Pista contabilizada",
        game.hints_used == 1);
    CHECK("Pista nao conta erro",
        game.errors == 0);
    CHECK("Pista nao conta tentativa",
        game.attempts == 0);
    CHECK("Utilizar segunda pista",
        ps_game_hint(&game) == PS_MOVE_HINT);
    CHECK("Pista revela letras repetidas",
        game.revealed_count == 4);
    CHECK("Sem pistas restantes",
        ps_game_hints_remaining(&game) == 0);
    CHECK("Rejeitar pista adicional",
        ps_game_hint(&game) == PS_MOVE_NO_HINTS);
    CHECK("Letra revelada por pista repetida",
        ps_game_guess_letter(&game, 'a')
            == PS_MOVE_REPEATED);
    CHECK("Vitoria depois das pistas",
        ps_game_guess_letter(&game, 'n')
            == PS_MOVE_WON);
    CHECK("Inicializar vitoria por pista",
        ps_game_init(&game, "aa", 5, 1, 0));
    CHECK("Pista pode concluir partida",
        ps_game_hint(&game) == PS_MOVE_WON);
    CHECK("Inicializar sem pistas",
        ps_game_init(&game, "casa", 5, 0, 0));
    CHECK("Pistas desativadas",
        ps_game_hint(&game) == PS_MOVE_NO_HINTS);
    CHECK("Inicializar treino",
        ps_game_init(&game, "casa", 1, 2, 1));
    CHECK("Treino sem limite de erros",
        ps_game_errors_remaining(&game)
            == UINT_MAX);
    CHECK("Primeiro erro no treino",
        ps_game_guess_letter(&game, 'b')
            == PS_MOVE_WRONG);
    CHECK("Segundo erro no treino",
        ps_game_guess_letter(&game, 'd')
            == PS_MOVE_WRONG);
    CHECK("Treino permanece ativo",
        game.state == PS_GAME_PLAYING);
    CHECK("Treino contabiliza erros",
        game.errors == 2);
    CHECK("Vitoria no treino",
        ps_game_guess_word(&game, "casa")
            == PS_MOVE_WON);
    CHECK("Inicializar teste de abandono",
        ps_game_init(&game, "casa", 5, 2, 0));
    CHECK("Abandonar partida",
        ps_game_abandon(&game));
    CHECK("Estado de abandono",
        game.state == PS_GAME_ABANDONED);
    CHECK("Bloquear novo abandono",
        !ps_game_abandon(&game));
    CHECK("Bloquear jogada apos abandono",
        ps_game_guess_letter(&game, 'a')
            == PS_MOVE_FINISHED);
    CHECK("Inicializar palavra acentuada",
        ps_game_init(&game, "AÇÃO", 5, 2, 0));
    CHECK("Comprimento Unicode",
        game.length == 4);
    CHECK("Acento distinto de letra simples",
        ps_game_guess_letter(&game, 'o')
            == PS_MOVE_CORRECT &&
        game.revealed_count == 1);
    CHECK("Revelar cedilha maiuscula",
        ps_game_guess_letter(&game, 0xC7)
            == PS_MOVE_CORRECT);
    CHECK("Revelar letra com til",
        ps_game_guess_letter(&game, 0xE3)
            == PS_MOVE_CORRECT);
    CHECK("Vitoria com palavra acentuada",
        ps_game_guess_letter(&game, 'a')
            == PS_MOVE_WON);
    CHECK("Mascara Unicode final",
        ps_game_mask(&game, output,
            sizeof(output)) &&
        strcmp(output, "a ç ã o") == 0);
    CHECK("Segredo Unicode normalizado",
        ps_game_secret(&game, output,
            sizeof(output)) &&
        strcmp(output, "ação") == 0);
    CHECK("Rejeitar buffer pequeno",
        !ps_game_mask(&game, output, 2));
    CHECK("Limpar buffer apos falha",
        output[0] == '\0');
    CHECK("Rejeitar descricao sem espaco",
        !ps_game_description(&game, output, 5));
    CHECK("Rejeitar segredo sem espaco",
        !ps_game_secret(&game, output, 2));
    CHECK("Rejeitar buffer nulo",
        !ps_game_mask(&game, NULL, 0));
    CHECK("Rejeitar palavra vazia",
        !ps_game_init(&game, "", 5, 2, 0));
    CHECK("Rejeitar palavra curta",
        !ps_game_init(&game, "a", 5, 2, 0));
    CHECK("Rejeitar palavra com numeros",
        !ps_game_init(&game, "casa1", 5, 2, 0));
    CHECK("Rejeitar palavra com espacos",
        !ps_game_init(&game, "boa tarde", 5, 2, 0));
    CHECK("Rejeitar palavra nula",
        !ps_game_init(&game, NULL, 5, 2, 0));
    CHECK("Rejeitar jogo nulo",
        !ps_game_init(NULL, "casa", 5, 2, 0));
    CHECK("Rejeitar zero erros permitidos",
        !ps_game_init(&game, "casa", 0, 2, 0));
    CHECK("Rejeitar excesso de erros",
        !ps_game_init(&game, "casa", 101, 2, 0));
    CHECK("Rejeitar excesso de pistas",
        !ps_game_init(&game, "casa", 5, 65, 0));
    CHECK("Inicializacao invalida preserva estado",
        game.state == PS_GAME_WON);
    CHECK("Rejeitar jogada com jogo nulo",
        ps_game_guess_letter(NULL, 'a')
            == PS_MOVE_INVALID);
    CHECK("Rejeitar pista com jogo nulo",
        ps_game_hint(NULL)
            == PS_MOVE_INVALID);
    char long_word[66];
    memset(long_word, 'a', 65);
    long_word[65] = '\0';
    CHECK("Rejeitar palavra com 65 letras",
        !ps_game_init(&game, long_word, 5, 2, 0));
    long_word[64] = '\0';
    CHECK("Aceitar palavra com 64 letras",
        ps_game_init(&game, long_word, 5, 2, 0));
    CHECK("Revelar 64 ocorrencias",
        ps_game_guess_letter(&game, 'a')
            == PS_MOVE_WON &&
        game.revealed_count == 64);
    CHECK("Reinicializar partida",
        ps_game_init(&game, "porto", 5, 2, 0));
    CHECK("Reinicializacao limpa contadores",
        game.attempts == 0 &&
        game.errors == 0 &&
        game.hints_used == 0 &&
        game.guess_count == 0 &&
        game.revealed_count == 0);
    printf("\nTOTAL: %d\n", total);
    printf("PASSARAM: %d\n", passed);
    printf("FALHARAM: %d\n", total - passed);
    return total == passed ? 0 : 1;
}