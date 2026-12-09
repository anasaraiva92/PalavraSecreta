#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "duoplay.h"
#include "round.h"
#include "duocommit.h"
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
    if (condition) {
        printf("PASS: %s\n", label);
        passed++;
    } else {
        printf("FAIL: %s\n", label);
        failed++;
    }
}
static const char *score_path = "pontuacoes.txt";
static const char *history_path = "historico.txt";
static const char *pending_path = "pendente.txt";
static const char *transaction_path = "transacao.txt";
static PsDuoCommitResult play(
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    PsHistory *history,
    const char *commands)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    if (!input || !output) {
        if (input) fclose(input);
        if (output) fclose(output);
        return PS_SOLOCOMMIT_ERROR;
    }
    fputs(commands, input);
    rewind(input);
    PsDuoCommitResult result = ps_duocommit_round(
        input, output, session, display,
        scores, history, score_path,
        history_path, pending_path,
        transaction_path, &buffer
    );
    fclose(input);
    fclose(output);
    return result;
}
static unsigned long points(
    const PsScores *scores,
    const char *name)
{
    const PsScoreEntry *entry =
        ps_scores_find(scores, name);
    return entry ? entry->points : 0;
}

static int create_file(const char *path)
{
    FILE *file = fopen(path, "wb");
    if (!file) return 0;
    fputs("TESTE CONTROLADO\n", file);
    return fclose(file) == 0;
}
/* Simulate a completed round separately from the persistence layer. */
static int finish_fixture(PsDuoSession *session, PsDisplay *display,
    PsScores *scores, const char *commands, PsScoreTransaction *transaction)
{
    PsHistoryEntry entry;
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    int ok = 0;
    if (input && output) {
        fputs(commands, input);
        rewind(input);
        if (ps_round_play_display(input, output, &session->game, display) &&
            ps_history_from_duo(&entry, &session->game,
                ps_duo_guesser(session), ps_duo_chooser(session),
                session->difficulty, time(NULL),
                session->game.state == PS_GAME_ABANDONED ? 0 : 10) &&
            ps_history_assign_id(&entry) && ps_duoplay_finish_round(session)) {
            if (entry.points)
                ok = ps_scoretransaction_prepare(transaction, &entry, scores) &&
                     ps_resultbuffer_store_transaction(&buffer, transaction);
            else
                ok = ps_resultbuffer_store_history(&buffer, &entry);
        }
    }
    if (input) fclose(input);
    if (output) fclose(output);
    return ok;
}
int main(void)
{
    PsDuoSession session = {0};
    PsDisplay display;
    PsHistory history;
    PsHistoryEntry pending;
    PsScores *scores = malloc(sizeof(*scores));
    PsScoreTransaction *transaction =
        malloc(sizeof(*transaction));
    if (!scores || !transaction) {
        free(scores);
        free(transaction);
        return 1;
    }
    ps_resultbuffer_init(&buffer);
    ps_scores_init(scores);
    ps_history_init(&history);
    ps_display_init(&display);
    check(ps_duo_init(
        &session, "Ana", "Rita", PS_UI_EASY),
        "Preparar jogadores");
    check(ps_display_set_mode(
        &display, PS_DISPLAY_ACCESSIBLE),
        "Selecionar modo acessivel");
    check(ps_duo_start_round(&session, "casa"),
        "Preparar primeira partida");
    check(create_file("pontuacoes.txt.tmp"),
        "Simular falha de gravacao dos pontos");
    check(play(&session, &display, scores, &history,
        "2\ncasa\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear antes de jogar com temporario");
    check(!buffer.occupied && session.game.attempts == 0 &&
        session.game.state == PS_GAME_PLAYING, "Preservar partida e buffer");
    check(finish_fixture(&session, &display, scores, "2\ncasa\n", transaction),
        "Simular resultado terminado em memoria");
    check(ps_transactioncommit_execute(stdout, scores, &history, transaction,
        score_path, history_path, transaction_path) == PS_TRANSACTIONCOMMIT_PENDING,
        "Preservar transacao competitiva pendente");
    check(points(scores, "Rita") == 0,
        "Falha nao atribui pontos");
    check(history.count == 0,
        "Preservar historico anterior");
    check(ps_scoretransaction_load(
        transaction, transaction_path) ==
        PS_SCORETRANSACTION_OK,
        "Confirmar transacao permanente");
    check(session.rounds_completed == 1,
        "Contabilizar partida terminada");
    check(session.victories[1] == 1,
        "Preservar vitoria na sessao");
    check(session.chooser == 1 &&
        session.guesser == 0,
        "Alternar papeis apos partida");
    check(ps_duo_start_round(&session, "mesa"),
        "Preparar segunda partida");
    check(play(&session, &display, scores, &history,
        "2\nmesa\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear partida durante transacao pendente");
    check(session.game.attempts == 0 &&
        session.game.state == PS_GAME_PLAYING,
        "Bloqueio preserva partida preparada");
    check(session.rounds_completed == 1,
        "Bloqueio nao contabiliza partida");
    check(remove("pontuacoes.txt.tmp") == 0,
        "Remover falha controlada");
    check(ps_resultbuffer_retry(&buffer, stdout, scores, &history,
        score_path, history_path, pending_path, transaction_path) == 1,
        "Recuperar primeira partida");
    check(points(scores, "Rita") == 10,
        "Recuperar dez pontos");
    check(history.count == 1,
        "Recuperar primeiro registo");
    check(create_file("historico.txt.tmp"),
        "Simular falha de gravacao do historico");
    check(play(&session, &display, scores, &history,
        "2\nmesa\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear antes de jogar com temporario");
    check(!buffer.occupied && session.game.attempts == 0 &&
        session.game.state == PS_GAME_PLAYING, "Preservar partida e buffer");
    check(finish_fixture(&session, &display, scores, "2\nmesa\n", transaction),
        "Simular resultado terminado em memoria");
    check(ps_transactioncommit_execute(stdout, scores, &history, transaction,
        score_path, history_path, transaction_path) == PS_TRANSACTIONCOMMIT_PENDING,
        "Preservar transacao competitiva pendente");
    check(points(scores, "Ana") == 10,
        "Confirmar pontos ja atribuidos");
    check(history.count == 1,
        "Preservar historico antes da recuperacao");
    check(session.rounds_completed == 2,
        "Contabilizar segunda partida");
    check(remove("historico.txt.tmp") == 0,
        "Remover falha do historico");
    /* Simulated restart: durable journal must exist before discarding RAM. */
    if (ps_scoretransaction_load(transaction, transaction_path) != PS_SCORETRANSACTION_OK) return 1;
    ps_resultbuffer_init(&buffer);
    ps_scores_init(scores);
    ps_history_free(&history);
    ps_history_init(&history);
    check(ps_scores_load(scores, score_path) ==
        PS_SCOREFILE_OK,
        "Recarregar pontos apos reinicio");
    check(ps_history_load(&history, history_path) ==
        PS_HISTORYFILE_OK,
        "Recarregar historico apos reinicio");
    check(ps_transactioncommit_recover(
        stdout, scores, &history,
        score_path, history_path,
        transaction_path) ==
        PS_TRANSACTIONCOMMIT_DONE,
        "Recuperar segunda partida apos reinicio");
    check(points(scores, "Ana") == 10 &&
        points(scores, "Rita") == 10,
        "Recuperacao nao duplica pontos");
    check(history.count == 2,
        "Recuperar segundo registo");
    check(ps_duo_start_round(&session, "casa"),
        "Preparar abandono");
    check(create_file("historico.txt.tmp"),
        "Simular falha durante abandono");
    check(play(&session, &display, scores, &history,
        "0\nsim\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear antes de jogar com temporario");
    check(!buffer.occupied && session.game.attempts == 0 &&
        session.game.state == PS_GAME_PLAYING, "Preservar partida e buffer");
    check(finish_fixture(&session, &display, scores, "0\nsim\n", transaction),
        "Simular resultado terminado em memoria");
    check(ps_historycommit_save(stdout, &history, &buffer.entry,
        pending_path, history_path) == PS_HISTORYCOMMIT_PENDING,
        "Preservar abandono pendente");
    check(ps_pending_load(
        &pending, pending_path) == PS_PENDING_OK,
        "Carregar abandono pendente");
    check(pending.points == 0 &&
        pending.result == PS_GAME_ABANDONED &&
        pending.winner[0] == '\0',
        "Preservar abandono sem vencedor");
    check(ps_duo_start_round(&session, "mesa"),
        "Preparar partida durante abandono pendente");
    check(play(&session, &display, scores, &history,
        "2\nmesa\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear partida perante historico pendente");
    check(session.game.attempts == 0,
        "Preservar partida bloqueada");
    check(remove("historico.txt.tmp") == 0,
        "Remover falha do abandono");
    check(ps_resultbuffer_retry(&buffer, stdout, scores, &history,
        score_path, history_path, pending_path, transaction_path) == 1,
        "Recuperar abandono");
    check(!buffer.occupied, "Limpar buffer apos recuperacao");
    check(history.count == 3,
        "Confirmar tres partidas recuperadas");
    check(points(scores, "Ana") == 10 &&
        points(scores, "Rita") == 10,
        "Abandono nao atribui pontos");
    check(create_file(transaction_path),
        "Criar transacao corrompida");
    check(play(&session, &display, scores, &history,
        "2\nmesa\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear perante transacao corrompida");
    check(remove(transaction_path) == 0,
        "Remover corrupcao de teste");
    check(create_file(pending_path),
        "Criar historico pendente corrompido");
    check(play(&session, &display, scores, &history,
        "2\nmesa\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear perante pendente corrompido");
    check(remove(pending_path) == 0,
        "Remover pendente corrompido");
    check(session.game.attempts == 0,
        "Corrupcao nao inicia partida");
    check(play(&session, &display, scores, &history,
        "2\nmesa\n") == PS_SOLOCOMMIT_SAVED,
        "Executar partida apos resolver pendencias");
    check(history.count == 4,
        "Confirmar quatro partidas finais");
    check(points(scores, "Ana") == 20 &&
        points(scores, "Rita") == 10,
        "Confirmar trinta pontos finais");
    check(session.rounds_completed == 4,
        "Confirmar quatro partidas na sessao");
    check(session.victories[0] == 2 &&
        session.victories[1] == 1,
        "Confirmar marcador final");
    for (size_t i = 0; i < history.count; i++) {
        check(ps_matchid_validate(
            history.entries[i].match_id),
            "Validar UUID permanente");
        for (size_t j = i + 1; j < history.count; j++) {
            check(!ps_matchid_equal(
                history.entries[i].match_id,
                history.entries[j].match_id),
                "Confirmar UUID distintos");
        }
    }
    check(ps_scoretransaction_load(
        transaction, transaction_path) ==
        PS_SCORETRANSACTION_NOT_FOUND,
        "Confirmar ausencia de transacoes pendentes");
    check(ps_pending_load(
        &pending, pending_path) ==
        PS_PENDING_NOT_FOUND,
        "Confirmar ausencia de historico pendente");
    ps_scores_init(scores);
    ps_history_free(&history);
    ps_history_init(&history);
    check(ps_scores_load(scores, score_path) ==
        PS_SCOREFILE_OK,
        "Recarregar classificacao final");
    check(ps_history_load(&history, history_path) ==
        PS_HISTORYFILE_OK,
        "Recarregar historico final");
    check(history.count == 4,
        "Preservar quatro partidas permanentes");
    check(points(scores, "Ana") == 20 &&
        points(scores, "Rita") == 10,
        "Preservar pontuacoes permanentes");
    printf("\n===== CLASSIFICACAO FINAL =====\n");
    for (size_t i = 0; i < scores->count; i++) {
        printf("%s: %lu pontos, %lu %s.\n",
            scores->entries[i].name,
            scores->entries[i].points,
            scores->entries[i].wins,
            scores->entries[i].wins == 1 ?
            "vitória" : "vitórias");
    }
    ps_history_free(&history);
    free(transaction);
    free(scores);
    check(remove(score_path) == 0,
        "Remover classificacao de teste");
    check(remove(history_path) == 0,
        "Remover historico de teste");
    printf("\n===== RESULTADOS DUOCOMMIT RECOVERY =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}
