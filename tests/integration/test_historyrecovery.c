#include "historyrecovery.h"
#include "historymigration.h"
#include "matchid.h"
#include <stdio.h>
#include <string.h>
#define TEST_FILE "recuperacao.txt"
#define TEMP_FILE "recuperacao.txt.tmp"
#define BAD_FILE "recuperacao_invalida.txt"
#define OLD_FILE "recuperacao_antiga.txt"
#define SCORE_FILE "pontuacoes_protegidas.txt"
#define ID1 "52cbaff7-2a7d-4bb8-92e7-a87ec32f0307"
#define ID2 "84f1025c-bd67-4ac5-81fa-4514df5ece5c"
#define ID3 "de6c6572-ae3b-41ca-8c03-b3f27689281e"
#define ID4 "eaafec63-f31d-46ca-b753-fd54b06ebbd8"
#define ID1_UPPER \
    "52CBAFF7-2A7D-4BB8-92E7-A87EC32F0307"
static unsigned int passed = 0;
static unsigned int failed = 0;
static void check(int condition, const char *name)
{
    if (condition) {
        ++passed;
        printf("PASS: %s\n", name);
    } else {
        ++failed;
        printf("FAIL: %s\n", name);
    }
}
static PsHistoryEntry example(const char *id)
{
    PsHistoryEntry entry = {0};
    strcpy(entry.timestamp, "2026-11-28 11:10:00");
    strcpy(entry.player, "João");
    strcpy(entry.winner, "João");
    strcpy(entry.secret, "maçã");
    if (id) {
        strcpy(entry.match_id, id);
    }
    entry.mode = PS_HISTORY_SOLO;
    entry.category = PS_CATEGORY_FOOD;
    entry.difficulty = PS_UI_EASY;
    entry.result = PS_GAME_WON;
    entry.errors = 1;
    entry.attempts = 2;
    entry.word_attempts = 1;
    entry.hints = 1;
    entry.points = 10;
    return entry;
}
static int write_text(
    const char *path,
    const char *text
)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (!file) {
        return 0;
    }
    ok = fputs(text, file) >= 0;
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}
static int read_text(
    const char *path,
    char *buffer,
    size_t capacity
)
{
    FILE *file;
    size_t length;
    int ok;
    if (!capacity) {
        return 0;
    }
    file = fopen(path, "rb");
    if (!file) {
        return 0;
    }
    length = fread(buffer, 1, capacity - 1, file);
    buffer[length] = '\0';
    ok = !ferror(file) && feof(file);
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}
int main(void)
{
    PsHistory history;
    PsHistory restarted;
    PsHistory legacy;
    PsHistory empty;
    PsHistory conflicting;
    PsHistoryEntry first = example(ID1);
    PsHistoryEntry second = example(ID2);
    PsHistoryEntry third = example(ID3);
    PsHistoryEntry fourth = example(ID4);
    PsHistoryEntry changed = first;
    PsHistoryEntry old = example(NULL);
    char before[8192] = {0};
    char after[8192] = {0};
    size_t assigned = 0;
    ps_history_init(&history);
    ps_history_init(&restarted);
    ps_history_init(&legacy);
    ps_history_init(&empty);
    ps_history_init(&conflicting);
    check(ps_history_validate(&first),
          "Validar primeira partida");
    check(ps_historyrecovery_equal(&first, &first),
          "Comparar partida consigo propria");
    check(!ps_historyrecovery_equal(NULL, &first),
          "Rejeitar primeira partida nula");
    check(!ps_historyrecovery_equal(&first, NULL),
          "Rejeitar segunda partida nula");
    check(!ps_historyrecovery_equal(&first, &second),
          "Distinguir identificadores diferentes");
    strcpy(changed.match_id, ID1_UPPER);
    check(ps_historyrecovery_equal(&first, &changed),
          "Comparar UUID sem distinguir maiusculas");
    changed = first;
    changed.points = 0;
    check(!ps_historyrecovery_equal(&first, &changed),
          "Detetar diferenca de pontos");
    changed = first;
    strcpy(changed.timestamp, "2026-11-28 11:11:00");
    check(!ps_historyrecovery_equal(&first, &changed),
          "Detetar diferenca de data");
    changed = first;
    strcpy(changed.secret, "pera");
    check(!ps_historyrecovery_equal(&first, &changed),
          "Detetar diferenca de palavra");
    changed = first;
    ++changed.attempts;
    check(!ps_historyrecovery_equal(&first, &changed),
          "Detetar diferenca de tentativas");
    check(!ps_historyrecovery_equal(&old, &old),
          "Rejeitar comparacao sem identificador");
    check(write_text(SCORE_FILE, "PONTUACOES PROTEGIDAS"),
          "Preparar ficheiro de pontuacoes protegido");
    check(ps_historyrecovery_save(
              &history, &first, TEST_FILE
          ) == PS_HISTORYRECOVERY_SAVED,
          "Guardar primeira partida");
    check(history.count == 1,
          "Confirmar primeira partida");
    check(read_text(TEST_FILE, before, sizeof(before)),
          "Ler historico inicial");
    check(ps_historyrecovery_save(
              &history, &first, TEST_FILE
          ) == PS_HISTORYRECOVERY_ALREADY_SAVED,
          "Repetir gravacao sem duplicar");
    check(history.count == 1,
          "Preservar contagem apos repeticao");
    check(read_text(TEST_FILE, after, sizeof(after)) &&
          strcmp(before, after) == 0,
          "Repeticao preserva ficheiro");
    changed = first;
    strcpy(changed.match_id, ID1_UPPER);
    check(ps_historyrecovery_save(
              &history, &changed, TEST_FILE
          ) == PS_HISTORYRECOVERY_ALREADY_SAVED,
          "Reconhecer identificador em maiusculas");
    changed = first;
    changed.points = 0;
    check(ps_historyrecovery_save(
              &history, &changed, TEST_FILE
          ) == PS_HISTORYRECOVERY_CONFLICT,
          "Rejeitar mesmo ID com conteudo diferente");
    check(history.count == 1 &&
          history.entries[0].points == 10,
          "Conflito preserva memoria");
    check(read_text(TEST_FILE, after, sizeof(after)) &&
          strcmp(before, after) == 0,
          "Conflito preserva ficheiro");
    check(ps_historyrecovery_save(
              &history, &second, TEST_FILE
          ) == PS_HISTORYRECOVERY_SAVED,
          "Guardar partida identica com ID diferente");
    check(history.count == 2,
          "Confirmar duas partidas legitimas");
    check(ps_historyrecovery_save(
              &restarted, &first, TEST_FILE
          ) == PS_HISTORYRECOVERY_ALREADY_SAVED,
          "Reconhecer partida apos reinicio simulado");
    check(restarted.count == 2,
          "Recuperar historico existente");
    check(ps_historyrecovery_equal(
              &restarted.entries[0],
              &first
          ),
          "Preservar primeira identidade");
    check(ps_historyrecovery_equal(
              &restarted.entries[1],
              &second
          ),
          "Preservar segunda identidade");
    check(read_text(TEST_FILE, before, sizeof(before)),
          "Guardar estado antes de falha");
    check(write_text(TEMP_FILE, "TEMPORARIO PROTEGIDO"),
          "Simular falha de gravacao");
    check(ps_historyrecovery_save(
              &history, &third, TEST_FILE
          ) == PS_HISTORYRECOVERY_ERROR,
          "Detetar falha de gravacao");
    check(history.count == 2,
          "Falha nao adiciona partida em memoria");
    check(read_text(TEST_FILE, after, sizeof(after)) &&
          strcmp(before, after) == 0,
          "Falha preserva historico permanente");
    check(read_text(TEMP_FILE, after, sizeof(after)) &&
          strcmp(after, "TEMPORARIO PROTEGIDO") == 0,
          "Falha preserva temporario existente");
    check(remove(TEMP_FILE) == 0,
          "Remover obstaculo simulado");
    check(ps_historyrecovery_save(
              &history, &third, TEST_FILE
          ) == PS_HISTORYRECOVERY_SAVED,
          "Recuperar partida apos falha");
    check(history.count == 3,
          "Confirmar recuperacao de uma partida");
    check(ps_historyrecovery_save(
              &history, &third, TEST_FILE
          ) == PS_HISTORYRECOVERY_ALREADY_SAVED,
          "Repetir recuperacao sem duplicar");
    check(history.count == 3,
          "Preservar tres partidas");
    check(ps_historyrecovery_save(
              &restarted, &fourth, TEST_FILE
          ) == PS_HISTORYRECOVERY_SAVED,
          "Recuperar estado atualizado do disco");
    check(restarted.count == 4,
          "Preservar partidas anteriormente guardadas");
    check(ps_historyrecovery_save(
              &history, &fourth, TEST_FILE
          ) == PS_HISTORYRECOVERY_ALREADY_SAVED,
          "Sincronizar memoria com disco");
    check(history.count == 4,
          "Confirmar quatro partidas");
    check(ps_historyrecovery_save(
              &history,
              &first,
              "ficheiro_inexistente.txt"
          ) == PS_HISTORYRECOVERY_CONFLICT,
          "Rejeitar perda inesperada do ficheiro");
    check(history.count == 4,
          "Preservar memoria perante ficheiro ausente");
    check(write_text(BAD_FILE, "CORROMPIDO\n"),
          "Preparar historico corrompido");
    check(ps_historyrecovery_save(
              &empty, &first, BAD_FILE
          ) == PS_HISTORYRECOVERY_INVALID,
          "Rejeitar historico corrompido");
    check(empty.count == 0,
          "Corrupcao nao altera memoria");
    check(read_text(BAD_FILE, after, sizeof(after)) &&
          strcmp(after, "CORROMPIDO\n") == 0,
          "Preservar ficheiro corrompido para diagnostico");
    check(ps_history_add(&legacy, &old),
          "Preparar partida antiga");
    check(ps_history_save(&legacy, OLD_FILE) ==
              PS_HISTORYFILE_OK,
          "Gravar historico V1");
    check(ps_historyrecovery_save(
              &empty, &first, OLD_FILE
          ) == PS_HISTORYRECOVERY_INVALID,
          "Exigir migracao antes da recuperacao");
    check(ps_history_migrate(
              &legacy, OLD_FILE, &assigned
          ) == PS_HISTORYMIGRATION_MIGRATED,
          "Migrar historico antigo");
    check(assigned == 1,
          "Identificar partida antiga");
    check(ps_historyrecovery_save(
              &legacy, &first, OLD_FILE
          ) == PS_HISTORYRECOVERY_SAVED,
          "Recuperar partida apos migracao");
    check(legacy.count == 2,
          "Preservar partida antiga e nova");
    changed = first;
    changed.points = 0;
    check(ps_history_add(&conflicting, &changed),
          "Preparar memoria divergente");
    check(ps_historyrecovery_save(
              &conflicting, &fourth, TEST_FILE
          ) == PS_HISTORYRECOVERY_CONFLICT,
          "Rejeitar divergencia entre memoria e disco");
    check(conflicting.count == 1 &&
          conflicting.entries[0].points == 0,
          "Preservar memoria divergente");
    check(ps_historyrecovery_save(
              NULL, &first, TEST_FILE
          ) == PS_HISTORYRECOVERY_INVALID,
          "Rejeitar historico nulo");
    check(ps_historyrecovery_save(
              &history, NULL, TEST_FILE
          ) == PS_HISTORYRECOVERY_INVALID,
          "Rejeitar partida nula");
    check(ps_historyrecovery_save(
              &history, &first, NULL
          ) == PS_HISTORYRECOVERY_INVALID,
          "Rejeitar caminho nulo");
    check(ps_historyrecovery_save(
              &history, &first, ""
          ) == PS_HISTORYRECOVERY_INVALID,
          "Rejeitar caminho vazio");
    check(ps_historyrecovery_save(
              &history, &old, TEST_FILE
          ) == PS_HISTORYRECOVERY_INVALID,
          "Rejeitar partida sem identificador");
    changed = first;
    strcpy(changed.match_id, "invalido");
    check(ps_historyrecovery_save(
              &history, &changed, TEST_FILE
          ) == PS_HISTORYRECOVERY_INVALID,
          "Rejeitar identificador invalido");
    check(ps_history_load(&restarted, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Carregar historico final");
    check(restarted.count == 4,
          "Confirmar ausencia de duplicacoes");
    check(ps_history_find_id(&restarted, ID1) != NULL &&
          ps_history_find_id(&restarted, ID2) != NULL &&
          ps_history_find_id(&restarted, ID3) != NULL &&
          ps_history_find_id(&restarted, ID4) != NULL,
          "Confirmar quatro identificadores distintos");
    check(read_text(SCORE_FILE, after, sizeof(after)) &&
          strcmp(after, "PONTUACOES PROTEGIDAS") == 0,
          "Recuperacao nao modifica pontuacoes");
    printf("\n===== DEMONSTRACAO =====\n");
    printf("Partidas permanentes: %zu\n", restarted.count);
    printf("Identificadores distintos: %zu\n", restarted.count);
    ps_history_free(&history);
    ps_history_free(&restarted);
    ps_history_free(&legacy);
    ps_history_free(&empty);
    ps_history_free(&conflicting);
    check(history.entries == NULL &&
          restarted.entries == NULL &&
          legacy.entries == NULL &&
          empty.entries == NULL &&
          conflicting.entries == NULL,
          "Libertar toda a memoria");
    check(remove(TEST_FILE) == 0,
          "Remover historico de teste");
    check(remove(BAD_FILE) == 0,
          "Remover historico corrompido de teste");
    check(remove(OLD_FILE) == 0,
          "Remover historico migrado de teste");
    check(remove(SCORE_FILE) == 0,
          "Remover pontuacoes de teste");
    printf("\n===== RESULTADOS HISTORYRECOVERY =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}