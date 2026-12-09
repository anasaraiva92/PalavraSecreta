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
static int create_file(const char *path)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (!file) return 0;
    ok = fputs("TESTE CONTROLADO\n", file) >= 0;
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
static int report_empty(
    const PsStartupRecoveryReport *report)
{
    return report->migrated == 0 &&
           report->transaction_recovered == 0 &&
           report->history_recovered == 0;
}
int main(void)
{
    PsScores *scores = malloc(sizeof(*scores));
    PsScoreTransaction *transaction =
        malloc(sizeof(*transaction));
    PsHistory history;
    PsHistoryEntry legacy;
    PsHistoryEntry competitive;
    PsHistoryEntry training;
    PsHistoryEntry extra;
    PsStartupRecoveryReport report;
    if (!scores || !transaction) {
        free(scores);
        free(transaction);
        return 1;
    }
    ps_scores_init(scores);
    ps_history_init(&history);
    puts("\n===== PRIMEIRO ARRANQUE =====");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Arranque sem ficheiros");
    check(scores->count == 0,
        "Classificacao inicialmente vazia");
    check(history.count == 0,
        "Historico inicialmente vazio");
    check(report_empty(&report),
        "Sem recuperacoes iniciais");
    check(!exists(sp) && !exists(hp),
        "Nao criar ficheiros desnecessarios");
    puts("\n===== MIGRACAO =====");
    check(make_entry(&legacy, "Ana", 1),
        "Preparar registo antigo");
    legacy.match_id[0] = '\0';
    check(ps_history_add(&history, &legacy),
        "Adicionar registo sem UUID");
    check(ps_history_save(&history, hp) ==
        PS_HISTORYFILE_OK,
        "Guardar historico antigo");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Migrar historico no arranque");
    check(report.migrated == 1,
        "Migrar exatamente um registo");
    check(history.count == 1,
        "Preservar registo antigo");
    check(history.count == 1 &&
        ps_matchid_validate(
            history.entries[0].match_id),
        "Atribuir UUID valido");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Segundo arranque apos migracao");
    check(report_empty(&report),
        "Nao repetir migracao");
    check(history.count == 1,
        "Nao duplicar registo migrado");
    puts("\n===== TRANSACAO COMPETITIVA =====");
    check(make_entry(&competitive, "Rita", 0),
        "Preparar partida competitiva");
    check(ps_scoretransaction_prepare(
        transaction, &competitive, scores),
        "Preparar transacao");
    check(ps_scoretransaction_save(
        transaction, tp) ==
        PS_SCORETRANSACTION_OK,
        "Guardar transacao pendente");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar transacao no arranque");
    check(report.transaction_recovered == 1,
        "Identificar recuperacao competitiva");
    check(report.history_recovered == 0,
        "Nao indicar recuperacao independente");
    check(points(scores, "Rita") == 10,
        "Recuperar dez pontos");
    check(history.count == 2,
        "Recuperar registo competitivo");
    check(!exists(tp),
        "Remover transacao concluida");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Reiniciar apos transacao");
    check(points(scores, "Rita") == 10,
        "Nao duplicar pontuacao");
    check(history.count == 2,
        "Nao duplicar partida competitiva");
    puts("\n===== RECUPERACAO DE TREINO =====");
    check(make_entry(&training, "Ana", 1),
        "Preparar treino");
    check(ps_pending_save(&training, pp) ==
        PS_PENDING_OK,
        "Guardar treino pendente");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar treino no arranque");
    check(report.history_recovered == 1,
        "Identificar recuperacao do historico");
    check(report.transaction_recovered == 0,
        "Treino sem transacao competitiva");
    check(history.count == 3,
        "Guardar terceiro registo");
    check(points(scores, "Ana") == 0,
        "Treino sem pontos");
    check(points(scores, "Rita") == 10,
        "Preservar pontuacao competitiva");
    check(!exists(pp),
        "Remover pendente concluido");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Reiniciar apos treino");
    check(history.count == 3,
        "Nao duplicar treino");
    puts("\n===== FICHEIROS CORROMPIDOS =====");
    check(create_file(tp),
        "Criar transacao corrompida");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear transacao corrompida");
    check(exists(tp),
        "Preservar transacao corrompida");
    check(history.count == 3 &&
        points(scores, "Rita") == 10,
        "Preservar dados em memoria");
    check(remove(tp) == 0,
        "Remover transacao de teste");
    check(create_file(pp),
        "Criar pendente corrompido");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear pendente corrompido");
    check(exists(pp),
        "Preservar pendente corrompido");
    check(remove(pp) == 0,
        "Remover pendente de teste");
    puts("\n===== OPERACOES SIMULTANEAS =====");
    check(make_entry(&extra, "Rita", 0),
        "Preparar segunda partida competitiva");
    check(ps_scoretransaction_prepare(
        transaction, &extra, scores),
        "Preparar segunda transacao");
    check(ps_scoretransaction_save(
        transaction, tp) ==
        PS_SCORETRANSACTION_OK,
        "Guardar segunda transacao");
    check(ps_pending_save(&training, pp) ==
        PS_PENDING_OK,
        "Guardar segundo tipo de pendente");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear dois tipos de pendentes");
    check(exists(tp) && exists(pp),
        "Preservar ambos os pendentes");
    check(report_empty(&report),
        "Nao recuperar arbitrariamente");
    check(points(scores, "Rita") == 10,
        "Nao alterar pontos durante bloqueio");
    check(remove(pp) == 0,
        "Remover pendente controlado");
    puts("\n===== FALHA DE GRAVACAO =====");
    check(create_file("pontuacoes.txt.tmp"),
        "Simular falha de gravacao");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear recuperacao incompleta");
    check(exists(tp),
        "Preservar transacao recuperavel");
    check(exists("pontuacoes.txt.tmp"),
        "Preservar temporario existente");
    check(points(scores, "Rita") == 10,
        "Preservar classificacao em memoria");
    check(history.count == 3,
        "Preservar historico em memoria");
    check(remove("pontuacoes.txt.tmp") == 0,
        "Remover falha controlada");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_RECOVERED,
        "Recuperar apos resolver falha");
    check(points(scores, "Rita") == 20,
        "Recuperar segunda vitoria");
    check(history.count == 4,
        "Guardar quarta partida");
    puts("\n===== PENDENTE INCOMPATIVEL =====");
    check(ps_pending_save(&extra, pp) ==
        PS_PENDING_OK,
        "Criar pendente com pontos");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Rejeitar pontos fora da transacao");
    check(exists(pp),
        "Preservar pendente incompativel");
    check(remove(pp) == 0,
        "Remover pendente controlado");
    puts("\n===== FICHEIROS TEMPORARIOS =====");
    check(create_file("transacao.txt.tmp"),
        "Criar temporario abandonado");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear temporario transacional");
    check(exists("transacao.txt.tmp"),
        "Nao eliminar temporario");
    check(remove("transacao.txt.tmp") == 0,
        "Remover temporario de teste");
    check(create_file("historico.txt.tmp"),
        "Criar temporario de historico");
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_BLOCKED,
        "Bloquear temporario de historico");
    check(exists("historico.txt.tmp"),
        "Preservar temporario de historico");
    check(remove("historico.txt.tmp") == 0,
        "Remover temporario controlado");
    puts("\n===== VALIDACAO DOS CAMINHOS =====");
    check(ps_startuprecovery_run(
        stdout, scores, &history,
        sp, sp, pp, tp, &report) ==
        PS_STARTUPRECOVERY_INVALID,
        "Rejeitar caminhos iguais");
    check(ps_startuprecovery_run(
        stdout, scores, &history,
        sp, hp, sp, tp, &report) ==
        PS_STARTUPRECOVERY_INVALID,
        "Rejeitar pendente igual a pontuacoes");
    check(ps_startuprecovery_run(
        stdout, scores, &history,
        sp, hp, pp, hp, &report) ==
        PS_STARTUPRECOVERY_INVALID,
        "Rejeitar transacao igual ao historico");
    check(ps_startuprecovery_run(
        stdout, scores, &history,
        sp, hp, pp, "pontuacoes.txt.tmp",
        &report) == PS_STARTUPRECOVERY_INVALID,
        "Rejeitar colisao com temporario");
    check(ps_startuprecovery_run(
        stdout, scores, &history,
        NULL, hp, pp, tp, &report) ==
        PS_STARTUPRECOVERY_INVALID,
        "Rejeitar caminho nulo");
    puts("\n===== ARRANQUE FINAL =====");
    ps_scores_init(scores);
    ps_history_free(&history);
    ps_history_init(&history);
    check(run(scores, &history, &report) ==
        PS_STARTUPRECOVERY_READY,
        "Carregar dados permanentes");
    check(report_empty(&report),
        "Sem recuperacoes adicionais");
    check(history.count == 4,
        "Confirmar quatro registos permanentes");
    check(points(scores, "Rita") == 20,
        "Confirmar vinte pontos permanentes");
    check(points(scores, "Ana") == 0,
        "Confirmar treino sem pontos");
    check(!exists(tp) && !exists(pp),
        "Confirmar ausencia de pendentes");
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
    free(scores);
    free(transaction);
    printf("\n===== RESULTADOS STARTUPRECOVERY =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}