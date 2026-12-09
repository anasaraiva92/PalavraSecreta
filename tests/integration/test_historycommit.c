#include "historycommit.h"
#include "historyfile.h"
#include "historymigration.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned int passed = 0;
static unsigned int failed = 0;
static void check(int condition, const char *label)
{
    if (condition) {
        ++passed;
        printf("PASS: %s\n", label);
    } else {
        ++failed;
        printf("FAIL: %s\n", label);
    }
}
static int make_entry(
    PsHistoryEntry *entry,
    const char *name,
    const char *identifier
)
{
    memset(entry, 0, sizeof(*entry));
    strcpy(
        entry->timestamp,
        "2026-11-28 11:35:00"
    );
    entry->mode = PS_HISTORY_SOLO;
    strcpy(entry->player, name);
    strcpy(entry->winner, name);
    entry->category = PS_CATEGORY_ALL;
    entry->difficulty = PS_UI_EASY;
    strcpy(entry->secret, "casa");
    entry->result = PS_GAME_WON;
    entry->attempts = 1;
    entry->word_attempts = 1;
    entry->points = 10;
    strcpy(entry->match_id, identifier);
    return ps_history_validate(entry);
}
static int exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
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
    int result;
    if (!file) {
        return 0;
    }
    result = fputs(text, file) != EOF;
    if (fclose(file) != 0) {
        result = 0;
    }
    return result;
}
int main(int argc, char **argv)
{
    char pending[1024];
    char history_path[1024];
    char temporary[1024];
    char pending_temp[1024];
    PsHistory history;
    PsHistory disk;
    PsHistory legacy;
    PsHistoryEntry first;
    PsHistoryEntry second;
    PsHistoryEntry third;
    PsHistoryEntry loaded;
    PsHistoryEntry invalid;
    FILE *output;
    int n;
    if (argc != 2) {
        return 2;
    }
    n = snprintf(
        pending,
        sizeof(pending),
        "%s/pending.txt",
        argv[1]
    );
    if (n < 0 || (size_t)n >= sizeof(pending)) {
        return 2;
    }
    n = snprintf(
        history_path,
        sizeof(history_path),
        "%s/history.txt",
        argv[1]
    );
    if (n < 0 || (size_t)n >= sizeof(history_path)) {
        return 2;
    }
    n = snprintf(
        temporary,
        sizeof(temporary),
        "%s.tmp",
        history_path
    );
    if (n < 0 || (size_t)n >= sizeof(temporary)) {
        return 2;
    }
    n = snprintf(
        pending_temp,
        sizeof(pending_temp),
        "%s.tmp",
        pending
    );
    if (n < 0 || (size_t)n >= sizeof(pending_temp)) {
        return 2;
    }
    output = tmpfile();
    if (!output) {
        return 2;
    }
    ps_history_init(&history);
    ps_history_init(&disk);
    ps_history_init(&legacy);
    check(
        make_entry(
            &first,
            "João",
            "11111111-1111-4111-8111-111111111111"
        ),
        "Construir primeira partida"
    );
    check(
        make_entry(
            &second,
            "Rita",
            "22222222-2222-4222-8222-222222222222"
        ),
        "Construir segunda partida"
    );
    check(
        make_entry(
            &third,
            "Ana",
            "33333333-3333-4333-8333-333333333333"
        ),
        "Construir terceira partida"
    );
    check(
        !exists(history_path),
        "Historico inicialmente inexistente"
    );
    check(
        !exists(pending),
        "Pendente inicialmente inexistente"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &first,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_SAVED,
        "Guardar primeira partida protegida"
    );
    check(
        history.count == 1,
        "Confirmar primeiro registo"
    );
    check(
        exists(history_path),
        "Confirmar historico permanente"
    );
    check(
        !exists(pending),
        "Eliminar pendente apos sucesso"
    );
    check(
        ps_history_load(&disk, history_path) ==
            PS_HISTORYFILE_OK,
        "Recarregar historico"
    );
    check(
        disk.count == 1 &&
        ps_historyrecovery_equal(
            &disk.entries[0],
            &first
        ),
        "Preservar todos os campos"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &first,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_SAVED,
        "Repetir gravacao da mesma identidade"
    );
    check(
        history.count == 1,
        "Repeticao nao duplica partida"
    );
    check(
        !exists(pending),
        "Repeticao nao deixa pendente"
    );
    check(
        write_text(temporary, "PROTEGIDO"),
        "Criar falha controlada do historico"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &second,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_PENDING,
        "Detetar partida pendente"
    );
    check(
        history.count == 1,
        "Falha preserva historico em memoria"
    );
    check(
        exists(pending),
        "Preservar partida em disco"
    );
    check(
        ps_pending_load(&loaded, pending) ==
            PS_PENDING_OK,
        "Carregar partida pendente"
    );
    check(
        ps_historyrecovery_equal(
            &loaded,
            &second
        ),
        "Preservar identidade durante falha"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &third,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_BLOCKED,
        "Bloquear outra partida"
    );
    check(
        ps_pending_load(&loaded, pending) ==
            PS_PENDING_OK &&
        ps_historyrecovery_equal(
            &loaded,
            &second
        ),
        "Nao substituir pendente anterior"
    );
    check(
        exists(temporary),
        "Preservar temporario preexistente"
    );
    check(
        remove(temporary) == 0,
        "Remover falha controlada"
    );
    ps_history_free(&history);
    ps_history_init(&history);
    check(
        ps_pending_recover(
            &history,
            pending,
            history_path
        ) == PS_PENDING_OK,
        "Recuperar apos reinicializacao"
    );
    check(
        history.count == 2,
        "Preservar duas partidas"
    );
    check(
        !exists(pending),
        "Eliminar pendente recuperado"
    );
    check(
        ps_history_find_id(
            &history,
            second.match_id
        ) != NULL,
        "Pesquisar identidade recuperada"
    );
    check(
        write_text(pending_temp, "PROTEGIDO"),
        "Criar falha de protecao inicial"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &third,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_ERROR,
        "Detetar falha ao guardar pendente"
    );
    check(
        history.count == 2,
        "Falha inicial nao altera historico"
    );
    check(
        !exists(pending),
        "Nao criar pendente incompleto"
    );
    check(
        exists(pending_temp),
        "Preservar temporario do pendente"
    );
    check(
        remove(pending_temp) == 0,
        "Remover falha inicial"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &third,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_SAVED,
        "Guardar terceira partida"
    );
    check(
        history.count == 3,
        "Confirmar tres partidas"
    );
    invalid = first;
    invalid.points = 0;
    check(
        ps_historycommit_save(
            output,
            &history,
            &invalid,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_PENDING,
        "Detetar conflito de identidade"
    );
    check(
        history.count == 3,
        "Conflito preserva historico"
    );
    check(
        ps_pending_load(&loaded, pending) ==
            PS_PENDING_OK &&
        ps_historyrecovery_equal(
            &loaded,
            &invalid
        ),
        "Preservar pendente em conflito"
    );
    check(
        ps_pending_remove(&invalid, pending) ==
            PS_PENDING_OK,
        "Remover conflito de teste"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &first,
            history_path,
            history_path
        ) == PS_HISTORYCOMMIT_INVALID,
        "Rejeitar caminhos identicos"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &first,
            temporary,
            history_path
        ) == PS_HISTORYCOMMIT_INVALID,
        "Rejeitar colisao com temporario"
    );
    invalid = first;
    invalid.match_id[0] = '\0';
    check(
        ps_historycommit_save(
            output,
            &history,
            &invalid,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_INVALID,
        "Rejeitar partida sem UUID"
    );
    check(
        ps_history_add(&legacy, &invalid),
        "Preparar historico antigo"
    );
    check(
        ps_historycommit_save(
            output,
            &legacy,
            &third,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_INVALID,
        "Exigir migracao do historico antigo"
    );
    check(
        !exists(pending),
        "Validacao nao cria pendente"
    );
    check(
        ps_historycommit_save(
            NULL,
            &history,
            &first,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_INVALID,
        "Rejeitar saida nula"
    );
    check(
        ps_historycommit_save(
            output,
            NULL,
            &first,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_INVALID,
        "Rejeitar historico nulo"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            NULL,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_INVALID,
        "Rejeitar partida nula"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &first,
            "",
            history_path
        ) == PS_HISTORYCOMMIT_INVALID,
        "Rejeitar caminho vazio"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &first,
            pending,
            NULL
        ) == PS_HISTORYCOMMIT_INVALID,
        "Rejeitar caminho nulo"
    );
    check(
        write_text(pending, "INVALIDO\n"),
        "Preparar pendente corrompido"
    );
    check(
        ps_historycommit_save(
            output,
            &history,
            &third,
            pending,
            history_path
        ) == PS_HISTORYCOMMIT_ERROR,
        "Proteger pendente corrompido"
    );
    check(
        exists(pending),
        "Preservar ficheiro corrompido"
    );
    check(
        remove(pending) == 0,
        "Remover corrupcao de teste"
    );
    check(
        ps_history_load(&disk, history_path) ==
            PS_HISTORYFILE_OK,
        "Recarregar historico final"
    );
    check(
        disk.count == 3,
        "Confirmar tres partidas permanentes"
    );
    check(
        disk.count == 3 &&
        ps_historyrecovery_equal(
            &disk.entries[0],
            &first
        ) &&
        ps_historyrecovery_equal(
            &disk.entries[1],
            &second
        ) &&
        ps_historyrecovery_equal(
            &disk.entries[2],
            &third
        ),
        "Preservar identidades e conteudos finais"
    );
    printf("\n===== HISTORICO FINAL =====\n");
    for (size_t i = 0; i < disk.count; ++i) {
        printf(
            "Partida %zu: %s. %lu pontos.\n",
            i + 1,
            disk.entries[i].player,
            disk.entries[i].points
        );
        printf(
            "UUID: %s\n",
            disk.entries[i].match_id
        );
    }
    printf("\n===== MENSAGENS DA APLICACAO =====\n");
    rewind(output);
    {
        int character;
        while ((character = fgetc(output)) != EOF) {
            putchar(character);
        }
    }
    fclose(output);
    ps_history_free(&history);
    ps_history_free(&disk);
    ps_history_free(&legacy);
    check(
        history.count == 0 &&
        disk.count == 0 &&
        legacy.count == 0,
        "Libertar memoria"
    );
    check(
        remove(history_path) == 0,
        "Remover historico de teste"
    );
    printf("\n===== RESULTADOS HISTORYCOMMIT =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}