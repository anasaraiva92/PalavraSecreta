#include "historyfile.h"
#include "unicode.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define TEST_FILE "historico_teste.txt"
#define TEMP_FILE "historico_teste.txt.tmp"
#define BAD_FILE "historico_invalido.txt"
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
static int exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    fclose(file);
    return 1;
}
static int write_text(
    const char *path,
    const char *text
)
{
    FILE *file = fopen(path, "wb");
    int success;
    if (file == NULL) {
        return 0;
    }
    success = fputs(text, file) >= 0;
    if (fclose(file) != 0) {
        success = 0;
    }
    return success;
}
static int read_text(
    const char *path,
    char *buffer,
    size_t capacity
)
{
    FILE *file;
    size_t length;
    int success;
    if (capacity == 0) {
        return 0;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    length = fread(
        buffer,
        1,
        capacity - 1,
        file
    );
    buffer[length] = '\0';
    success = !ferror(file);
    if (fclose(file) != 0) {
        success = 0;
    }
    return success;
}
static int same_entry(
    const PsHistoryEntry *a,
    const PsHistoryEntry *b
)
{
    if (a == NULL || b == NULL) {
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
static PsHistoryEntry example_entry(void)
{
    PsHistoryEntry entry = {0};
    strcpy(
        entry.timestamp,
        "2026-11-28 10:30:00"
    );
    entry.mode = PS_HISTORY_SOLO;
    strcpy(entry.player, "João");
    strcpy(entry.winner, "João");
    strcpy(entry.secret, "maçã");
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
static int rejects(
    PsHistory *history,
    const char *content,
    const PsHistoryEntry *expected,
    size_t expected_count
)
{
    if (!write_text(BAD_FILE, content)) {
        return 0;
    }
    return ps_history_load(
               history,
               BAD_FILE
           ) == PS_HISTORYFILE_INVALID &&
           history->count == expected_count &&
           same_entry(
               ps_history_at(history, 0),
               expected
           );
}
int main(void)
{
    PsHistory history;
    PsHistory loaded;
    PsHistory empty;
    PsHistoryEntry original;
    PsHistoryEntry duo;
    PsHistoryEntry training;
    PsHistoryEntry abandoned;
    PsHistoryEntry altered;
    char buffer[8192];
    size_t i;
    int growth_ok = 1;
    int records_ok = 1;
    static const char valid_line[] =
        "2026-11-28 10:30:00\t1\tJoão\t\tJoão\t"
        "2\t1\tmaçã\t1\t1\t2\t1\t1\t10";
    ps_history_init(&history);
    ps_history_init(&loaded);
    ps_history_init(&empty);
    original = example_entry();
    check(ps_history_validate(&original),
          "Registo inicial valido");
    check(ps_history_load(
              &loaded,
              "inexistente.txt"
          ) == PS_HISTORYFILE_NOT_FOUND,
          "Detetar ficheiro inexistente");
    check(loaded.count == 0,
          "Ficheiro inexistente preserva memoria");
    check(ps_history_save(
              &empty, TEST_FILE
          ) == PS_HISTORYFILE_OK,
          "Gravar historico vazio");
    check(exists(TEST_FILE),
          "Ficheiro vazio criado");
    check(!exists(TEMP_FILE),
          "Temporario removido apos gravacao");
    check(ps_history_load(
              &loaded, TEST_FILE
          ) == PS_HISTORYFILE_OK,
          "Carregar historico vazio");
    check(loaded.count == 0,
          "Historico carregado sem registos");
    check(ps_history_add(&history, &original),
          "Adicionar registo individual");
    duo = original;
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
    check(ps_history_add(&history, &duo),
          "Adicionar registo duplo");
    training = original;
    training.mode = PS_HISTORY_TRAINING;
    training.errors = 8;
    training.attempts = 9;
    training.word_attempts = 9;
    training.hints = 0;
    training.points = 0;
    check(ps_history_add(&history, &training),
          "Adicionar registo de treino");
    abandoned = original;
    abandoned.result = PS_GAME_ABANDONED;
    abandoned.winner[0] = '\0';
    abandoned.errors = 0;
    abandoned.attempts = 0;
    abandoned.word_attempts = 0;
    abandoned.hints = 0;
    abandoned.points = 0;
    check(ps_history_add(&history, &abandoned),
          "Adicionar registo abandonado");
    check(ps_history_save(
              &history, TEST_FILE
          ) == PS_HISTORYFILE_OK,
          "Substituir historico anterior");
    check(read_text(
              TEST_FILE,
              buffer,
              sizeof(buffer)
          ),
          "Ler conteudo gravado");
    check(strncmp(
              buffer,
              PS_HISTORYFILE_SIGNATURE,
              strlen(PS_HISTORYFILE_SIGNATURE)
          ) == 0,
          "Assinatura de versao correta");
    check(ps_utf8_validate(buffer),
          "Ficheiro UTF-8 valido");
    check(strstr(buffer, "João") != NULL,
          "Nome acentuado gravado");
    check(strstr(buffer, "Luís") != NULL,
          "Segundo nome acentuado gravado");
    check(strstr(buffer, "maçã") != NULL,
          "Palavra portuguesa gravada");
    check(ps_history_load(
              &loaded, TEST_FILE
          ) == PS_HISTORYFILE_OK,
          "Carregar quatro partidas");
    check(loaded.count == 4,
          "Contagem carregada correta");
    check(same_entry(
              ps_history_at(&loaded, 0),
              &original
          ),
          "Preservar todos os campos individuais");
    check(same_entry(
              ps_history_at(&loaded, 1),
              &duo
          ),
          "Preservar todos os campos duplos");
    check(same_entry(
              ps_history_at(&loaded, 2),
              &training
          ),
          "Preservar todos os campos de treino");
    check(same_entry(
              ps_history_at(&loaded, 3),
              &abandoned
          ),
          "Preservar todos os campos de abandono");
    check(loaded.entries[1].points == 10,
          "Preservar pontos do vencedor duplo");
    check(loaded.entries[2].points == 0,
          "Preservar treino sem pontos");
    check(loaded.entries[3].winner[0] == '\0',
          "Preservar abandono sem vencedor");
    check(write_text(
              TEMP_FILE,
              "TEMPORARIO PROTEGIDO"
          ),
          "Criar temporario preexistente");
    check(ps_history_save(
              &empty, TEST_FILE
          ) == PS_HISTORYFILE_IO_ERROR,
          "Impedir colisao com temporario existente");
    check(read_text(
              TEMP_FILE,
              buffer,
              sizeof(buffer)
          ) &&
          strcmp(buffer, "TEMPORARIO PROTEGIDO") == 0,
          "Preservar temporario preexistente");
    check(ps_history_load(
              &loaded, TEST_FILE
          ) == PS_HISTORYFILE_OK &&
          loaded.count == 4,
          "Preservar historico apos colisao");
    remove(TEMP_FILE);
    check(ps_history_save(
              &history,
              "pasta_inexistente/historico.txt"
          ) == PS_HISTORYFILE_IO_ERROR,
          "Tratar pasta de destino inexistente");
    check(ps_history_save(
              NULL, TEST_FILE
          ) == PS_HISTORYFILE_INVALID,
          "Rejeitar gravacao de historico nulo");
    check(ps_history_save(
              &history, NULL
          ) == PS_HISTORYFILE_INVALID,
          "Rejeitar caminho nulo");
    check(ps_history_save(
              &history, ""
          ) == PS_HISTORYFILE_INVALID,
          "Rejeitar caminho vazio");
    check(ps_history_load(
              NULL, TEST_FILE
          ) == PS_HISTORYFILE_INVALID,
          "Rejeitar carregamento em historico nulo");
    check(ps_history_load(
              &loaded, NULL
          ) == PS_HISTORYFILE_INVALID,
          "Rejeitar carregamento com caminho nulo");
    check(ps_history_load(
              &loaded, ""
          ) == PS_HISTORYFILE_INVALID,
          "Rejeitar carregamento com caminho vazio");
    check(rejects(
              &loaded, "", &original, 4
          ),
          "Rejeitar ficheiro sem assinatura");
    check(rejects(
              &loaded,
              "VERSAO_INVALIDA\n",
              &original, 4
          ),
          "Rejeitar assinatura desconhecida");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n\n",
              &original, 4
          ),
          "Rejeitar registo vazio");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n"
              "2026-11-28\t1\tJoão\n",
              &original, 4
          ),
          "Rejeitar registo incompleto");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n"
              "2026-11-28 10:30:00\t9\tJoão\t\tJoão\t"
              "2\t1\tmaçã\t1\t1\t2\t1\t1\t10\n",
              &original, 4
          ),
          "Rejeitar modalidade desconhecida");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n"
              "2026-02-30 10:30:00\t1\tJoão\t\tJoão\t"
              "2\t1\tmaçã\t1\t1\t2\t1\t1\t10\n",
              &original, 4
          ),
          "Rejeitar data invalida");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n"
              "2026-11-28 10:30:00\t1\tJoão\t\tJoão\t"
              "2\t1\tmaçã\t1\t-1\t2\t1\t1\t10\n",
              &original, 4
          ),
          "Rejeitar numero negativo");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n"
              "2026-11-28 10:30:00\t1\tJoão\t\tJoão\t"
              "2\t1\tmaçã\t1\t1\t2\t1\t1\t20\n",
              &original, 4
          ),
          "Rejeitar pontos invalidos");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n"
              "2026-11-28 10:30:00\t1\tJoão\t\tJoão\t"
              "2\t1\tmaçã\t1\t1\t2\t1\t1\t"
              "999999999999999999999999999\n",
              &original, 4
          ),
          "Rejeitar overflow numerico");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n"
              "2026-11-28 10:30:00\t1\tJoão\t\tRita\t"
              "2\t1\tmaçã\t1\t1\t2\t1\t1\t10\n",
              &original, 4
          ),
          "Rejeitar vencedor incorreto");
    check(rejects(
              &loaded,
              PS_HISTORYFILE_SIGNATURE "\n"
              "2026-11-28 10:30:00\t1\tJoão\t\tJoão\t"
              "2\t1\tmaçã\t1\t1\t2\t1\t1\t10\textra\n",
              &original, 4
          ),
          "Rejeitar campos adicionais");
    snprintf(
        buffer,
        sizeof(buffer),
        "%s\n%s\nREGISTO CORROMPIDO\n",
        PS_HISTORYFILE_SIGNATURE,
        valid_line
    );
    check(rejects(
              &loaded, buffer, &original, 4
          ),
          "Carregamento invalido nao altera historico");
    snprintf(
        buffer,
        sizeof(buffer),
        "%s\r\n%s\r\n",
        PS_HISTORYFILE_SIGNATURE,
        valid_line
    );
    check(write_text(BAD_FILE, buffer),
          "Criar ficheiro CRLF");
    check(ps_history_load(
              &loaded, BAD_FILE
          ) == PS_HISTORYFILE_OK,
          "Aceitar formato Windows CRLF");
    check(loaded.count == 1 &&
          same_entry(
              ps_history_at(&loaded, 0),
              &original
          ),
          "Preservar registo CRLF");
    snprintf(
        buffer,
        sizeof(buffer),
        "%s\n%s",
        PS_HISTORYFILE_SIGNATURE,
        valid_line
    );
    check(write_text(BAD_FILE, buffer),
          "Criar ficheiro sem quebra final");
    check(ps_history_load(
              &loaded, BAD_FILE
          ) == PS_HISTORYFILE_OK &&
          loaded.count == 1,
          "Aceitar ultima linha sem quebra");
    altered = history.entries[0];
    history.entries[0].points = 999;
    check(ps_history_save(
              &history, TEST_FILE
          ) == PS_HISTORYFILE_INVALID,
          "Rejeitar gravacao de memoria invalida");
    history.entries[0] = altered;
    check(ps_history_load(
              &loaded, TEST_FILE
          ) == PS_HISTORYFILE_OK &&
          loaded.count == 4,
          "Preservar ficheiro apos gravacao invalida");
    check(ps_history_load(
              &loaded,
              "inexistente.txt"
          ) == PS_HISTORYFILE_NOT_FOUND &&
          loaded.count == 4,
          "Preservar memoria apos ficheiro inexistente");
    for (i = 0; i < 1000; ++i) {
        if (!ps_history_add(
                &history,
                &original
            )) {
            growth_ok = 0;
            break;
        }
    }
    check(growth_ok,
          "Preparar mil registos adicionais");
    check(history.count == 1004,
          "Contagem antes da gravacao extensa");
    check(ps_history_save(
              &history, TEST_FILE
          ) == PS_HISTORYFILE_OK,
          "Gravar historico extenso");
    check(ps_history_load(
              &loaded, TEST_FILE
          ) == PS_HISTORYFILE_OK,
          "Carregar historico extenso");
    check(loaded.count == 1004,
          "Preservar 1004 registos");
    if (loaded.count != history.count) {
        records_ok = 0;
    } else {
        for (i = 0; i < history.count; ++i) {
            if (!same_entry(
                    ps_history_at(&history, i),
                    ps_history_at(&loaded, i)
                )) {
                records_ok = 0;
                break;
            }
        }
    }
    check(records_ok,
          "Preservar todos os campos e ordem");
    check(!exists(TEMP_FILE),
          "Sem temporarios apos gravacao extensa");
    printf("\n===== DEMONSTRACAO =====\n");
    printf("Registos gravados: %zu\n", history.count);
    printf("Registos carregados: %zu\n", loaded.count);
    for (i = 0; i < 4 && i < loaded.count; ++i) {
        const PsHistoryEntry *entry =
            ps_history_at(&loaded, i);
        printf("\nRegisto %zu\n", i + 1);
        printf("Data: %s\n", entry->timestamp);
        printf("Modalidade: %s\n",
               ps_history_mode_name(entry->mode));
        printf("Jogador: %s\n", entry->player);
        printf("Palavra: %s\n", entry->secret);
        printf("Resultado: %s\n",
               ps_history_result_name(entry->result));
        printf("Pontos: %lu\n", entry->points);
    }
    check(ps_history_save(
              &empty, TEST_FILE
          ) == PS_HISTORYFILE_OK,
          "Substituir historico por historico vazio");
    check(ps_history_load(
              &loaded, TEST_FILE
          ) == PS_HISTORYFILE_OK &&
          loaded.count == 0,
          "Carregar substituicao vazia");
    ps_history_free(&history);
    ps_history_free(&loaded);
    ps_history_free(&empty);
    check(history.entries == NULL &&
          loaded.entries == NULL &&
          empty.entries == NULL,
          "Libertar memoria dos historicos");
    remove(TEST_FILE);
    remove(TEMP_FILE);
    remove(BAD_FILE);
    check(!exists(TEST_FILE),
          "Remover historico de teste");
    check(!exists(BAD_FILE),
          "Remover ficheiro invalido de teste");
    printf("\n===== RESULTADOS HISTORYFILE =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}