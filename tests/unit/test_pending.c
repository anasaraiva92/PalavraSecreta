#include "pending.h"
#include "matchid.h"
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
        "2026-11-28 11:30:00"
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
    int ok;
    if (!file) {
        return 0;
    }
    ok = fputs(text, file) != EOF;
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}
int main(int argc, char **argv)
{
    char pending[1024];
    char history_path[1024];
    char temporary[1024];
    PsHistory history;
    PsHistoryEntry first;
    PsHistoryEntry second;
    PsHistoryEntry loaded;
    PsHistoryEntry invalid;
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
    ps_history_init(&history);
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
    loaded = second;
    check(
        ps_pending_load(&loaded, pending) ==
            PS_PENDING_NOT_FOUND,
        "Detetar ausencia de partida pendente"
    );
    check(
        ps_historyrecovery_equal(&loaded, &second),
        "Ausencia preserva registo de destino"
    );
    check(
        ps_pending_save(&first, pending) ==
            PS_PENDING_OK,
        "Guardar primeira partida pendente"
    );
    check(
        exists(pending),
        "Confirmar ficheiro pendente"
    );
    check(
        ps_pending_load(&loaded, pending) ==
            PS_PENDING_OK,
        "Carregar partida pendente"
    );
    check(
        ps_historyrecovery_equal(&loaded, &first),
        "Preservar todos os campos e UUID"
    );
    check(
        ps_pending_save(&first, pending) ==
            PS_PENDING_OK,
        "Repetir gravacao da mesma partida"
    );
    check(
        ps_pending_save(&second, pending) ==
            PS_PENDING_EXISTS,
        "Impedir substituicao por outra partida"
    );
    check(
        ps_pending_remove(&second, pending) ==
            PS_PENDING_CONFLICT,
        "Impedir eliminacao da partida errada"
    );
    check(
        ps_pending_load(&loaded, pending) ==
            PS_PENDING_OK &&
        ps_historyrecovery_equal(&loaded, &first),
        "Preservar partida original"
    );
    check(
        ps_pending_recover(
            &history,
            pending,
            pending
        ) == PS_PENDING_INVALID,
        "Rejeitar caminhos identicos"
    );
    check(
        write_text(temporary, "PROTEGIDO"),
        "Criar colisao controlada"
    );
    check(
        ps_pending_recover(
            &history,
            pending,
            history_path
        ) == PS_PENDING_ERROR,
        "Detetar falha de recuperacao"
    );
    check(
        exists(pending),
        "Preservar pendente apos falha"
    );
    check(
        history.count == 0,
        "Preservar historico em memoria"
    );
    check(
        exists(temporary),
        "Preservar temporario preexistente"
    );
    check(
        remove(temporary) == 0,
        "Remover colisao controlada"
    );
    check(
        ps_pending_recover(
            &history,
            pending,
            history_path
        ) == PS_PENDING_OK,
        "Recuperar partida pendente"
    );
    check(
        history.count == 1,
        "Confirmar uma partida recuperada"
    );
    check(
        !exists(pending),
        "Eliminar pendente apos recuperacao"
    );
    check(
        ps_historyrecovery_equal(
            &history.entries[0],
            &first
        ),
        "Preservar identidade recuperada"
    );
    check(
        ps_pending_save(&first, pending) ==
            PS_PENDING_OK,
        "Simular pendente ja registado"
    );
    check(
        ps_pending_recover(
            &history,
            pending,
            history_path
        ) == PS_PENDING_OK,
        "Reconhecer partida ja recuperada"
    );
    check(
        history.count == 1,
        "Recuperacao nao duplica partidas"
    );
    check(
        !exists(pending),
        "Limpar pendente ja registado"
    );
    invalid = first;
    invalid.points = 0;
    check(
        ps_pending_save(&invalid, pending) ==
            PS_PENDING_OK,
        "Preparar conflito de identidade"
    );
    check(
        ps_pending_recover(
            &history,
            pending,
            history_path
        ) == PS_PENDING_CONFLICT,
        "Detetar UUID com conteudo diferente"
    );
    check(
        exists(pending),
        "Preservar pendente em conflito"
    );
    check(
        history.count == 1,
        "Conflito nao altera historico"
    );
    check(
        ps_pending_remove(&invalid, pending) ==
            PS_PENDING_OK,
        "Remover conflito de teste"
    );
    check(
        ps_pending_save(&second, pending) ==
            PS_PENDING_OK,
        "Guardar segunda partida"
    );
    ps_history_free(&history);
    ps_history_init(&history);
    check(
        ps_pending_recover(
            &history,
            pending,
            history_path
        ) == PS_PENDING_OK,
        "Recuperar apos reinicializar memoria"
    );
    check(
        history.count == 2,
        "Preservar duas partidas permanentes"
    );
    check(
        !exists(pending),
        "Confirmar ausencia de pendentes"
    );
    check(
        ps_history_find_id(
            &history,
            second.match_id
        ) != NULL,
        "Pesquisar segunda identidade"
    );
    invalid = first;
    invalid.match_id[0] = '\0';
    check(
        ps_pending_save(&invalid, pending) ==
            PS_PENDING_INVALID,
        "Rejeitar partida sem UUID"
    );
    check(
        ps_pending_save(NULL, pending) ==
            PS_PENDING_INVALID,
        "Rejeitar registo nulo"
    );
    check(
        ps_pending_save(&first, NULL) ==
            PS_PENDING_INVALID,
        "Rejeitar caminho nulo"
    );
    check(
        ps_pending_save(&first, "") ==
            PS_PENDING_INVALID,
        "Rejeitar caminho vazio"
    );
    check(
        ps_pending_load(NULL, pending) ==
            PS_PENDING_INVALID,
        "Rejeitar destino nulo"
    );
    check(
        ps_pending_remove(NULL, pending) ==
            PS_PENDING_INVALID,
        "Rejeitar eliminacao sem identidade"
    );
    check(
        ps_pending_recover(
            NULL,
            pending,
            history_path
        ) == PS_PENDING_INVALID,
        "Rejeitar historico nulo"
    );
    check(
        write_text(pending, "INVALIDO\n"),
        "Criar pendente corrompido"
    );
    loaded = second;
    check(
        ps_pending_load(&loaded, pending) ==
            PS_PENDING_INVALID,
        "Detetar pendente corrompido"
    );
    check(
        ps_historyrecovery_equal(&loaded, &second),
        "Corrupcao preserva destino"
    );
    check(
        ps_pending_save(&first, pending) ==
            PS_PENDING_INVALID,
        "Impedir substituicao de pendente corrompido"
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
        ps_pending_remove(&first, pending) ==
            PS_PENDING_NOT_FOUND,
        "Detetar eliminacao de pendente inexistente"
    );
    check(
        ps_pending_recover(
            &history,
            pending,
            history_path
        ) == PS_PENDING_NOT_FOUND,
        "Detetar ausencia de recuperacao necessaria"
    );
    printf("\n===== HISTORICO RECUPERADO =====\n");
    for (size_t i = 0; i < history.count; ++i) {
        printf(
            "%s. %lu pontos. UUID: %s\n",
            history.entries[i].player,
            history.entries[i].points,
            history.entries[i].match_id
        );
    }
    ps_history_free(&history);
    check(
        history.count == 0 &&
        history.entries == NULL,
        "Libertar memoria"
    );
    check(
        remove(history_path) == 0,
        "Remover historico de teste"
    );
    printf("\n===== RESULTADOS PENDING =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}