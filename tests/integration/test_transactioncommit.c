#include "transactioncommit.h"
#include "scorefile.h"
#include "historyfile.h"
#include "matchid.h"
#include <stdio.h>
#include <string.h>
static PsScores scores;
static PsScores disk_scores;
static PsScores previous;
static PsScoreTransaction first;
static PsScoreTransaction second;
static PsScoreTransaction third;
static PsScoreTransaction fourth;
static PsHistory history;
static unsigned int passed;
static unsigned int failed;
static const char *score_path = "scores.txt";
static const char *history_path = "history.txt";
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
static int make_transaction(
    PsScoreTransaction *transaction,
    const char *name,
    const char *identifier
)
{
    PsHistoryEntry entry;
    memset(&entry, 0, sizeof(entry));
    strcpy(entry.timestamp, "2026-11-28 11:45:00");
    strcpy(entry.player, name);
    strcpy(entry.winner, name);
    strcpy(entry.secret, "casa");
    strcpy(entry.match_id, identifier);
    entry.mode = PS_HISTORY_SOLO;
    entry.category = PS_CATEGORY_ALL;
    entry.difficulty = PS_UI_EASY;
    entry.result = PS_GAME_WON;
    entry.attempts = 1;
    entry.word_attempts = 1;
    entry.points = 10;
    return ps_scoretransaction_prepare(
        transaction,
        &entry,
        &scores
    );
}
static unsigned long points(const char *name)
{
    const PsScoreEntry *entry =
        ps_scores_find(&scores, name);
    return entry ? entry->points : 0;
}
static PsTransactionCommitResult execute(
    const PsScoreTransaction *transaction
)
{
    return ps_transactioncommit_execute(
        stdout,
        &scores,
        &history,
        transaction,
        score_path,
        history_path,
        transaction_path
    );
}
static PsTransactionCommitResult recover(void)
{
    return ps_transactioncommit_recover(
        stdout,
        &scores,
        &history,
        score_path,
        history_path,
        transaction_path
    );
}
int main(void)
{
    size_t i;
    ps_scores_init(&scores);
    ps_scores_init(&disk_scores);
    ps_history_init(&history);
    check(
        recover() == PS_TRANSACTIONCOMMIT_NONE,
        "Ausencia inicial de transacao"
    );
    check(
        make_transaction(
            &first,
            "João",
            "11111111-1111-4111-8111-111111111111"
        ),
        "Preparar primeira vitoria"
    );
    check(
        execute(&first) ==
            PS_TRANSACTIONCOMMIT_DONE,
        "Executar primeira transacao"
    );
    check(
        points("João") == 10,
        "Atribuir dez pontos"
    );
    check(
        history.count == 1,
        "Guardar primeira partida"
    );
    check(
        exists(score_path),
        "Confirmar classificacao permanente"
    );
    check(
        exists(history_path),
        "Confirmar historico permanente"
    );
    check(
        !exists(transaction_path),
        "Eliminar transacao concluida"
    );
    check(
        execute(&first) ==
            PS_TRANSACTIONCOMMIT_DONE,
        "Repetir transacao concluida"
    );
    check(
        points("João") == 10,
        "Repeticao nao duplica pontos"
    );
    check(
        history.count == 1,
        "Repeticao nao duplica historico"
    );
    check(
        make_transaction(
            &second,
            "João",
            "22222222-2222-4222-8222-222222222222"
        ),
        "Preparar segunda vitoria"
    );
    check(
        write_text("scores.txt.tmp", "PROTEGIDO"),
        "Criar falha de gravacao da classificacao"
    );
    check(
        execute(&second) ==
            PS_TRANSACTIONCOMMIT_PENDING,
        "Preservar transacao perante falha dos pontos"
    );
    check(
        exists(transaction_path),
        "Confirmar transacao pendente"
    );
    check(
        points("João") == 10,
        "Falha preserva pontuacao anterior"
    );
    check(
        history.count == 1,
        "Falha preserva historico anterior"
    );
    check(
        exists("scores.txt.tmp"),
        "Preservar temporario preexistente"
    );
    check(
        remove("scores.txt.tmp") == 0,
        "Remover falha controlada"
    );
    check(
        recover() == PS_TRANSACTIONCOMMIT_DONE,
        "Recuperar pontos ainda nao atribuidos"
    );
    check(
        points("João") == 20,
        "Atribuir pontos recuperados uma vez"
    );
    check(
        history.count == 2,
        "Guardar segunda partida"
    );
    check(
        !exists(transaction_path),
        "Limpar segunda transacao"
    );
    check(
        make_transaction(
            &third,
            "Rita",
            "33333333-3333-4333-8333-333333333333"
        ),
        "Preparar terceira vitoria"
    );
    check(
        write_text("history.txt.tmp", "PROTEGIDO"),
        "Criar falha de gravacao do historico"
    );
    check(
        execute(&third) ==
            PS_TRANSACTIONCOMMIT_PENDING,
        "Preservar transacao perante falha do historico"
    );
    check(
        points("Rita") == 10,
        "Confirmar pontos ja atribuidos"
    );
    check(
        history.count == 2,
        "Preservar historico anterior"
    );
    check(
        exists(transaction_path),
        "Preservar terceira transacao"
    );
    check(
        exists("history.txt.tmp"),
        "Preservar temporario do historico"
    );
    check(
        remove("history.txt.tmp") == 0,
        "Remover falha do historico"
    );
    ps_history_free(&history);
    ps_history_init(&history);
    ps_scores_init(&scores);
    check(
        ps_scores_load(&scores, score_path) ==
            PS_SCOREFILE_OK,
        "Recarregar classificacao apos reinicio"
    );
    check(
        ps_history_load(&history, history_path) ==
            PS_HISTORYFILE_OK,
        "Recarregar historico apos reinicio"
    );
    check(
        recover() == PS_TRANSACTIONCOMMIT_DONE,
        "Recuperar terceira transacao apos reinicio"
    );
    check(
        points("Rita") == 10,
        "Recuperacao nao duplica pontos de Rita"
    );
    check(
        history.count == 3,
        "Recuperar terceira partida"
    );
    check(
        ps_history_find_id(
            &history,
            third.entry.match_id
        ) != NULL,
        "Preservar UUID recuperado"
    );
    check(
        !exists(transaction_path),
        "Eliminar terceira transacao"
    );
    check(
        ps_scoretransaction_save(
            &third,
            transaction_path
        ) == PS_SCORETRANSACTION_OK,
        "Simular transacao concluida ainda pendente"
    );
    check(
        recover() == PS_TRANSACTIONCOMMIT_DONE,
        "Recuperar transacao ja concluida"
    );
    check(
        points("Rita") == 10 &&
        history.count == 3,
        "Nao duplicar pontos nem historico"
    );
    check(
        !exists(transaction_path),
        "Eliminar pendente ja concluido"
    );
    check(
        make_transaction(
            &fourth,
            "Ana",
            "44444444-4444-4444-8444-444444444444"
        ),
        "Preparar quarta vitoria"
    );
    check(
        ps_scoretransaction_save(
            &fourth,
            transaction_path
        ) == PS_SCORETRANSACTION_OK,
        "Guardar quarta transacao antes dos pontos"
    );
    previous = scores;
    check(
        ps_scores_record_win(&scores, "Luís"),
        "Simular alteracao externa"
    );
    check(
        ps_scores_save(&scores, score_path) ==
            PS_SCOREFILE_OK,
        "Guardar alteracao externa"
    );
    check(
        recover() == PS_TRANSACTIONCOMMIT_CONFLICT,
        "Detetar conflito de classificacao"
    );
    check(
        exists(transaction_path),
        "Preservar transacao em conflito"
    );
    check(
        points("Luís") == 10 &&
        points("Ana") == 0,
        "Nao alterar classificacao em conflito"
    );
    check(
        history.count == 3,
        "Conflito nao altera historico"
    );
    scores = previous;
    check(
        ps_scores_save(&scores, score_path) ==
            PS_SCOREFILE_OK,
        "Restaurar classificacao de teste"
    );
    check(
        recover() == PS_TRANSACTIONCOMMIT_DONE,
        "Recuperar apos resolver conflito"
    );
    check(
        points("Ana") == 10,
        "Atribuir quarta vitoria"
    );
    check(
        history.count == 4,
        "Confirmar quatro partidas"
    );
    check(
        !exists(transaction_path),
        "Limpar quarta transacao"
    );
    check(
        write_text(
            transaction_path,
            "TRANSACAO CORROMPIDA\n"
        ),
        "Criar transacao corrompida"
    );
    check(
        recover() == PS_TRANSACTIONCOMMIT_INVALID,
        "Detetar corrupcao"
    );
    check(
        exists(transaction_path),
        "Preservar transacao corrompida"
    );
    check(
        points("Ana") == 10 &&
        history.count == 4,
        "Corrupcao nao altera dados"
    );
    check(
        remove(transaction_path) == 0,
        "Remover corrupcao de teste"
    );
    check(
        ps_transactioncommit_recover(
            stdout,
            &scores,
            &history,
            score_path,
            score_path,
            transaction_path
        ) == PS_TRANSACTIONCOMMIT_INVALID,
        "Rejeitar caminhos identicos"
    );
    check(
        ps_transactioncommit_recover(
            stdout,
            &scores,
            &history,
            score_path,
            history_path,
            "scores.txt.tmp"
        ) == PS_TRANSACTIONCOMMIT_INVALID,
        "Rejeitar colisao com temporario"
    );
    check(
        ps_transactioncommit_recover(
            NULL,
            &scores,
            &history,
            score_path,
            history_path,
            transaction_path
        ) == PS_TRANSACTIONCOMMIT_INVALID,
        "Rejeitar saida nula"
    );
    check(
        ps_transactioncommit_recover(
            stdout,
            NULL,
            &history,
            score_path,
            history_path,
            transaction_path
        ) == PS_TRANSACTIONCOMMIT_INVALID,
        "Rejeitar classificacao nula"
    );
    check(
        ps_transactioncommit_recover(
            stdout,
            &scores,
            NULL,
            score_path,
            history_path,
            transaction_path
        ) == PS_TRANSACTIONCOMMIT_INVALID,
        "Rejeitar historico nulo"
    );
    check(
        execute(NULL) ==
            PS_TRANSACTIONCOMMIT_INVALID,
        "Rejeitar transacao nula"
    );
    check(
        recover() == PS_TRANSACTIONCOMMIT_NONE,
        "Confirmar ausencia de pendentes"
    );
    check(
        ps_scores_load(
            &disk_scores,
            score_path
        ) == PS_SCOREFILE_OK,
        "Recarregar classificacao final"
    );
    check(
        ps_scoretransition_equal(
            &scores,
            &disk_scores
        ),
        "Preservar classificacao permanente"
    );
    ps_history_free(&history);
    ps_history_init(&history);
    check(
        ps_history_load(&history, history_path) ==
            PS_HISTORYFILE_OK,
        "Recarregar historico final"
    );
    check(
        history.count == 4,
        "Confirmar quatro registos permanentes"
    );
    check(
        points("João") == 20 &&
        points("Rita") == 10 &&
        points("Ana") == 10 &&
        points("Luís") == 0,
        "Confirmar quarenta pontos competitivos"
    );
    printf("\n===== CLASSIFICACAO FINAL =====\n");
    for (i = 0; i < scores.count; ++i) {
        printf(
            "%s: %lu pontos, %lu vitorias.\n",
            scores.entries[i].name,
            scores.entries[i].points,
            scores.entries[i].wins
        );
    }
    printf("\n===== HISTORICO FINAL =====\n");
    for (i = 0; i < history.count; ++i) {
        printf(
            "%s. %lu pontos. UUID: %s\n",
            history.entries[i].winner,
            history.entries[i].points,
            history.entries[i].match_id
        );
    }
    ps_history_free(&history);
    check(
        history.count == 0,
        "Libertar memoria"
    );
    check(
        remove(score_path) == 0,
        "Remover classificacao de teste"
    );
    check(
        remove(history_path) == 0,
        "Remover historico de teste"
    );
    printf("\n===== RESULTADOS TRANSACTIONCOMMIT =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}