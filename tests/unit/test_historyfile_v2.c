#include "historyfile.h"
#include "matchid.h"
#include "unicode.h"
#include <stdio.h>
#include <string.h>
#define TEST_FILE "historico_v2_teste.txt"
#define BAD_FILE "historico_v2_invalido.txt"
#define TEMP_FILE "historico_v2_teste.txt.tmp"
#define ID1 "52cbaff7-2a7d-4bb8-92e7-a87ec32f0307"
#define ID2 "84f1025c-bd67-4ac5-81fa-4514df5ece5c"
#define ID1_UPPER "52CBAFF7-2A7D-4BB8-92E7-A87EC32F0307"
static unsigned int passed = 0;
static unsigned int failed = 0;
static const char row[] =
    "2026-11-28 10:30:00\t1\tJoão\t\tJoão\t"
    "2\t1\tmaçã\t1\t1\t2\t1\t1\t10";
static void check(int condition, const char *name)
{
    if (condition) {
        printf("PASS: %s\n", name);
        ++passed;
    } else {
        printf("FAIL: %s\n", name);
        ++failed;
    }
}
static PsHistoryEntry example(void)
{
    PsHistoryEntry entry = {0};
    strcpy(entry.timestamp, "2026-11-28 10:30:00");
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
static int write_text(const char *path, const char *text)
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
    FILE *file = fopen(path, "rb");
    size_t length;
    int ok;
    if (!file || capacity == 0) {
        if (file) {
            fclose(file);
        }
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
static int has_id(
    const PsHistory *history,
    size_t index,
    const char *id
)
{
    const PsHistoryEntry *entry =
        ps_history_at(history, index);
    return entry &&
           strcmp(entry->match_id, id) == 0;
}
static int rejects(
    PsHistory *history,
    const char *content
)
{
    if (!write_text(BAD_FILE, content)) {
        return 0;
    }
    return ps_history_load(history, BAD_FILE) ==
               PS_HISTORYFILE_INVALID &&
           history->count == 2 &&
           has_id(history, 0, ID1) &&
           has_id(history, 1, ID2);
}
int main(void)
{
    PsHistory history;
    PsHistory loaded;
    PsHistory legacy;
    PsHistoryEntry first = example();
    PsHistoryEntry second = example();
    PsHistoryEntry old = example();
    char buffer[8192];
    char content[8192];
    ps_history_init(&history);
    ps_history_init(&loaded);
    ps_history_init(&legacy);
    strcpy(first.match_id, ID1);
    strcpy(second.match_id, ID2);
    check(ps_history_validate(&first),
          "Validar primeiro registo identificado");
    check(ps_history_validate(&second),
          "Validar segundo registo identificado");
    check(ps_history_add(&history, &first),
          "Adicionar primeira partida");
    check(ps_history_add(&history, &second),
          "Adicionar segunda partida identica");
    check(history.count == 2,
          "Preservar duas partidas distintas");
    check(ps_history_save(&history, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Gravar formato V2");
    check(read_text(TEST_FILE, buffer, sizeof(buffer)),
          "Ler ficheiro V2");
    check(strncmp(
              buffer,
              PS_HISTORYFILE_SIGNATURE_V2 "\n",
              strlen(PS_HISTORYFILE_SIGNATURE_V2 "\n")
          ) == 0,
          "Confirmar assinatura V2");
    check(strstr(buffer, ID1) != NULL,
          "Primeiro identificador gravado");
    check(strstr(buffer, ID2) != NULL,
          "Segundo identificador gravado");
    check(ps_utf8_validate(buffer),
          "Confirmar UTF-8");
    check(strstr(buffer, "João") != NULL,
          "Preservar nome portugues");
    check(strstr(buffer, "maçã") != NULL,
          "Preservar palavra portuguesa");
    check(ps_history_load(&loaded, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Carregar formato V2");
    check(loaded.count == 2,
          "Preservar contagem V2");
    check(has_id(&loaded, 0, ID1),
          "Recuperar primeiro identificador");
    check(has_id(&loaded, 1, ID2),
          "Recuperar segundo identificador");
    check(loaded.count == 2 &&
          strcmp(loaded.entries[0].player, "João") == 0,
          "Recuperar nome portugues");
    check(loaded.count == 2 &&
          strcmp(loaded.entries[0].secret, "maçã") == 0,
          "Recuperar palavra portuguesa");
    check(loaded.count == 2 &&
          loaded.entries[0].points == 10,
          "Recuperar pontuacao");
    check(ps_history_save(&loaded, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Guardar novamente sem mudar identidade");
    check(ps_history_load(&loaded, TEST_FILE) ==
              PS_HISTORYFILE_OK &&
          has_id(&loaded, 0, ID1) &&
          has_id(&loaded, 1, ID2),
          "Preservar identidade apos novo carregamento");
    snprintf(
        content, sizeof(content),
        "%s\n%s\t%s\n%s\t%s\n",
        PS_HISTORYFILE_SIGNATURE_V2,
        row, ID1, row, ID1
    );
    check(rejects(&loaded, content),
          "Rejeitar UUID duplicado no ficheiro");
    snprintf(
        content, sizeof(content),
        "%s\n%s\t%s\n%s\t%s\n",
        PS_HISTORYFILE_SIGNATURE_V2,
        row, ID1, row, ID1_UPPER
    );
    check(rejects(&loaded, content),
          "Rejeitar UUID duplicado em maiusculas");
    snprintf(
        content, sizeof(content),
        "%s\n%s\tidentificador-invalido\n",
        PS_HISTORYFILE_SIGNATURE_V2, row
    );
    check(rejects(&loaded, content),
          "Rejeitar identificador malformado");
    snprintf(
        content, sizeof(content),
        "%s\n%s\n",
        PS_HISTORYFILE_SIGNATURE_V2, row
    );
    check(rejects(&loaded, content),
          "Rejeitar V2 sem decimo quinto campo");
    snprintf(
        content, sizeof(content),
        "%s\n%s\t%s\textra\n",
        PS_HISTORYFILE_SIGNATURE_V2, row, ID1
    );
    check(rejects(&loaded, content),
          "Rejeitar campos adicionais em V2");
    snprintf(
        content, sizeof(content),
        "%s\n%s\t%s\n",
        PS_HISTORYFILE_SIGNATURE_V1, row, ID1
    );
    check(rejects(&loaded, content),
          "Rejeitar campo adicional em V1");
    snprintf(
        content, sizeof(content),
        "%s\n%s\t%s\nREGISTO CORROMPIDO\n",
        PS_HISTORYFILE_SIGNATURE_V2, row, ID1
    );
    check(rejects(&loaded, content),
          "Preservar memoria perante corrupcao parcial");
    if (history.count == 2) {
        strcpy(history.entries[1].match_id, ID1_UPPER);
        check(ps_history_save(&history, TEST_FILE) ==
                  PS_HISTORYFILE_INVALID,
              "Rejeitar duplicados antes da gravacao");
        strcpy(history.entries[1].match_id, ID2);
        strcpy(history.entries[1].match_id, "invalido");
        check(ps_history_save(&history, TEST_FILE) ==
                  PS_HISTORYFILE_INVALID,
              "Rejeitar ID invalido antes da gravacao");
        strcpy(history.entries[1].match_id, ID2);
    } else {
        check(0, "Rejeitar duplicados antes da gravacao");
        check(0, "Rejeitar ID invalido antes da gravacao");
    }
    check(ps_history_load(&loaded, TEST_FILE) ==
              PS_HISTORYFILE_OK &&
          has_id(&loaded, 0, ID1) &&
          has_id(&loaded, 1, ID2),
          "Preservar ficheiro apos gravacoes invalidas");
    check(write_text(TEMP_FILE, "PROTEGIDO"),
          "Criar temporario preexistente");
    check(ps_history_save(&history, TEST_FILE) ==
              PS_HISTORYFILE_IO_ERROR,
          "Impedir colisao com temporario");
    check(read_text(TEMP_FILE, buffer, sizeof(buffer)) &&
          strcmp(buffer, "PROTEGIDO") == 0,
          "Preservar temporario preexistente");
    remove(TEMP_FILE);
    snprintf(
        content, sizeof(content),
        "%s\r\n%s\t%s\r\n",
        PS_HISTORYFILE_SIGNATURE_V2, row, ID1
    );
    check(write_text(BAD_FILE, content),
          "Criar V2 com CRLF");
    check(ps_history_load(&loaded, BAD_FILE) ==
              PS_HISTORYFILE_OK &&
          loaded.count == 1 &&
          has_id(&loaded, 0, ID1),
          "Carregar V2 com CRLF");
    snprintf(
        content, sizeof(content),
        "%s\n%s\t%s",
        PS_HISTORYFILE_SIGNATURE_V2, row, ID2
    );
    check(write_text(BAD_FILE, content),
          "Criar V2 sem quebra final");
    check(ps_history_load(&loaded, BAD_FILE) ==
              PS_HISTORYFILE_OK &&
          loaded.count == 1 &&
          has_id(&loaded, 0, ID2),
          "Carregar V2 sem quebra final");
    check(ps_history_add(&legacy, &old),
          "Adicionar registo antigo");
    check(ps_history_save(&legacy, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Guardar registo antigo em V1");
    check(read_text(TEST_FILE, buffer, sizeof(buffer)) &&
          strncmp(
              buffer,
              PS_HISTORYFILE_SIGNATURE_V1 "\n",
              strlen(PS_HISTORYFILE_SIGNATURE_V1 "\n")
          ) == 0,
          "Confirmar assinatura V1");
    check(ps_history_load(&loaded, TEST_FILE) ==
              PS_HISTORYFILE_OK &&
          loaded.count == 1 &&
          has_id(&loaded, 0, ""),
          "Carregar registo antigo sem identificador");
    check(ps_history_add(&history, &old),
          "Adicionar registo antigo a historico misto");
    check(ps_history_save(&history, TEST_FILE) ==
              PS_HISTORYFILE_OK,
          "Guardar historico misto em V2");
    check(ps_history_load(&loaded, TEST_FILE) ==
              PS_HISTORYFILE_OK &&
          loaded.count == 3,
          "Carregar historico misto");
    check(has_id(&loaded, 0, ID1) &&
          has_id(&loaded, 1, ID2),
          "Preservar identificadores no historico misto");
    check(has_id(&loaded, 2, ""),
          "Preservar registo antigo durante transicao");
    printf("\n===== DEMONSTRACAO =====\n");
    printf("Formato: V2\n");
    printf("Registos: %zu\n", loaded.count);
    if (loaded.count == 3) {
        printf("Primeiro ID: %s\n",
               loaded.entries[0].match_id);
        printf("Segundo ID: %s\n",
               loaded.entries[1].match_id);
        printf("Terceiro registo: antigo, sem ID\n");
    }
    ps_history_free(&history);
    ps_history_free(&loaded);
    ps_history_free(&legacy);
    check(history.entries == NULL &&
          loaded.entries == NULL &&
          legacy.entries == NULL,
          "Libertar memoria");
    check(remove(TEST_FILE) == 0,
          "Remover historico de teste");
    check(remove(BAD_FILE) == 0,
          "Remover ficheiro de teste invalido");
    printf("\n===== RESULTADOS HISTORYFILE V2 =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}