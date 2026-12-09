#include "solocommit.h"
#include "scorefile.h"
#include "historyfile.h"
#include "matchid.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "round.h"
static PsResultBuffer buffer;
static unsigned int passed = 0;
static unsigned int failed = 0;
static const char *score_path = "scores.txt";
static const char *history_path = "history.txt";
static const char *pending_path = "pending.txt";
static const char *transaction_path = "transaction.txt";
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
static int prepare(
    PsSoloSession *session,
    const char *player,
    int training
)
{
    memset(session, 0, sizeof(*session));
    if (strlen(player) >= sizeof(session->player)) {
        return 0;
    }
    strcpy(session->player, player);
    session->category = PS_CATEGORY_ALL;
    session->difficulty = PS_UI_EASY;
    return ps_game_init(
        &session->game,
        "casa",
        5,
        3,
        training
    );
}
static PsSoloCommitResult play(
    PsSoloSession *session,
    PsDisplay *display,
    PsScores *scores,
    PsHistory *history,
    const char *commands
)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    PsSoloCommitResult result =
        PS_SOLOCOMMIT_ERROR;
    if (!input || !output) {
        if (input) {
            fclose(input);
        }
        if (output) {
            fclose(output);
        }
        return result;
    }
    fputs(commands, input);
    rewind(input);
    result = ps_solocommit_play(
        input,
        output,
        session,
        display,
        scores,
        history,
        score_path,
        history_path,
        pending_path,
        transaction_path, &buffer
    );
    fclose(input);
    fclose(output);
    return result;
}
/* Simulate a finished result at the persistence boundary, after preflight. */
static PsSoloCommitResult simulate_pending(PsSoloSession *session,
    PsScores *scores, PsHistory *history, int win)
{
    PsHistoryEntry entry;
    static PsScoreTransaction tx;
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    PsDisplay display;
    int played;
    if (!input || !output) {
        if (input) fclose(input);
        if (output) fclose(output);
        return PS_SOLOCOMMIT_ERROR;
    }
    ps_display_init(&display);
    fputs(win ? "2\ncasa\n" : "0\nsim\n", input);
    rewind(input);
    played = ps_round_play_display(input, output, &session->game, &display);
    fclose(input);
    fclose(output);
    if (!played || session->game.state != (win ? PS_GAME_WON : PS_GAME_ABANDONED))
        return PS_SOLOCOMMIT_ERROR;
    if (!ps_history_from_solo(&entry, session, time(NULL), win ? 10 : 0) ||
        !ps_history_assign_id(&entry)) return PS_SOLOCOMMIT_ERROR;
    if (win) {
        if (!ps_scoretransaction_prepare(&tx, &entry, scores) ||
            !ps_resultbuffer_store_transaction(&buffer, &tx)) return PS_SOLOCOMMIT_ERROR;
        return ps_transactioncommit_execute(stdout, scores, history, &tx,
            score_path, history_path, transaction_path) == PS_TRANSACTIONCOMMIT_PENDING
            ? PS_SOLOCOMMIT_PENDING : PS_SOLOCOMMIT_ERROR;
    }
    if (!ps_resultbuffer_store_history(&buffer, &entry)) return PS_SOLOCOMMIT_ERROR;
    return ps_historycommit_save(stdout, history, &entry, pending_path, history_path)
        == PS_HISTORYCOMMIT_PENDING ? PS_SOLOCOMMIT_PENDING : PS_SOLOCOMMIT_ERROR;
}
static int create_file(const char *path)
{
    FILE *file = fopen(path, "wb");
    if (!file) {
        return 0;
    }
    fputs("FICHEIRO DE TESTE\n", file);
    return fclose(file) == 0;
}
static unsigned long points(
    const PsScores *scores,
    const char *player
)
{
    const PsScoreEntry *entry =
        ps_scores_find(scores, player);
    return entry ? entry->points : 0;
}
int main(void)
{
    PsScores *scores = malloc(sizeof(*scores));
    PsScoreTransaction *transaction =
        malloc(sizeof(*transaction));
    PsHistory history;
    PsHistoryEntry pending;
    PsSoloSession session;
    PsDisplay display;
    size_t i;
    size_t j;
    if (!scores || !transaction) {
        free(scores);
        free(transaction);
        return 1;
    }
    ps_resultbuffer_init(&buffer);
    ps_scores_init(scores);
    ps_history_init(&history);
    ps_display_init(&display);
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel"
    );
    check(
        prepare(&session, "João", 0),
        "Preparar primeira partida"
    );
    check(
        play(
            &session, &display, scores, &history,
            "2\ncasa\n"
        ) == PS_SOLOCOMMIT_SAVED,
        "Guardar primeira vitoria"
    );
    check(
        points(scores, "João") == 10,
        "Atribuir dez pontos"
    );
    check(
        history.count == 1,
        "Guardar primeira partida"
    );
    check(
        history.count == 1 &&
        history.entries[0].points == 10 &&
        history.entries[0].result == PS_GAME_WON,
        "Preservar resultado competitivo"
    );
    check(
        ps_scoretransaction_load(
            transaction,
            transaction_path
        ) == PS_SCORETRANSACTION_NOT_FOUND,
        "Eliminar transacao concluida"
    );
    check(
        play(
            &session, &display, scores, &history,
            "2\ncasa\n"
        ) == PS_SOLOCOMMIT_NOT_PLAYED,
        "Impedir repeticao de partida terminada"
    );
    check(
        points(scores, "João") == 10 &&
        history.count == 1,
        "Repeticao nao duplica dados"
    );
    check(
        prepare(&session, "João", 0),
        "Preparar segunda vitoria"
    );
    check(
        create_file("scores.txt.tmp"),
        "Criar falha controlada dos pontos"
    );
    check(play(&session, &display, scores, &history, "2\ncasa\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear antes da partida com temporario");
    check(session.game.state == PS_GAME_PLAYING && session.game.attempts == 0 && !buffer.occupied,
        "Bloqueio preserva partida e buffer vazio");
    check(simulate_pending(&session, scores, &history, 1) == PS_SOLOCOMMIT_PENDING,
        "Preservar vitoria com pontos pendentes (simulado)");
    check(buffer.occupied && ps_matchid_validate(buffer.entry.match_id), "Resultado e UUID em memoria");
    check(
        points(scores, "João") == 10,
        "Preservar pontuacao anterior"
    );
    check(
        history.count == 1,
        "Preservar historico anterior"
    );
    check(
        ps_scoretransaction_load(
            transaction,
            transaction_path
        ) == PS_SCORETRANSACTION_OK,
        "Confirmar transacao pendente"
    );
    check(
        prepare(&session, "Rita", 0),
        "Preparar partida durante pendencia"
    );
    check(
        play(
            &session, &display, scores, &history,
            "2\ncasa\n"
        ) == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear partida durante transacao"
    );
    check(
        session.game.state == PS_GAME_PLAYING &&
        session.game.attempts == 0,
        "Bloqueio impede execucao da partida"
    );
    check(
        remove("scores.txt.tmp") == 0,
        "Remover falha controlada dos pontos"
    );
    check(
        ps_resultbuffer_retry(&buffer, stdout, scores, &history,
            score_path, history_path, pending_path, transaction_path) == 1 && !buffer.occupied,
        "Recuperar segunda vitoria"
    );
    check(
        points(scores, "João") == 20 &&
        history.count == 2,
        "Recuperar pontos uma unica vez"
    );
    check(
        ps_display_set_mode(
            &display, PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        create_file("history.txt.tmp"),
        "Criar falha controlada do historico"
    );
    check(play(&session, &display, scores, &history, "2\ncasa\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear antes da partida com temporario");
    check(session.game.state == PS_GAME_PLAYING && session.game.attempts == 0 && !buffer.occupied,
        "Bloqueio preserva partida e buffer vazio");
    check(simulate_pending(&session, scores, &history, 1) == PS_SOLOCOMMIT_PENDING,
        "Preservar vitoria com historico pendente (simulado)");
    check(buffer.occupied && ps_matchid_validate(buffer.entry.match_id), "Resultado e UUID em memoria");
    check(
        points(scores, "Rita") == 10,
        "Confirmar pontos ja atribuidos"
    );
    check(
        history.count == 2,
        "Preservar historico anterior a recuperacao"
    );
    check(
        remove("history.txt.tmp") == 0,
        "Remover falha controlada do historico"
    );
    ps_scores_init(scores);
    ps_history_free(&history);
    ps_history_init(&history);
    check(
        ps_scores_load(scores, score_path) ==
            PS_SCOREFILE_OK,
        "Recarregar classificacao apos reinicio"
    );
    check(
        ps_history_load(&history, history_path) ==
            PS_HISTORYFILE_OK,
        "Recarregar historico apos reinicio"
    );
    check(
        ps_resultbuffer_retry(&buffer, stdout, scores, &history,
            score_path, history_path, pending_path, transaction_path) == 1 && !buffer.occupied,
        "Recuperar terceira vitoria apos reinicio"
    );
    check(
        points(scores, "Rita") == 10 &&
        history.count == 3,
        "Recuperacao nao duplica pontos"
    );
    check(
        prepare(&session, "Ana", 0),
        "Preparar derrota"
    );
    check(
        play(
            &session, &display, scores, &history,
            "1\nb\n1\nd\n1\nf\n1\ng\n1\nh\n"
        ) == PS_SOLOCOMMIT_SAVED,
        "Guardar derrota competitiva"
    );
    check(
        session.game.state == PS_GAME_LOST,
        "Confirmar derrota"
    );
    check(
        points(scores, "Ana") == 0 &&
        history.count == 4 &&
        history.entries[3].points == 0,
        "Derrota nao atribui pontos"
    );
    check(
        ps_display_set_mode(
            &display, PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );
    check(
        prepare(&session, "Luís", 0),
        "Preparar abandono"
    );
    check(
        create_file("history.txt.tmp"),
        "Criar falha do historico sem pontos"
    );
    check(play(&session, &display, scores, &history, "0\nsim\n") == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear antes da partida com temporario");
    check(session.game.state == PS_GAME_PLAYING && session.game.attempts == 0 && !buffer.occupied,
        "Bloqueio preserva partida e buffer vazio");
    check(simulate_pending(&session, scores, &history, 0) == PS_SOLOCOMMIT_PENDING,
        "Preservar abandono pendente (simulado)");
    check(buffer.occupied && ps_matchid_validate(buffer.entry.match_id), "Resultado e UUID em memoria");
    check(
        ps_pending_load(
            &pending, pending_path
        ) == PS_PENDING_OK,
        "Carregar abandono pendente"
    );
    check(
        pending.result == PS_GAME_ABANDONED &&
        pending.points == 0,
        "Preservar abandono sem pontos"
    );
    check(
        prepare(&session, "Ana", 0),
        "Preparar partida com historico pendente"
    );
    check(
        play(
            &session, &display, scores, &history,
            "2\ncasa\n"
        ) == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear partida com historico pendente"
    );
    check(
        session.game.attempts == 0,
        "Preservar partida bloqueada"
    );
    check(
        remove("history.txt.tmp") == 0,
        "Remover falha do abandono"
    );
    check(
        ps_resultbuffer_retry(&buffer, stdout, scores, &history,
            score_path, history_path, pending_path, transaction_path) == 1 && !buffer.occupied,
        "Recuperar abandono"
    );
    check(
        history.count == 5 &&
        points(scores, "Luís") == 0,
        "Confirmar abandono recuperado"
    );
    check(
        play(
            &session, &display, scores, &history,
            "2\ncasa\n"
        ) == PS_SOLOCOMMIT_SAVED,
        "Realizar partida anteriormente bloqueada"
    );
    check(
        points(scores, "Ana") == 10 &&
        history.count == 6,
        "Confirmar quarta vitoria"
    );
    check(
        prepare(&session, "Ana", 1),
        "Preparar modalidade de treino"
    );
    check(
        play(
            &session, &display, scores, &history,
            "2\ncasa\n"
        ) == PS_SOLOCOMMIT_NOT_PLAYED,
        "Rejeitar treino no modulo competitivo"
    );
    check(
        session.game.attempts == 0,
        "Treino rejeitado nao foi executado"
    );
    check(
        prepare(&session, "Ana", 0),
        "Preparar teste de corrupcao"
    );
    check(
        create_file(transaction_path),
        "Criar transacao corrompida"
    );
    check(
        play(
            &session, &display, scores, &history,
            "2\ncasa\n"
        ) == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear perante transacao corrompida"
    );
    check(
        session.game.attempts == 0,
        "Corrupcao impede inicio da partida"
    );
    check(
        remove(transaction_path) == 0,
        "Remover corrupcao de teste"
    );
    check(
        create_file(pending_path),
        "Criar historico pendente corrompido"
    );
    check(
        play(
            &session, &display, scores, &history,
            "2\ncasa\n"
        ) == PS_SOLOCOMMIT_BLOCKED,
        "Bloquear perante pendente corrompido"
    );
    check(
        remove(pending_path) == 0,
        "Remover pendente corrompido de teste"
    );
    check(
        ps_solocommit_play(
            stdin, stdout,
            &session, &display,
            scores, &history,
            score_path, history_path,
            history_path, transaction_path, &buffer
        ) == PS_SOLOCOMMIT_INVALID,
        "Rejeitar caminhos identicos"
    );
    check(
        ps_solocommit_play(
            stdin, stdout,
            &session, &display,
            scores, &history,
            score_path, history_path,
            "scores.txt.tmp", transaction_path, &buffer
        ) == PS_SOLOCOMMIT_INVALID,
        "Rejeitar colisao com temporario"
    );
    check(
        ps_solocommit_play(
            NULL, stdout,
            &session, &display,
            scores, &history,
            score_path, history_path,
            pending_path, transaction_path, &buffer
        ) == PS_SOLOCOMMIT_INVALID,
        "Rejeitar entrada nula"
    );
    check(
        history.count == 6,
        "Confirmar seis partidas finais"
    );
    for (i = 0; i < history.count; ++i) {
        check(
            ps_matchid_validate(
                history.entries[i].match_id
            ),
            "Validar UUID permanente"
        );
        for (j = i + 1; j < history.count; ++j) {
            check(
                !ps_matchid_equal(
                    history.entries[i].match_id,
                    history.entries[j].match_id
                ),
                "Confirmar identidades distintas"
            );
        }
    }
    ps_scores_init(scores);
    ps_history_free(&history);
    ps_history_init(&history);
    check(
        ps_scores_load(scores, score_path) ==
            PS_SCOREFILE_OK,
        "Recarregar classificacao final"
    );
    check(
        ps_history_load(&history, history_path) ==
            PS_HISTORYFILE_OK,
        "Recarregar historico final"
    );
    check(
        history.count == 6,
        "Preservar seis partidas permanentes"
    );
    check(
        points(scores, "João") == 20 &&
        points(scores, "Rita") == 10 &&
        points(scores, "Ana") == 10 &&
        points(scores, "Luís") == 0,
        "Confirmar quarenta pontos competitivos"
    );
    check(
        ps_scoretransaction_load(
            transaction, transaction_path
        ) == PS_SCORETRANSACTION_NOT_FOUND,
        "Confirmar ausencia de transacoes"
    );
    check(
        ps_pending_load(
            &pending, pending_path
        ) == PS_PENDING_NOT_FOUND,
        "Confirmar ausencia de partidas pendentes"
    );
    printf("\n===== CLASSIFICACAO FINAL =====\n");
    for (i = 0; i < scores->count; ++i) {
        printf(
            "%s: %lu pontos, %lu %s.\n",
            scores->entries[i].name,
            scores->entries[i].points,
            scores->entries[i].wins,
            scores->entries[i].wins == 1
                ? "vitória"
                : "vitórias"
        );
    }
    printf("\n===== HISTORICO FINAL =====\n");
    for (i = 0; i < history.count; ++i) {
        printf(
            "%s. %s. %lu pontos.\nUUID: %s\n",
            history.entries[i].player,
            ps_history_result_name(
                history.entries[i].result
            ),
            history.entries[i].points,
            history.entries[i].match_id
        );
    }
    ps_history_free(&history);
    free(transaction);
    free(scores);
    check(
        remove(score_path) == 0,
        "Remover classificacao de teste"
    );
    check(
        remove(history_path) == 0,
        "Remover historico de teste"
    );
    printf("\n===== RESULTADOS SOLOCOMMIT =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}
