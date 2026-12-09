#include "scoretransaction.h"
#include "scorefile.h"
#include "matchid.h"
#include <stdio.h>
#include <string.h>
static PsScores scores;
static PsScores loaded_scores;
static PsScoreTransaction first;
static PsScoreTransaction second;
static PsScoreTransaction loaded;
static PsScoreTransaction modified;
static unsigned int passed;
static unsigned int failed;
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
    const char *player,
    const char *identifier
)
{
    memset(entry, 0, sizeof(*entry));
    strcpy(entry->timestamp, "2026-11-28 11:40:00");
    strcpy(entry->player, player);
    strcpy(entry->winner, player);
    strcpy(entry->secret, "casa");
    strcpy(entry->match_id, identifier);
    entry->mode = PS_HISTORY_SOLO;
    entry->category = PS_CATEGORY_ALL;
    entry->difficulty = PS_UI_EASY;
    entry->result = PS_GAME_WON;
    entry->attempts = 1;
    entry->word_attempts = 1;
    entry->points = 10;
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
static int append_text(
    const char *path,
    const char *text
)
{
    FILE *file = fopen(path, "ab");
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
int main(void)
{
    const char *path = "transaction.txt";
    PsHistoryEntry entry;
    PsHistoryEntry other;
    const PsScoreEntry *player;
    ps_scores_init(&scores);
    ps_scores_init(&loaded_scores);
    check(
        make_entry(
            &entry,
            "João",
            "11111111-1111-4111-8111-111111111111"
        ),
        "Construir partida competitiva"
    );
    check(
        make_entry(
            &other,
            "Rita",
            "22222222-2222-4222-8222-222222222222"
        ),
        "Construir segunda partida"
    );
    check(
        ps_scores_record_win(&scores, "João"),
        "Preparar pontuacao anterior"
    );
    check(
        ps_scores_record_win(&scores, "Ana"),
        "Preparar outro jogador"
    );
    check(
        ps_scoretransaction_prepare(
            &first, &entry, &scores
        ),
        "Preparar primeira transacao"
    );
    check(
        ps_scoretransaction_validate(&first),
        "Validar primeira transacao"
    );
    check(
        ps_scoretransaction_prepare(
            &second, &other, &scores
        ),
        "Preparar segunda transacao"
    );
    check(
        ps_scoretransaction_validate(&second),
        "Validar segunda transacao"
    );
    check(
        !ps_scoretransaction_equal(&first, &second),
        "Distinguir transacoes"
    );
    check(
        ps_scoretransaction_equal(&first, &first),
        "Reconhecer mesma transacao"
    );
    player = ps_scores_find(&scores, "João");
    check(
        player && player->points == 10,
        "Preparacao nao atribui pontos"
    );
    player = ps_scores_find(
        &first.transition.after,
        "João"
    );
    check(
        player && player->points == 20,
        "Reconstruir pontuacao posterior"
    );
    loaded = second;
    check(
        ps_scoretransaction_load(&loaded, path) ==
            PS_SCORETRANSACTION_NOT_FOUND,
        "Detetar ausencia de transacao"
    );
    check(
        ps_scoretransaction_equal(&loaded, &second),
        "Ausencia preserva destino"
    );
    check(
        ps_scoretransaction_save(&first, path) ==
            PS_SCORETRANSACTION_OK,
        "Guardar transacao em disco"
    );
    check(
        exists(path),
        "Confirmar ficheiro permanente"
    );
    check(
        !exists("transaction.txt.tmp"),
        "Eliminar temporario apos sucesso"
    );
    memset(&loaded, 0, sizeof(loaded));
    check(
        ps_scoretransaction_load(&loaded, path) ==
            PS_SCORETRANSACTION_OK,
        "Recarregar transacao"
    );
    check(
        ps_scoretransaction_equal(&loaded, &first),
        "Preservar todos os campos"
    );
    check(
        ps_matchid_equal(
            loaded.entry.match_id,
            first.entry.match_id
        ),
        "Preservar UUID"
    );
    check(
        ps_scoretransition_state(
            &loaded.transition,
            &scores
        ) == PS_SCORETRANSITION_BEFORE,
        "Reconhecer estado anterior recuperado"
    );
    check(
        ps_scoretransition_state(
            &loaded.transition,
            &first.transition.after
        ) == PS_SCORETRANSITION_AFTER,
        "Reconhecer estado posterior recuperado"
    );
    check(
        ps_scoretransaction_save(&first, path) ==
            PS_SCORETRANSACTION_OK,
        "Repetir gravacao da mesma transacao"
    );
    check(
        ps_scoretransaction_save(&second, path) ==
            PS_SCORETRANSACTION_EXISTS,
        "Impedir substituicao por outra transacao"
    );
    check(
        ps_scoretransaction_remove(&second, path) ==
            PS_SCORETRANSACTION_EXISTS,
        "Impedir eliminacao da transacao errada"
    );
    check(
        ps_scoretransaction_load(&loaded, path) ==
            PS_SCORETRANSACTION_OK &&
        ps_scoretransaction_equal(&loaded, &first),
        "Preservar transacao original"
    );
    check(
        ps_scores_save(&scores, "scores.txt") ==
            PS_SCOREFILE_OK,
        "Guardar classificacao anterior"
    );
    check(
        ps_scores_load(&loaded_scores, "scores.txt") ==
            PS_SCOREFILE_OK,
        "Recarregar classificacao anterior"
    );
    check(
        ps_scoretransition_state(
            &loaded.transition,
            &loaded_scores
        ) == PS_SCORETRANSITION_BEFORE,
        "Comparar classificacao anterior em disco"
    );
    check(
        ps_scores_save(
            &first.transition.after,
            "scores.txt"
        ) == PS_SCOREFILE_OK,
        "Simular classificacao posterior"
    );
    check(
        ps_scores_load(&loaded_scores, "scores.txt") ==
            PS_SCOREFILE_OK,
        "Recarregar classificacao posterior"
    );
    check(
        ps_scoretransition_state(
            &loaded.transition,
            &loaded_scores
        ) == PS_SCORETRANSITION_AFTER,
        "Reconhecer pontos anteriormente atribuidos"
    );
    check(
        ps_scoretransaction_remove(&first, path) ==
            PS_SCORETRANSACTION_OK,
        "Eliminar transacao identificada"
    );
    check(
        !exists(path),
        "Confirmar eliminacao"
    );
    check(
        ps_scoretransaction_remove(&first, path) ==
            PS_SCORETRANSACTION_NOT_FOUND,
        "Reconhecer transacao ja eliminada"
    );
    check(
        write_text(
            "transaction.txt.tmp",
            "PROTEGIDO"
        ),
        "Criar temporario preexistente"
    );
    check(
        ps_scoretransaction_save(&first, path) ==
            PS_SCORETRANSACTION_IO_ERROR,
        "Detetar colisao de temporario"
    );
    check(
        exists("transaction.txt.tmp"),
        "Preservar temporario preexistente"
    );
    check(
        !exists(path),
        "Nao publicar transacao incompleta"
    );
    check(
        remove("transaction.txt.tmp") == 0,
        "Remover colisao de teste"
    );
    check(
        ps_scoretransaction_save(&second, path) ==
            PS_SCORETRANSACTION_OK,
        "Guardar segunda transacao"
    );
    check(
        append_text(path, "EXTRA\n"),
        "Simular conteudo adicional invalido"
    );
    loaded = first;
    check(
        ps_scoretransaction_load(&loaded, path) ==
            PS_SCORETRANSACTION_INVALID,
        "Rejeitar conteudo adicional"
    );
    check(
        ps_scoretransaction_equal(&loaded, &first),
        "Corrupcao preserva destino"
    );
    check(
        ps_scoretransaction_save(&first, path) ==
            PS_SCORETRANSACTION_INVALID,
        "Impedir substituicao de transacao corrompida"
    );
    check(
        ps_scoretransaction_remove(&second, path) ==
            PS_SCORETRANSACTION_INVALID,
        "Impedir eliminacao de transacao corrompida"
    );
    check(
        exists(path),
        "Preservar ficheiro corrompido"
    );
    check(
        remove(path) == 0,
        "Remover corrupcao de teste"
    );
    check(
        write_text(path, "INVALIDO\n"),
        "Criar assinatura invalida"
    );
    check(
        ps_scoretransaction_load(&loaded, path) ==
            PS_SCORETRANSACTION_INVALID,
        "Rejeitar assinatura invalida"
    );
    check(
        remove(path) == 0,
        "Remover assinatura invalida"
    );
    check(
        write_text(
            path,
            PS_SCORETRANSACTION_SIGNATURE "\n"
        ),
        "Criar transacao truncada"
    );
    check(
        ps_scoretransaction_load(&loaded, path) ==
            PS_SCORETRANSACTION_INVALID,
        "Rejeitar transacao truncada"
    );
    check(
        remove(path) == 0,
        "Remover transacao truncada"
    );
    modified = first;
    modified.entry.match_id[0] = '\0';
    check(
        !ps_scoretransaction_validate(&modified),
        "Rejeitar transacao sem UUID"
    );
    check(
        ps_scoretransaction_save(&modified, path) ==
            PS_SCORETRANSACTION_INVALID,
        "Impedir gravacao sem UUID"
    );
    modified = first;
    modified.entry.points = 0;
    check(
        !ps_scoretransaction_validate(&modified),
        "Rejeitar transacao sem pontos"
    );
    modified = first;
    modified.entry.mode = PS_HISTORY_TRAINING;
    check(
        !ps_scoretransaction_validate(&modified),
        "Rejeitar treino competitivo"
    );
    modified = first;
    modified.transition.after.entries[0].points += 10;
    modified.transition.after.entries[0].wins++;
    check(
        !ps_scoretransaction_validate(&modified),
        "Rejeitar transicao com pontos excessivos"
    );
    check(
        !ps_scoretransaction_prepare(
            &modified, NULL, &scores
        ),
        "Rejeitar partida nula"
    );
    check(
        !ps_scoretransaction_prepare(
            &modified, &entry, NULL
        ),
        "Rejeitar classificacao nula"
    );
    check(
        !ps_scoretransaction_prepare(
            NULL, &entry, &scores
        ),
        "Rejeitar destino nulo"
    );
    check(
        ps_scoretransaction_save(NULL, path) ==
            PS_SCORETRANSACTION_INVALID,
        "Rejeitar transacao nula"
    );
    check(
        ps_scoretransaction_save(&first, NULL) ==
            PS_SCORETRANSACTION_INVALID,
        "Rejeitar caminho nulo"
    );
    check(
        ps_scoretransaction_save(&first, "") ==
            PS_SCORETRANSACTION_INVALID,
        "Rejeitar caminho vazio"
    );
    check(
        ps_scoretransaction_load(NULL, path) ==
            PS_SCORETRANSACTION_INVALID,
        "Rejeitar carregamento sem destino"
    );
    check(
        !exists(path),
        "Validacoes nao criam ficheiros"
    );
    check(
        ps_scoretransaction_save(
            &first,
            "missing/transaction.txt"
        ) == PS_SCORETRANSACTION_IO_ERROR,
        "Detetar pasta inexistente"
    );
    check(
        ps_scoretransaction_save(&first, path) ==
            PS_SCORETRANSACTION_OK,
        "Guardar transacao final"
    );
    memset(&loaded, 0, sizeof(loaded));
    check(
        ps_scoretransaction_load(&loaded, path) ==
            PS_SCORETRANSACTION_OK,
        "Recuperar transacao apos limpar memoria"
    );
    check(
        ps_scoretransaction_equal(&loaded, &first),
        "Confirmar identidade e estados recuperados"
    );
    printf("\n===== DEMONSTRACAO =====\n");
    printf("UUID: %s\n", loaded.entry.match_id);
    printf("Vencedor: %s\n", loaded.entry.winner);
    player = ps_scores_find(
        &loaded.transition.before,
        loaded.entry.winner
    );
    if (player) {
        printf("Pontos anteriores: %lu\n", player->points);
    }
    player = ps_scores_find(
        &loaded.transition.after,
        loaded.entry.winner
    );
    if (player) {
        printf("Pontos esperados: %lu\n", player->points);
    }
    check(
        ps_scoretransaction_remove(&loaded, path) ==
            PS_SCORETRANSACTION_OK,
        "Eliminar transacao final"
    );
    check(
        remove("scores.txt") == 0,
        "Remover classificacao de teste"
    );
    printf("\n===== RESULTADOS SCORETRANSACTION =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}