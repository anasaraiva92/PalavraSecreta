#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "duosession.h"
#include "scorefile.h"
#include "historyfile.h"
#include "matchid.h"
#include "pending.h"
#include "scoretransaction.h"
static PsResultBuffer buffer;
static unsigned int passed = 0;
static unsigned int failed = 0;
static void check(int condition, const char *label)
{
    printf("%s: %s\n", condition ? "PASS" : "FAIL", label);
    if (condition) passed++;
    else failed++;
}
static const char *sp = "pontuacoes.txt";
static const char *hp = "historico.txt";
static const char *pp = "pendente.txt";
static const char *tp = "transacao.txt";
static unsigned long points(
    const PsScores *scores, const char *name)
{
    const PsScoreEntry *entry =
        ps_scores_find(scores, name);
    return entry ? entry->points : 0;
}
static int create_file(const char *path)
{
    FILE *file = fopen(path, "wb");
    if (!file) return 0;
    int ok = fputs("TESTE CONTROLADO\n", file) >= 0;
    if (fclose(file) != 0) ok = 0;
    return ok;
}
static PsDuoSessionResult run(
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    PsHistory *history,
    const char *commands,
    long *consumed)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    if (!input || !output) {
        if (input) fclose(input);
        if (output) fclose(output);
        return PS_DUOSESSION_INTERRUPTED;
    }
    fputs(commands, input);
    rewind(input);
    PsDuoSessionResult result = ps_duosession_run(
        input, output, session, display,
        scores, history, sp, hp, pp, tp, &buffer);
    if (consumed) *consumed = ftell(input);
    fclose(input);
    fclose(output);
    return result;
}
int main(void)
{
    PsDuoSession session = {0};
    PsDisplay display;
    PsHistory history;
    PsHistoryEntry pending;
    long consumed = -1;
    PsScores *scores = malloc(sizeof(*scores));
    PsScoreTransaction *transaction =
        malloc(sizeof(*transaction));
    if (!scores || !transaction) {
        free(scores);
        free(transaction);
        return 1;
    }
    ps_resultbuffer_init(&buffer);
    check(!buffer.occupied, "Buffer inicialmente vazio");
    ps_scores_init(scores);
    ps_history_init(&history);
    ps_display_init(&display);
    check(ps_display_set_mode(
        &display, PS_DISPLAY_ACCESSIBLE),
        "Selecionar modo acessivel");
    check(run(&session, &display, scores, &history,
        "Ana\nRita\n1\n"
        "casa\n2\ncasa\n1\n"
        "mesa\n2\nmesa\n1\n"
        "casa\n0\nsim\n0\n",
        NULL) == PS_DUOSESSION_FINISHED,
        "Concluir sessao de tres partidas");
    check(session.rounds_completed == 3,
        "Contabilizar tres partidas");
    check(session.victories[0] == 1,
        "Confirmar vitoria de Ana");
    check(session.victories[1] == 1,
        "Confirmar vitoria de Rita");
    check(session.chooser == 1 &&
        session.guesser == 0,
        "Confirmar alternancia final");
    check(!session.round_ready,
        "Nao deixar partida ativa");
    check(points(scores, "Ana") == 10,
        "Confirmar dez pontos de Ana");
    check(points(scores, "Rita") == 10,
        "Confirmar dez pontos de Rita");
    check(history.count == 3,
        "Guardar tres partidas");
    if (history.count == 3) {
        check(strcmp(history.entries[0].winner,
            "Rita") == 0,
            "Confirmar primeira vencedora");
        check(strcmp(history.entries[1].winner,
            "Ana") == 0,
            "Confirmar segunda vencedora");
        check(history.entries[2].result ==
            PS_GAME_ABANDONED,
            "Confirmar abandono");
        check(history.entries[2].points == 0,
            "Abandono sem pontos");
        check(history.entries[2].winner[0] == '\0',
            "Abandono sem vencedor");
    }
    check(ps_display_set_mode(
        &display, PS_DISPLAY_VISUAL),
        "Selecionar modo visual");
    check(run(&session, &display, scores, &history,
        "Ana\nRita\n1\n"
        "casa\n1\nz\n1\nx\n1\nq\n1\nv\n1\nb\n0\n",
        NULL) == PS_DUOSESSION_FINISHED,
        "Concluir sessao com derrota");
    check(points(scores, "Ana") == 20,
        "Atribuir pontos a quem escolheu");
    check(points(scores, "Rita") == 10,
        "Preservar pontos de Rita");
    check(history.count == 4,
        "Guardar quarta partida");
    check(ps_display_set_mode(
        &display, PS_DISPLAY_COMBINED),
        "Selecionar modo combinado");
    check(run(&session, &display, scores, &history,
        "Ana\nRita\n0\n", NULL) ==
        PS_DUOSESSION_CANCELLED,
        "Cancelar preparacao da sessao");
    check(history.count == 4,
        "Cancelamento nao cria registo");
    check(create_file(tp),
        "Criar transacao corrompida");
    consumed = -1;
    check(run(&session, &display, scores, &history,
        "Ana\nRita\n1\n", &consumed) ==
        PS_DUOSESSION_BLOCKED,
        "Bloquear transacao corrompida");
    check(consumed == 0,
        "Bloquear antes de pedir nomes");
    check(remove(tp) == 0,
        "Remover transacao de teste");
    check(create_file(pp),
        "Criar pendente corrompido");
    consumed = -1;
    check(run(&session, &display, scores, &history,
        "Ana\nRita\n1\n", &consumed) ==
        PS_DUOSESSION_BLOCKED,
        "Bloquear historico pendente");
    check(consumed == 0,
        "Nao consumir dados dos jogadores");
    check(remove(pp) == 0,
        "Remover pendente de teste");
    check(!buffer.occupied, "Buffer vazio apos sessoes normais");
    check(create_file("pontuacoes.txt.tmp"),
        "Criar temporario antes da partida");
    check(run(&session, &display, scores, &history,
        "Ana\nRita\n1\n"
        "casa\n2\ncasa\n1\n"
        "mesa\n2\nmesa\n0\n",
        NULL) == PS_DUOSESSION_BLOCKED,
        "Bloquear sessao perante temporario");
    check(session.rounds_completed == 0 && session.game.attempts == 0,
        "Bloquear antes de jogar primeira partida");
    check(history.count == 4 && points(scores, "Rita") == 10,
        "Preservar historico e pontos");
    check(!buffer.occupied, "Bloqueio nao cria resultado");
    check(ps_scoretransaction_load(transaction, tp) ==
        PS_SCORETRANSACTION_NOT_FOUND, "Bloqueio nao cria transacao");
    if (history.count != 4) return 1;
    PsHistoryEntry simulated = history.entries[0];
    simulated.match_id[0] = '\0';
    check(ps_history_assign_id(&simulated), "Novo UUID para resultado simulado");
    check(ps_scoretransaction_prepare(transaction, &simulated, scores),
        "Preparar transacao de resultado simulado");
    check(ps_resultbuffer_store_transaction(&buffer, transaction),
        "Conservar resultado simulado em memoria");
    consumed = -1;
    check(run(&session, &display, scores, &history,
        "Ana\nRita\n1\n", &consumed) == PS_DUOSESSION_BLOCKED,
        "Bloquear nova sessao com buffer ocupado");
    check(consumed == 0 && buffer.occupied,
        "Preservar resultado sem consumir nomes");
    check(!ps_resultbuffer_retry(&buffer, stdout, scores, &history,
        sp, hp, pp, tp), "Nova tentativa bloqueada pelo temporario");
    check(buffer.occupied && history.count == 4 && points(scores, "Rita") == 10,
        "Preservar resultado apos falha");
    check(remove("pontuacoes.txt.tmp") == 0,
        "Remover falha controlada");
    check(ps_resultbuffer_retry(&buffer, stdout, scores, &history,
        sp, hp, pp, tp), "Recuperar resultado simulado");
    check(!buffer.occupied, "Libertar buffer apos recuperacao");
    check(!ps_resultbuffer_retry(&buffer, stdout, scores, &history,
        sp, hp, pp, tp), "Impedir repeticao de resultado recuperado");
    check(history.count == 5,
        "Recuperar quinto registo");
    check(points(scores, "Rita") == 20,
        "Recuperar pontos de Rita");
    check(points(scores, "Ana") == 20,
        "Preservar pontos de Ana");
    check(run(&session, &display, scores, &history,
        "Ana\nRita\n1\n"
        "mesa\n2\nmesa\n0\n",
        NULL) == PS_DUOSESSION_FINISHED,
        "Iniciar nova sessao apos recuperacao");
    check(history.count == 6,
        "Confirmar seis partidas");
    check(points(scores, "Rita") == 30,
        "Confirmar trinta pontos de Rita");
    check(points(scores, "Ana") == 20,
        "Confirmar vinte pontos de Ana");
    for (size_t i = 0; i < history.count; i++) {
        check(ps_matchid_validate(
            history.entries[i].match_id),
            "Validar UUID");
        for (size_t j = i + 1; j < history.count; j++) {
            check(!ps_matchid_equal(
                history.entries[i].match_id,
                history.entries[j].match_id),
                "Confirmar UUID distintos");
        }
    }
    check(ps_scoretransaction_load(
        transaction, tp) ==
        PS_SCORETRANSACTION_NOT_FOUND,
        "Sem transacoes pendentes");
    check(ps_pending_load(&pending, pp) ==
        PS_PENDING_NOT_FOUND,
        "Sem historico pendente");
    ps_scores_init(scores);
    ps_history_free(&history);
    ps_history_init(&history);
    check(ps_scores_load(scores, sp) ==
        PS_SCOREFILE_OK,
        "Recarregar classificacao");
    check(ps_history_load(&history, hp) ==
        PS_HISTORYFILE_OK,
        "Recarregar historico");
    check(history.count == 6,
        "Confirmar seis registos permanentes");
    check(points(scores, "Ana") == 20 &&
        points(scores, "Rita") == 30,
        "Confirmar cinquenta pontos permanentes");
    printf("\n===== CLASSIFICACAO FINAL =====\n");
    printf("Ana: %lu pontos.\n", points(scores, "Ana"));
    printf("Rita: %lu pontos.\n", points(scores, "Rita"));
    ps_history_free(&history);
    free(scores);
    free(transaction);
    printf("\n===== RESULTADOS DUOSESSION =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}
