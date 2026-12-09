#include "historymigration.h"
#include "matchid.h"
#include <stdio.h>
#include <string.h>
#define TEST_FILE "migracao_teste.txt"
#define TEMP_FILE "migracao_teste.txt.tmp"
#define MIXED_FILE "migracao_mista.txt"
#define BAD_FILE "migracao_invalida.txt"
#define EMPTY_FILE "migracao_vazia.txt"
#define LARGE_FILE "migracao_extensa.txt"
#define EXISTING_ID \
    "52cbaff7-2a7d-4bb8-92e7-a87ec32f0307"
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
static PsHistoryEntry example(void)
{
    PsHistoryEntry entry = {0};
    strcpy(entry.timestamp, "2026-11-28 11:00:00");
    strcpy(entry.player, "João");
    strcpy(entry.winner, "João");
    strcpy(entry.secret, "maçã");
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
    if (capacity == 0) {
        return 0;
    }
    file = fopen(path, "rb");
    if (!file) {
        return 0;
    }
    length = fread(buffer, 1, capacity - 1, file);
    buffer[length] = '\0';
    ok = !ferror(file);
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}
static int has_signature(
    const char *path,
    const char *signature
)
{
    FILE *file = fopen(path, "rb");
    char line[128];
    int ok = 0;
    if (!file) {
        return 0;
    }
    if (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = '\0';
        ok = strcmp(line, signature) == 0;
    }
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}
static int same_data(
    const PsHistoryEntry *a,
    const PsHistoryEntry *b
)
{
    if (!a || !b) {
        return 0;
    }
    return strcmp(a->timestamp, b->timestamp) == 0 &&
           a->mode == b->mode &&
           strcmp(a->player, b->player) == 0 &&
           strcmp(a->opponent, b->opponent) == 0 &&
           strcmp(a->winner, b->winner) == 0 &&
           a->category == b->category &&
           a->difficulty == b->difficulty &&
           strcmp(a->secret, b->secret) == 0 &&
           a->result == b->result &&
           a->errors == b->errors &&
           a->attempts == b->attempts &&
           a->word_attempts == b->word_attempts &&
           a->hints == b->hints &&
           a->points == b->points;
}
static int all_identified(const PsHistory *history)
{
    size_t i;
    size_t j;
    for (i = 0; i < history->count; ++i) {
        if (!ps_matchid_validate(
                history->entries[i].match_id
            )) {
            return 0;
        }
        for (j = 0; j < i; ++j) {
            if (ps_matchid_equal(
                    history->entries[i].match_id,
                    history->entries[j].match_id
                )) {
                return 0;
            }
        }
    }
    return 1;
}
int main(void)
{
    PsHistory original;
    PsHistory migrated;
    PsHistory loaded;
    PsHistory mixed;
    PsHistory empty;
    PsHistory large;
    PsHistoryEntry solo = example();
    PsHistoryEntry duo = example();
    PsHistoryEntry training = example();
    PsHistoryEntry abandoned = example();
    PsHistoryEntry identified = example();
    char ids[5][PS_MATCHID_CAPACITY] = {{0}};
    char before[8192] = {0};
    char after[8192] = {0};
    size_t assigned = 0;
    size_t i;
    int ok;
    ps_history_init(&original);
    ps_history_init(&migrated);
    ps_history_init(&loaded);
    ps_history_init(&mixed);
    ps_history_init(&empty);
    ps_history_init(&large);
    duo.mode = PS_HISTORY_DUO;
    duo.category = PS_CATEGORY_ALL;
    duo.result = PS_GAME_LOST;
    duo.errors = 5;
    duo.attempts = 5;
    duo.word_attempts = 5;
    duo.hints = 0;
    strcpy(duo.player, "Rita");
    strcpy(duo.opponent, "Luís");
    strcpy(duo.winner, "Luís");
    strcpy(duo.secret, "mesa");
    training.mode = PS_HISTORY_TRAINING;
    training.errors = 8;
    training.attempts = 9;
    training.word_attempts = 9;
    training.hints = 0;
    training.points = 0;
    abandoned.result = PS_GAME_ABANDONED;
    abandoned.winner[0] = '\0';
    abandoned.errors = 0;
    abandoned.attempts = 0;
    abandoned.word_attempts = 0;
    abandoned.hints = 0;
    abandoned.points = 0;
    check(ps_history_add(&original, &solo),
          "Adicionar partida individual antiga");
    check(ps_history_add(&original, &duo),
          "Adicionar partida dupla antiga");
    check(ps_history_add(&original, &training),
          "Adicionar treino antigo");
    check(ps_history_add(&original, &abandoned),
          "Adicionar abandono antigo");
    check(ps_history_add(&original, &solo),
          "Adicionar partida antiga identica");
    check(original.count == 5,
          "Confirmar cinco partidas antigas");
    check(ps_history_save(&original, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Criar ficheiro V1");
    check(has_signature(
              TEST_FILE,
              PS_HISTORYFILE_SIGNATURE_V1
          ),
          "Confirmar formato original V1");
    check(ps_history_migrate(
              &migrated,
              TEST_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_MIGRATED,
          "Migrar historico V1");
    check(assigned == 5,
          "Atribuir cinco identificadores");
    check(migrated.count == 5,
          "Preservar numero de partidas");
    check(all_identified(&migrated),
          "Validar identificadores unicos");
    check(has_signature(
              TEST_FILE,
              PS_HISTORYFILE_SIGNATURE_V2
          ),
          "Converter ficheiro para V2");
    ok = migrated.count == original.count;
    if (ok) {
        for (i = 0; i < original.count; ++i) {
            if (!same_data(
                    &original.entries[i],
                    &migrated.entries[i]
                )) {
                ok = 0;
                break;
            }
        }
    }
    check(ok, "Preservar todos os dados e ordem");
    check(migrated.count == 5 &&
          !ps_matchid_equal(
              migrated.entries[0].match_id,
              migrated.entries[4].match_id
          ),
          "Distinguir partidas antigas identicas");
    check(migrated.count == 5 &&
          migrated.entries[2].points == 0,
          "Preservar treino sem pontos");
    check(migrated.count == 5 &&
          migrated.entries[3].winner[0] == '\0',
          "Preservar abandono sem vencedor");
    check(migrated.count == 5 &&
          strcmp(migrated.entries[1].winner, "Luís") == 0,
          "Preservar vencedor e caracteres portugueses");
    check(ps_history_load(&loaded, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Carregar historico migrado");
    check(loaded.count == 5 &&
          all_identified(&loaded),
          "Recuperar identificadores validos");
    ok = loaded.count == 5 && migrated.count == 5;
    if (ok) {
        for (i = 0; i < 5; ++i) {
            if (!ps_matchid_equal(
                    loaded.entries[i].match_id,
                    migrated.entries[i].match_id
                )) {
                ok = 0;
                break;
            }
            strcpy(ids[i], loaded.entries[i].match_id);
        }
    }
    check(ok, "Preservar identidade apos carregamento");
    check(read_text(TEST_FILE, before, sizeof(before)),
          "Ler ficheiro antes da segunda migracao");
    assigned = 999;
    check(ps_history_migrate(
              &migrated,
              TEST_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_UNCHANGED,
          "Repetir migracao sem alterar partidas");
    check(assigned == 0,
          "Nao gerar novos identificadores");
    ok = migrated.count == 5;
    if (ok) {
        for (i = 0; i < 5; ++i) {
            if (strcmp(
                    migrated.entries[i].match_id,
                    ids[i]
                ) != 0) {
                ok = 0;
                break;
            }
        }
    }
    check(ok, "Preservar identificadores anteriores");
    check(read_text(TEST_FILE, after, sizeof(after)) &&
          strcmp(before, after) == 0,
          "Segunda migracao preserva ficheiro");
    strcpy(identified.match_id, EXISTING_ID);
    check(ps_history_add(&mixed, &identified),
          "Adicionar partida ja identificada");
    check(ps_history_add(&mixed, &duo),
          "Adicionar partida antiga ao historico misto");
    check(ps_history_add(&mixed, &training),
          "Adicionar treino antigo ao historico misto");
    check(ps_history_save(&mixed, MIXED_FILE) ==
              PS_HISTORYFILE_OK,
          "Gravar historico misto");
    check(ps_history_migrate(
              &loaded,
              MIXED_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_MIGRATED,
          "Migrar historico misto");
    check(assigned == 2,
          "Identificar apenas registos antigos");
    check(loaded.count == 3 &&
          all_identified(&loaded),
          "Eliminar registos sem identificador");
    check(loaded.count == 3 &&
          strcmp(
              loaded.entries[0].match_id,
              EXISTING_ID
          ) == 0,
          "Preservar identificador preexistente");
    check(loaded.count == 3 &&
          same_data(&loaded.entries[1], &duo) &&
          same_data(&loaded.entries[2], &training),
          "Preservar dados do historico misto");
    check(ps_history_save(&original, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Preparar V1 para teste de falha");
    check(read_text(TEST_FILE, before, sizeof(before)),
          "Guardar conteudo original para comparacao");
    check(write_text(TEMP_FILE, "PROTEGIDO"),
          "Criar temporario preexistente");
    assigned = 999;
    check(ps_history_migrate(
              &migrated,
              TEST_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_ERROR,
          "Detetar falha de gravacao na migracao");
    check(assigned == 0,
          "Falha nao confirma identificadores");
    check(migrated.count == 5 &&
          strcmp(migrated.entries[0].match_id, ids[0]) == 0,
          "Falha preserva historico em memoria");
    check(read_text(TEST_FILE, after, sizeof(after)) &&
          strcmp(before, after) == 0,
          "Falha preserva ficheiro original");
    check(has_signature(
              TEST_FILE,
              PS_HISTORYFILE_SIGNATURE_V1
          ),
          "Falha preserva formato V1");
    check(read_text(TEMP_FILE, after, sizeof(after)) &&
          strcmp(after, "PROTEGIDO") == 0,
          "Falha preserva temporario preexistente");
    check(remove(TEMP_FILE) == 0,
          "Remover obstaculo de teste");
    check(ps_history_migrate(
              &migrated,
              TEST_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_MIGRATED,
          "Repetir migracao apos corrigir falha");
    check(assigned == 5 &&
          migrated.count == 5 &&
          all_identified(&migrated),
          "Recuperar migracao sem duplicar partidas");
    check(write_text(BAD_FILE, "HISTORICO CORROMPIDO\n"),
          "Criar ficheiro invalido");
    check(ps_history_migrate(
              &loaded,
              BAD_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_INVALID,
          "Rejeitar historico corrompido");
    check(loaded.count == 3 &&
          strcmp(
              loaded.entries[0].match_id,
              EXISTING_ID
          ) == 0,
          "Corrupcao preserva memoria");
    check(read_text(BAD_FILE, after, sizeof(after)) &&
          strcmp(after, "HISTORICO CORROMPIDO\n") == 0,
          "Corrupcao preserva ficheiro original");
    check(ps_history_migrate(
              &loaded,
              "ficheiro_inexistente.txt",
              &assigned
          ) == PS_HISTORYMIGRATION_NOT_FOUND,
          "Detetar historico inexistente");
    check(loaded.count == 3,
          "Ficheiro inexistente preserva memoria");
    check(ps_history_migrate(
              NULL,
              TEST_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_INVALID,
          "Rejeitar historico nulo");
    check(ps_history_migrate(
              &loaded,
              NULL,
              &assigned
          ) == PS_HISTORYMIGRATION_INVALID,
          "Rejeitar caminho nulo");
    check(ps_history_migrate(
              &loaded,
              "",
              &assigned
          ) == PS_HISTORYMIGRATION_INVALID,
          "Rejeitar caminho vazio");
    check(ps_history_save(&empty, EMPTY_FILE) ==
              PS_HISTORYFILE_OK,
          "Criar historico vazio");
    check(ps_history_migrate(
              &empty,
              EMPTY_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_UNCHANGED,
          "Aceitar historico vazio");
    check(assigned == 0 && empty.count == 0,
          "Nao criar partidas inexistentes");
    check(ps_history_migrate(
              &loaded,
              MIXED_FILE,
              NULL
          ) == PS_HISTORYMIGRATION_UNCHANGED,
          "Aceitar contador opcional nulo");
    ok = 1;
    for (i = 0; i < 1000; ++i) {
        if (!ps_history_add(&large, &solo)) {
            ok = 0;
            break;
        }
    }
    check(ok && large.count == 1000,
          "Preparar mil partidas antigas");
    check(ps_history_save(&large, LARGE_FILE) ==
              PS_HISTORYFILE_OK,
          "Gravar historico antigo extenso");
    check(ps_history_migrate(
              &large,
              LARGE_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_MIGRATED,
          "Migrar mil partidas");
    check(assigned == 1000,
          "Atribuir mil identificadores");
    check(large.count == 1000 &&
          all_identified(&large),
          "Validar mil identificadores sem duplicados");
    check(ps_history_load(&loaded, LARGE_FILE) ==
              PS_HISTORYFILE_OK,
          "Carregar historico extenso migrado");
    ok = loaded.count == 1000 && large.count == 1000;
    if (ok) {
        for (i = 0; i < loaded.count; ++i) {
            if (!same_data(
                    &loaded.entries[i],
                    &large.entries[i]
                ) ||
                strcmp(
                    loaded.entries[i].match_id,
                    large.entries[i].match_id
                ) != 0) {
                ok = 0;
                break;
            }
        }
    }
    check(ok, "Preservar mil partidas e identidades");
    check(ps_history_migrate(
              &large,
              LARGE_FILE,
              &assigned
          ) == PS_HISTORYMIGRATION_UNCHANGED &&
          assigned == 0,
          "Repetir migracao extensa sem duplicacoes");
    printf("\n===== DEMONSTRACAO =====\n");
    printf("Partidas migradas: %zu\n", large.count);
    if (large.count != 0) {
        printf("Primeiro UUID: %s\n",
               large.entries[0].match_id);
        printf("Ultimo UUID: %s\n",
               large.entries[large.count - 1].match_id);
    }
    ps_history_free(&original);
    ps_history_free(&migrated);
    ps_history_free(&loaded);
    ps_history_free(&mixed);
    ps_history_free(&empty);
    ps_history_free(&large);
    check(original.entries == NULL &&
          migrated.entries == NULL &&
          loaded.entries == NULL &&
          mixed.entries == NULL &&
          empty.entries == NULL &&
          large.entries == NULL,
          "Libertar toda a memoria");
    check(remove(TEST_FILE) == 0,
          "Remover ficheiro de teste");
    check(remove(MIXED_FILE) == 0,
          "Remover historico misto de teste");
    check(remove(BAD_FILE) == 0,
          "Remover historico invalido de teste");
    check(remove(EMPTY_FILE) == 0,
          "Remover historico vazio de teste");
    check(remove(LARGE_FILE) == 0,
          "Remover historico extenso de teste");
    printf("\n===== RESULTADOS HISTORYMIGRATION =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}