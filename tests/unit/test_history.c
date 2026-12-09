#include "history.h"
#include "unicode.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed = 0;
static unsigned int failed = 0;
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
static int prepare(
    PsSoloSession *session,
    int training
)
{
    memset(session, 0, sizeof(*session));
    strcpy(session->player, "João");
    session->category = PS_CATEGORY_MUSIC;
    session->difficulty = PS_UI_EASY;
    return ps_game_init(
        &session->game,
        "casa",
        5,
        training ? 4 : 3,
        training
    );
}
int main(void)
{
    PsHistory history;
    PsHistoryEntry entry = {0};
    PsHistoryEntry original = {0};
    PsHistoryEntry altered;
    PsSoloSession session;
    PsGame game;
    char date[32];
    char small[5];
    time_t now = time(NULL);
    size_t i;
    int growth_ok = 1;
    ps_history_init(&history);
    check(ps_history_count(&history) == 0,
          "Historico inicialmente vazio");
    check(history.entries == NULL,
          "Memoria inicialmente vazia");
    check(history.capacity == 0,
          "Capacidade inicial zero");
    check(ps_history_at(&history, 0) == NULL,
          "Consultar historico vazio");
    check(ps_history_count(NULL) == 0,
          "Contagem de historico nulo");
    check(ps_history_at(NULL, 0) == NULL,
          "Consulta de historico nulo");
    check(ps_history_timestamp(now, date, sizeof(date)),
          "Gerar data e hora");
    check(strlen(date) == 19,
          "Comprimento da data");
    check(!ps_history_timestamp(now, small, sizeof(small)),
          "Rejeitar buffer de data pequeno");
    check(small[0] == '\0',
          "Limpar buffer insuficiente");
    check(!ps_history_timestamp(now, NULL, 0),
          "Rejeitar buffer de data nulo");
    check(strcmp(ps_history_mode_name(PS_HISTORY_SOLO),
                 "Individual") == 0,
          "Nome da modalidade individual");
    check(strcmp(ps_history_mode_name(PS_HISTORY_DUO),
                 "Dois jogadores") == 0,
          "Nome da modalidade dupla");
    check(strcmp(ps_history_mode_name(PS_HISTORY_TRAINING),
                 "Treino") == 0,
          "Nome da modalidade treino");
    check(strcmp(ps_history_result_name(PS_GAME_WON),
                 "Vitória") == 0,
          "Resultado de vitoria");
    check(strcmp(ps_history_result_name(PS_GAME_LOST),
                 "Derrota") == 0,
          "Resultado de derrota");
    check(strcmp(ps_history_result_name(PS_GAME_ABANDONED),
                 "Abandono") == 0,
          "Resultado de abandono");
    check(prepare(&session, 0),
          "Preparar partida individual");
    check(!ps_history_from_solo(&entry, &session, now, 0),
          "Rejeitar partida ainda em curso");
    ps_game_guess_letter(&session.game, 'z');
    ps_game_hint(&session.game);
    ps_game_guess_word(&session.game, "casa");
    check(session.game.state == PS_GAME_WON,
          "Concluir partida com vitoria");
    check(ps_history_from_solo(&entry, &session, now, 10),
          "Construir registo individual");
    original = entry;
    check(ps_history_validate(&entry),
          "Validar registo individual");
    check(entry.mode == PS_HISTORY_SOLO,
          "Modalidade individual preservada");
    check(strcmp(entry.player, "João") == 0,
          "Nome Unicode preservado");
    check(ps_utf8_validate(entry.player),
          "Nome com UTF-8 valido");
    check(entry.opponent[0] == '\0',
          "Individual sem adversario");
    check(strcmp(entry.winner, "João") == 0,
          "Vencedor individual correto");
    check(strcmp(entry.secret, "casa") == 0,
          "Palavra secreta preservada");
    check(entry.category == PS_CATEGORY_MUSIC,
          "Categoria preservada");
    check(entry.difficulty == PS_UI_EASY,
          "Dificuldade preservada");
    check(entry.result == PS_GAME_WON,
          "Resultado preservado");
    check(entry.errors == 1,
          "Erros preservados");
    check(entry.attempts == 2,
          "Tentativas preservadas");
    check(entry.word_attempts == 1,
          "Tentativas completas preservadas");
    check(entry.hints == 1,
          "Pistas preservadas");
    check(entry.points == 10,
          "Pontos preservados");
    check(ps_history_add(&history, &entry),
          "Adicionar primeiro registo");
    check(ps_history_count(&history) == 1,
          "Contagem apos primeiro registo");
    check(ps_history_at(&history, 0) != NULL,
          "Consultar primeiro registo");
    check(ps_history_at(&history, 1) == NULL,
          "Rejeitar indice inexistente");
    check(!ps_history_add(NULL, &entry),
          "Rejeitar historico nulo");
    check(!ps_history_add(&history, NULL),
          "Rejeitar registo nulo");
    check(!ps_history_validate(NULL),
          "Validar registo nulo");
    altered = original;
    altered.mode = (PsHistoryMode)99;
    check(!ps_history_validate(&altered),
          "Rejeitar modalidade invalida");
    altered = original;
    altered.result = PS_GAME_PLAYING;
    check(!ps_history_validate(&altered),
          "Rejeitar resultado em curso");
    altered = original;
    altered.category = PS_CATEGORY_COUNT;
    check(!ps_history_validate(&altered),
          "Rejeitar categoria invalida");
    altered = original;
    altered.difficulty = (PsUiDifficulty)99;
    check(!ps_history_validate(&altered),
          "Rejeitar dificuldade invalida");
    altered = original;
    strcpy(altered.player, "123");
    check(!ps_history_validate(&altered),
          "Rejeitar nome invalido");
    altered = original;
    strcpy(altered.secret, "1234");
    check(!ps_history_validate(&altered),
          "Rejeitar palavra invalida");
    altered = original;
    strcpy(altered.timestamp, "2026-02-30 10:00:00");
    check(!ps_history_validate(&altered),
          "Rejeitar data inexistente");
    altered = original;
    strcpy(altered.timestamp, "2024-02-29 10:00:00");
    check(ps_history_validate(&altered),
          "Aceitar data de ano bissexto");
    altered = original;
    strcpy(altered.timestamp, "2026-11-28 25:00:00");
    check(!ps_history_validate(&altered),
          "Rejeitar hora invalida");
    altered = original;
    altered.points = 20;
    check(!ps_history_validate(&altered),
          "Rejeitar pontuacao invalida");
    altered = original;
    altered.points = 0;
    check(ps_history_validate(&altered),
          "Aceitar vitoria sem pontos gravados");
    altered = original;
    altered.word_attempts = altered.attempts + 1;
    check(!ps_history_validate(&altered),
          "Rejeitar tentativas inconsistentes");
    altered = original;
    altered.hints = 4;
    check(!ps_history_validate(&altered),
          "Rejeitar excesso de pistas");
    altered = original;
    strcpy(altered.winner, "Rita");
    check(!ps_history_validate(&altered),
          "Rejeitar vencedor incorreto");
    altered = original;
    strcpy(altered.opponent, "Rita");
    check(!ps_history_validate(&altered),
          "Rejeitar adversario no individual");
    altered = original;
    memset(altered.player, 'a', sizeof(altered.player));
    check(!ps_history_validate(&altered),
          "Rejeitar nome sem terminador");
    check(!ps_history_add(&history, &altered),
          "Rejeitar adicao de registo invalido");
    check(ps_history_count(&history) == 1,
          "Registo invalido preserva contagem");
    check(prepare(&session, 0),
          "Preparar derrota individual");
    for (i = 0; i < 5; ++i) {
        ps_game_guess_word(&session.game, "mesa");
    }
    check(session.game.state == PS_GAME_LOST,
          "Concluir derrota individual");
    check(ps_history_from_solo(&entry, &session, now, 0),
          "Registar derrota individual");
    check(entry.winner[0] == '\0',
          "Derrota individual sem vencedor");
    check(!ps_history_from_solo(&entry, &session, now, 10),
          "Rejeitar pontos por derrota individual");
    check(ps_history_add(&history, &entry),
          "Adicionar derrota individual");
    check(prepare(&session, 0),
          "Preparar abandono individual");
    ps_game_abandon(&session.game);
    check(ps_history_from_solo(&entry, &session, now, 0),
          "Registar abandono individual");
    check(entry.result == PS_GAME_ABANDONED,
          "Estado de abandono preservado");
    check(!ps_history_from_solo(&entry, &session, now, 10),
          "Rejeitar pontos por abandono");
    check(ps_history_add(&history, &entry),
          "Adicionar abandono individual");
    check(prepare(&session, 1),
          "Preparar modo de treino");
    for (i = 0; i < 8; ++i) {
        ps_game_guess_word(&session.game, "mesa");
    }
    ps_game_guess_word(&session.game, "casa");
    check(ps_history_from_solo(&entry, &session, now, 0),
          "Registar vitoria no treino");
    check(entry.mode == PS_HISTORY_TRAINING,
          "Modalidade treino preservada");
    check(entry.errors == 8,
          "Treino preserva erros acima do limite");
    check(entry.points == 0,
          "Treino sem pontuacao");
    check(!ps_history_from_solo(&entry, &session, now, 10),
          "Rejeitar pontos no treino");
    check(ps_history_add(&history, &entry),
          "Adicionar registo de treino");
    check(ps_game_init(&game, "mesa", 5, 3, 0),
          "Preparar partida dupla");
    ps_game_guess_word(&game, "mesa");
    check(ps_history_from_duo(
              &entry, &game,
              "Rita", "Ana",
              PS_UI_EASY, now, 10),
          "Registar vitoria do jogador que adivinha");
    check(entry.mode == PS_HISTORY_DUO,
          "Modalidade dupla preservada");
    check(strcmp(entry.player, "Rita") == 0,
          "Jogador que adivinha preservado");
    check(strcmp(entry.opponent, "Ana") == 0,
          "Jogador que escolhe preservado");
    check(strcmp(entry.winner, "Rita") == 0,
          "Vencedor que adivinha correto");
    check(entry.category == PS_CATEGORY_ALL,
          "Dupla sem categoria especifica");
    check(ps_history_add(&history, &entry),
          "Adicionar vitoria dupla");
    check(ps_game_init(&game, "mesa", 5, 3, 0),
          "Preparar derrota na modalidade dupla");
    for (i = 0; i < 5; ++i) {
        ps_game_guess_word(&game, "casa");
    }
    check(ps_history_from_duo(
              &entry, &game,
              "Rita", "Ana",
              PS_UI_EASY, now, 10),
          "Registar vitoria do jogador que escolhe");
    check(strcmp(entry.winner, "Ana") == 0,
          "Vencedor que escolhe correto");
    check(entry.result == PS_GAME_LOST,
          "Resultado do jogador que adivinha");
    check(ps_history_add(&history, &entry),
          "Adicionar derrota dupla");
    check(!ps_history_from_duo(
              &entry, &game,
              "Ana", "ANA",
              PS_UI_EASY, now, 10),
          "Rejeitar jogadores iguais");
    check(ps_game_init(&game, "mesa", 5, 3, 0),
          "Preparar abandono na modalidade dupla");
    ps_game_abandon(&game);
    check(ps_history_from_duo(
              &entry, &game,
              "Rita", "Ana",
              PS_UI_EASY, now, 0),
          "Registar abandono duplo");
    check(entry.winner[0] == '\0',
          "Abandono duplo sem vencedor");
    check(ps_history_add(&history, &entry),
          "Adicionar abandono duplo");
    check(ps_history_count(&history) == 7,
          "Sete partidas de modalidades diferentes");
    check(strcmp(ps_history_at(&history, 0)->player,
                 "João") == 0,
          "Preservar primeiro registo");
    check(ps_history_at(&history, 6)->result ==
          PS_GAME_ABANDONED,
          "Preservar ordem dos registos");
    for (i = 0; i < 1000; ++i) {
        if (!ps_history_add(&history, &original)) {
            growth_ok = 0;
            break;
        }
    }
    check(growth_ok,
          "Crescimento dinamico com mil registos");
    check(ps_history_count(&history) == 1007,
          "Contagem apos crescimento");
    check(history.capacity >= history.count,
          "Capacidade suficiente");
    check(strcmp(ps_history_at(&history, 1006)->secret,
                 "casa") == 0,
          "Ultimo registo preservado");
    printf("\n===== DEMONSTRACAO DO HISTORICO =====\n");
    for (i = 0; i < 7; ++i) {
        const PsHistoryEntry *record =
            ps_history_at(&history, i);
        printf("\nRegisto %zu\n", i + 1);
        printf("Data: %s\n", record->timestamp);
        printf("Modalidade: %s\n",
               ps_history_mode_name(record->mode));
        printf("Jogador: %s\n", record->player);
        printf("Adversário: %s\n",
               record->opponent[0]
                   ? record->opponent : "Não aplicável");
        printf("Palavra: %s\n", record->secret);
        printf("Resultado: %s\n",
               ps_history_result_name(record->result));
        printf("Vencedor: %s\n",
               record->winner[0]
                   ? record->winner : "Nenhum");
        printf("Erros: %u\n", record->errors);
        printf("Tentativas: %u\n", record->attempts);
        printf("Pistas: %u\n", record->hints);
        printf("Pontos: %lu\n", record->points);
    }
    ps_history_free(&history);
    check(history.entries == NULL,
          "Libertar memoria do historico");
    check(history.count == 0,
          "Limpar contagem");
    check(history.capacity == 0,
          "Limpar capacidade");
    ps_history_free(&history);
    check(history.entries == NULL,
          "Libertacao repetida segura");
    check(ps_history_add(&history, &original),
          "Reutilizar historico libertado");
    check(ps_history_count(&history) == 1,
          "Contagem apos reutilizacao");
    ps_history_free(&history);
    printf("\n===== RESULTADOS HISTORY =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}