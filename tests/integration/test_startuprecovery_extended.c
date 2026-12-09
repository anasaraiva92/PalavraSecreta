#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "startuprecovery.h"
#include "scorefile.h"
#include "historyfile.h"
#include "matchid.h"
static unsigned int passed = 0;
static unsigned int failed = 0;
static const char *sp = "pontuacoes.txt";
static const char *hp = "historico.txt";
static const char *pp = "pendente.txt";
static const char *tp = "transacao.txt";
static void check(int condition, const char *label)
{
    printf("%s: %s\n",
        condition ? "PASS" : "FAIL", label);
    if (condition) passed++;
    else failed++;
}
static int corrupt(const char *path)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (!file) return 0;
    ok = fputs("FICHEIRO CORROMPIDO\n", file) >= 0;
    if (fclose(file) != 0) ok = 0;
    return ok;
}
static int exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    fclose(file);
    return 1;
}
static int is_corrupt(const char *path)
{
    FILE *file = fopen(path, "rb");
    char line[128];
    int ok;
    if (!file) return 0;
    ok = fgets(line, sizeof(line), file) != NULL &&
         strcmp(line, "FICHEIRO CORROMPIDO\n") == 0;
    fclose(file);
    return ok;
}
static unsigned long points(
    const PsScores *scores,
    const char *name)
{
    const PsScoreEntry *entry =
        ps_scores_find(scores, name);
    return entry ? entry->points : 0;
}
static int make_entry(
    PsHistoryEntry *entry,
    const char *name,
    int training)
{
    memset(entry, 0, sizeof(*entry));
    strcpy(entry->timestamp,
        "2026-11-28 12:00:00");
    strcpy(entry->player, name);
    strcpy(entry->winner, name);
    strcpy(entry->secret, "casa");
    entry->mode = training
        ? PS_HISTORY_TRAINING
        : PS_HISTORY_SOLO;
    entry->category = PS_CATEGORY_GENERAL;
    entry->difficulty = PS_UI_EASY;
    entry->result = PS_GAME_WON;
    entry->attempts = 1;
    entry->word_attempts = 1;
    entry->points = training ? 0UL : 10UL;
    return ps_history_assign_id(entry) &&
           ps_history_validate(entry);
}
static PsStartupRecoveryResult run(
    PsScores *scores,
    PsHistory *history,
    PsStartupRecoveryReport *report)
{
    return ps_startuprecovery_run(
        stdout, scores, history,
        sp, hp, pp, tp, report);
}
static void reset_memory(
    PsScores *scores,
    PsHistory *history)
{
    ps_scores_init(scores);
    ps_history_free(history);
    ps_history_init(history);
}
int main(void)
{
    PsScores *scores = malloc(sizeof(*scores));
    PsScores *disk = malloc(sizeof(*disk));
    PsScoreTransaction *transaction =
        malloc(sizeof(*transaction));
    PsHistory history;
    PsHistory disk_history;
    PsHistoryEntry first;
    PsHistoryEntry second;
    PsHistoryEntry training;
    PsHistoryEntry legacy;
    PsStartupRecoveryReport report;
    if (!scores || !disk || !transaction) {
        free(scores);
        free(disk);
        free(transaction);
        return 1;
    }
    ps_scores_init(scores);
    ps_scores_init(disk);
    ps_history_init(&history);
    ps_history_init(&disk_history);
    puts("\n===== PREPARACAO =====");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Arranque inicial");
    check(make_entry(&first, "Ana", 0),
        "Preparar primeira partida");
    check(ps_scoretransaction_prepare(
        transaction, &first, scores),
        "Preparar primeira transacao");
    check(ps_scoretransaction_save(
        transaction, tp) ==
        PS_SCORETRANSACTION_OK,
        "Guardar primeira transacao");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar primeira partida");
    check(points(scores, "Ana") == 10,
        "Ana com dez pontos");
    check(history.count == 1,
        "Historico com uma partida");
    puts("\n===== PONTUACOES CORROMPIDAS =====");
    check(corrupt(sp),
        "Corromper pontuacoes de teste");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear pontuacoes corrompidas");
    check(is_corrupt(sp),
        "Preservar ficheiro corrompido");
    check(points(scores, "Ana") == 10,
        "Preservar pontuacao em memoria");
    check(history.count == 1,
        "Preservar historico em memoria");
    check(ps_scores_save(scores, sp) ==
        PS_SCOREFILE_OK,
        "Restaurar pontuacoes de teste");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Arrancar apos restauracao");
    puts("\n===== HISTORICO CORROMPIDO =====");
    check(corrupt(hp),
        "Corromper historico de teste");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear historico corrompido");
    check(is_corrupt(hp),
        "Preservar historico corrompido");
    check(history.count == 1,
        "Preservar registo em memoria");
    check(points(scores, "Ana") == 10,
        "Preservar classificacao");
    check(ps_history_save(&history, hp) ==
        PS_HISTORYFILE_OK,
        "Restaurar historico de teste");
    puts("\n===== BLOQUEIO ANTECIPADO =====");
    check(make_entry(&second, "Rita", 0),
        "Preparar segunda partida");
    check(ps_scoretransaction_prepare(
        transaction, &second, scores),
        "Preparar segunda transacao");
    check(ps_scoretransaction_save(
        transaction, tp) ==
        PS_SCORETRANSACTION_OK,
        "Guardar segunda transacao");
    check(corrupt("historico.txt.tmp"),
        "Simular falha no historico");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear antes de recuperar");
    check(exists(tp),
        "Preservar transacao pendente");
    check(exists("historico.txt.tmp"),
        "Preservar temporario");
    check(points(scores, "Rita") == 0,
        "Nao substituir memoria apos falha");
    check(history.count == 1,
        "Preservar historico em memoria");
    check(ps_scores_load(disk, sp) ==
        PS_SCOREFILE_OK,
        "Carregar pontuacoes do disco");
    check(points(disk, "Rita") == 0,
        "Pontuacao em disco preservada antes da recuperacao");
    check(ps_history_load(&disk_history, hp) ==
        PS_HISTORYFILE_OK,
        "Carregar historico do disco");
    check(disk_history.count == 1,
        "Segunda partida ainda nao registada");
    check(remove("historico.txt.tmp") == 0,
        "Resolver falha controlada");
    reset_memory(scores, &history);
    check(scores->count == 0 &&
        history.count == 0,
        "Simular reinicio completo");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar transacao apos reinicio");
    check(report.transaction_recovered == 1,
        "Identificar transacao recuperada");
    check(points(scores, "Rita") == 10,
        "Nao duplicar pontos ja guardados");
    check(points(scores, "Ana") == 10,
        "Preservar pontos anteriores");
    check(history.count == 2,
        "Recuperar segundo registo");
    check(!exists(tp),
        "Remover transacao concluida");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Reiniciar novamente");
    check(points(scores, "Rita") == 10 &&
        history.count == 2,
        "Confirmar recuperacao idempotente");
    puts("\n===== TRANSACAO JA CONCLUIDA =====");
    check(ps_scoretransaction_save(
        transaction, tp) ==
        PS_SCORETRANSACTION_OK,
        "Simular diario ainda existente");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar transacao ja aplicada");
    check(points(scores, "Rita") == 10,
        "Nao repetir atribuicao de pontos");
    check(history.count == 2,
        "Nao duplicar historico");
    check(!exists(tp),
        "Limpar diario concluido");
    puts("\n===== CONFLITO DE PONTUACOES =====");
    check(make_entry(&first, "Ana", 0),
        "Preparar terceira partida");
    check(ps_scoretransaction_prepare(
        transaction, &first, scores),
        "Preparar terceira transacao");
    check(ps_scoretransaction_save(
        transaction, tp) ==
        PS_SCORETRANSACTION_OK,
        "Guardar terceira transacao");
    *disk = *scores;
    check(ps_scores_record_win(disk, "Rita"),
        "Criar classificacao incompatível");
    check(ps_scores_save(disk, sp) ==
        PS_SCOREFILE_OK,
        "Guardar classificacao incompatível");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear conflito de pontuacoes");
    check(exists(tp),
        "Preservar transacao em conflito");
    check(points(scores, "Ana") == 10 &&
        points(scores, "Rita") == 10,
        "Preservar memoria perante conflito");
    check(ps_scores_load(disk, sp) ==
        PS_SCOREFILE_OK,
        "Recarregar classificacao em conflito");
    check(points(disk, "Rita") == 20,
        "Nao sobrescrever classificacao em conflito");
    check(ps_scores_save(scores, sp) ==
        PS_SCOREFILE_OK,
        "Restaurar classificacao de teste");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar apos resolver conflito");
    check(points(scores, "Ana") == 20,
        "Ana com vinte pontos");
    check(history.count == 3,
        "Historico com tres partidas");
    puts("\n===== MIGRACAO COM PENDENTE =====");
    check(make_entry(&legacy, "Ana", 1),
        "Preparar registo antigo");
    legacy.match_id[0] = '\0';
    check(ps_history_add(&history, &legacy),
        "Adicionar registo sem identificador");
    check(ps_history_save(&history, hp) ==
        PS_HISTORYFILE_OK,
        "Guardar historico misto");
    check(make_entry(&training, "Rita", 1),
        "Preparar treino pendente");
    check(ps_pending_save(&training, pp) ==
        PS_PENDING_OK,
        "Guardar treino pendente");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear migracao com pendente");
    check(report.migrated == 0,
        "Nao migrar automaticamente");
    check(exists(pp),
        "Preservar treino pendente");
    check(ps_history_load(&disk_history, hp) ==
        PS_HISTORYFILE_OK,
        "Consultar historico misto");
    check(disk_history.count == 4 &&
        disk_history.entries[3].match_id[0] == '\0',
        "Preservar registo antigo sem alteracoes");
    check(remove(pp) == 0,
        "Retirar pendente controlado");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Migrar apos resolver pendente");
    check(report.migrated == 1,
        "Migrar exatamente um registo");
    check(ps_pending_save(&training, pp) ==
        PS_PENDING_OK,
        "Reintroduzir treino de teste");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar treino apos migracao");
    check(history.count == 5,
        "Confirmar cinco partidas");
    puts("\n===== PENDENTE JA REGISTADO =====");
    check(ps_pending_save(&training, pp) ==
        PS_PENDING_OK,
        "Simular pendente ja registado");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar pendente repetido");
    check(history.count == 5,
        "Nao duplicar treino");
    check(!exists(pp),
        "Remover pendente concluido");
    puts("\n===== ARRANQUE FINAL =====");
    reset_memory(scores, &history);
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Arranque final sem pendentes");
    check(history.count == 5,
        "Confirmar cinco registos permanentes");
    check(points(scores, "Ana") == 20,
        "Confirmar vinte pontos de Ana");
    check(points(scores, "Rita") == 10,
        "Confirmar dez pontos de Rita");
    check(!exists(pp) && !exists(tp),
        "Confirmar ausencia de pendentes");
    check(report.migrated == 0 &&
        report.transaction_recovered == 0 &&
        report.history_recovered == 0,
        "Sem recuperacoes adicionais");
    for (size_t i = 0; i < history.count; i++) {
        check(ps_matchid_validate(
            history.entries[i].match_id),
            "Validar UUID permanente");
        for (size_t j = i + 1;
             j < history.count; j++) {
            check(!ps_matchid_equal(
                history.entries[i].match_id,
                history.entries[j].match_id),
                "Confirmar UUID distintos");
        }
    }
    printf("\n===== ESTADO FINAL =====\n");
    printf("Registos: %zu\n", history.count);
    printf("Ana: %lu pontos.\n",
        points(scores, "Ana"));
    printf("Rita: %lu pontos.\n",
        points(scores, "Rita"));
    ps_history_free(&history);
    ps_history_free(&disk_history);
    free(scores);
    free(disk);
    free(transaction);
    printf("\n===== RESULTADOS COMPLEMENTARES =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}