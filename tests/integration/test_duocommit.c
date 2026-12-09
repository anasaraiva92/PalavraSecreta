#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
int main(void)
{
    PsDuoSession session = {0};
    PsDisplay display;
    PsHistory history;
    PsHistory loaded_history;
    PsScores *scores = calloc(1, sizeof(*scores));
    PsScores *loaded_scores = calloc(1, sizeof(*loaded_scores));
    if (!scores || !loaded_scores) {
        free(scores);
        free(loaded_scores);
        return 1;
    }
    ps_resultbuffer_init(&buffer);
    check(!buffer.occupied, "ResultBuffer inicialmente vazio");
    ps_scores_init(scores);
    ps_scores_init(loaded_scores);
    ps_history_init(&history);
    ps_history_init(&loaded_history);
    ps_display_init(&display);
    check(ps_display_set_mode(
        &display, PS_DISPLAY_ACCESSIBLE),
        "Selecionar modo acessivel");
    check(ps_duo_init(
        &session, "Ana", "Rita", PS_UI_EASY),
        "Preparar dois jogadores");
    check(session.chooser == 0 &&
          session.guesser == 1,
          "Confirmar papeis iniciais");
    check(ps_duo_start_round(&session, "casa"),
          "Preparar primeira partida");
    check(play(&session, &display, scores, &history,
         "2\ncasa\n") == PS_SOLOCOMMIT_SAVED,
          "Confirmar resultado da gravacao");
    check(!buffer.occupied, "ResultBuffer vazio apos operacao");
    check(session.game.state == PS_GAME_WON,
          "Vitoria de quem descobre");
    check(points(scores, "Rita") == 10,
          "Atribuir dez pontos a Rita");
    check(points(scores, "Ana") == 0,
          "Nao atribuir pontos a Ana");
    check(history.count == 1,
          "Guardar primeira partida");
    if (history.count == 1) {
        const PsHistoryEntry *entry =
            ps_history_at(&history, 0);
        check(strcmp(entry->winner, "Rita") == 0,
              "Preservar vencedora correta");
        check(entry->points == 10,
              "Preservar pontos no historico");
        check(entry->mode == PS_HISTORY_DUO,
              "Preservar modalidade dupla");
        check(ps_matchid_validate(entry->match_id),
              "Validar UUID da primeira partida");
    }
    check(session.rounds_completed == 1,
          "Contabilizar primeira partida");
    check(session.victories[1] == 1,
          "Atualizar marcador da sessao");
    check(session.chooser == 1 &&
          session.guesser == 0,
          "Alternar papeis");
    check(!session.round_ready,
          "Encerrar primeira partida");
    check(play(&session, &display, scores, &history,
         "2\ncasa\n") == PS_SOLOCOMMIT_NOT_PLAYED,
          "Confirmar resultado da gravacao");
    check(!buffer.occupied, "ResultBuffer vazio apos operacao");
    check(history.count == 1 &&
          points(scores, "Rita") == 10,
          "Impedir duplicacao da primeira partida");
    check(ps_display_set_mode(
        &display, PS_DISPLAY_VISUAL),
        "Selecionar modo visual");
    check(ps_duo_start_round(&session, "mesa"),
          "Preparar segunda partida");
    check(play(&session, &display, scores, &history,
         "1\nz\n1\nx\n1\nq\n1\nv\n1\nb\n") == PS_SOLOCOMMIT_SAVED,
          "Confirmar resultado da gravacao");
    check(!buffer.occupied, "ResultBuffer vazio apos operacao");
    check(session.game.state == PS_GAME_LOST,
          "Derrota de quem tenta descobrir");
    check(points(scores, "Rita") == 20,
          "Atribuir pontos a quem escolheu");
    check(points(scores, "Ana") == 0,
          "Nao atribuir pontos a quem perdeu");
    check(history.count == 2,
          "Guardar segunda partida");
    if (history.count == 2) {
        const PsHistoryEntry *entry =
            ps_history_at(&history, 1);
        check(strcmp(entry->winner, "Rita") == 0,
              "Identificar vencedora da segunda partida");
        check(entry->result == PS_GAME_LOST,
              "Preservar resultado de derrota");
        check(entry->points == 10,
              "Preservar pontos da vencedora");
    }
    check(session.rounds_completed == 2 &&
          session.victories[1] == 2,
          "Atualizar marcador da segunda partida");
    check(session.chooser == 0 &&
          session.guesser == 1,
          "Alternar novamente os papeis");
    check(ps_display_set_mode(
        &display, PS_DISPLAY_COMBINED),
        "Selecionar modo combinado");
    check(ps_duo_start_round(&session, "casa"),
          "Preparar terceira partida");
    check(play(&session, &display, scores, &history,
         "0\nsim\n") == PS_SOLOCOMMIT_SAVED,
          "Confirmar resultado da gravacao");
    check(!buffer.occupied, "ResultBuffer vazio apos operacao");
    check(session.game.state == PS_GAME_ABANDONED,
          "Confirmar abandono");
    check(points(scores, "Rita") == 20 &&
          points(scores, "Ana") == 0,
          "Abandono nao atribui pontos");
    check(history.count == 3,
          "Guardar abandono no historico");
    if (history.count == 3) {
        const PsHistoryEntry *entry =
            ps_history_at(&history, 2);
        check(entry->points == 0,
              "Preservar abandono sem pontos");
        check(entry->winner[0] == '\0',
              "Abandono sem vencedor");
        check(entry->result == PS_GAME_ABANDONED,
              "Preservar resultado de abandono");
    }
    check(session.rounds_completed == 3,
          "Contabilizar abandono na sessao");
    check(session.victories[0] == 0 &&
          session.victories[1] == 2,
          "Abandono nao altera vitorias");
    check(session.chooser == 1 &&
          session.guesser == 0,
          "Alternar papeis apos abandono");
    check(ps_duo_start_round(&session, "mesa"),
          "Preparar quarta partida");
    check(play(&session, &display, scores, &history,
         "2\nmesa\n") == PS_SOLOCOMMIT_SAVED,
          "Confirmar resultado da gravacao");
    check(!buffer.occupied, "ResultBuffer vazio apos operacao");
    check(session.game.state == PS_GAME_WON,
          "Confirmar vitoria de Ana");
    check(points(scores, "Ana") == 10,
          "Atribuir dez pontos a Ana");
    check(points(scores, "Rita") == 20,
          "Preservar pontuacao de Rita");
    check(history.count == 4,
          "Confirmar quatro partidas");
    check(session.rounds_completed == 4 &&
          session.victories[0] == 1 &&
          session.victories[1] == 2,
          "Confirmar marcador final");
    for (size_t i = 0; i < history.count; i++) {
        const PsHistoryEntry *a =
            ps_history_at(&history, i);
        check(ps_matchid_validate(a->match_id),
              "Validar UUID permanente");
        for (size_t j = i + 1; j < history.count; j++) {
            const PsHistoryEntry *b =
                ps_history_at(&history, j);
            check(!ps_matchid_equal(
                a->match_id, b->match_id),
                "Confirmar UUID distintos");
        }
    }
    check(ps_scores_load(
        loaded_scores, score_path) == PS_SCOREFILE_OK,
        "Recarregar classificacao permanente");
    check(points(loaded_scores, "Ana") == 10 &&
          points(loaded_scores, "Rita") == 20,
          "Confirmar trinta pontos permanentes");
    check(ps_history_load(
        &loaded_history, history_path) == PS_HISTORYFILE_OK,
        "Recarregar historico permanente");
    check(loaded_history.count == 4,
          "Confirmar quatro registos permanentes");
    PsScoreTransaction *transaction =
        malloc(sizeof(*transaction));
    if (transaction) {
        check(ps_scoretransaction_load(
            transaction, transaction_path) ==
            PS_SCORETRANSACTION_NOT_FOUND,
            "Confirmar ausencia de transacoes pendentes");
        free(transaction);
    } else {
        check(0, "Reservar memoria da transacao");
    }
    PsHistoryEntry pending;
    check(ps_pending_load(
        &pending, pending_path) == PS_PENDING_NOT_FOUND,
        "Confirmar ausencia de historico pendente");
    printf("\n===== CLASSIFICACAO FINAL =====\n");
    for (size_t i = 0; i < scores->count; i++) {
        printf("%s: %lu pontos, %lu %s.\n",
               scores->entries[i].name,
               scores->entries[i].points,
               scores->entries[i].wins,
               scores->entries[i].wins == 1 ?
               "vitoria" : "vitorias");
    }
    ps_history_free(&history);
    ps_history_free(&loaded_history);
    free(scores);
    free(loaded_scores);
    printf("\n===== RESULTADOS DUOCOMMIT =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}
