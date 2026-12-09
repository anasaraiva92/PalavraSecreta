#include "trainingcommit.h"
#include "scoretransaction.h"
#include "scorefile.h"
#include "historyfile.h"
#include <stdio.h>
#include <string.h>
static PsScores scores;
static PsScoreTransaction tx, loaded;
static PsHistory history;
static PsSoloSession session;
static PsDisplay display;
static PsResultBuffer buffer;
static unsigned passed, failed;
static long consumed;
static void check(int ok, const char *label)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", label);
    if (ok) ++passed; else ++failed;
}
static int prepare(void)
{
    memset(&session, 0, sizeof(session));
    strcpy(session.player, "Ana");
    session.category = PS_CATEGORY_ALL;
    session.difficulty = PS_UI_EASY;
    return ps_game_init(&session.game, "casa", 5, 4, 1);
}
static PsTrainingCommitResult play(const char *p, const char *h,
                                  const char *s, const char *t)
{
    FILE *in = tmpfile(), *out = tmpfile();
    PsTrainingCommitResult result = PS_TRAININGCOMMIT_ERROR;
    consumed = -1;
    if (in && out && fputs("2\ncasa\n", in) != EOF && fflush(in) == 0) {
        rewind(in);
        result = ps_trainingcommit_play(in, out, &session, &display,
                                        &history, p, h, s, t, &buffer);
        consumed = ftell(in);
    }
    if (in) fclose(in);
    if (out) fclose(out);
    return result;
}
static int exists(const char *p)
{
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}
static int write_text(const char *p, const char *s)
{
    FILE *f = fopen(p, "wb");
    int ok;
    if (!f) return 0;
    ok = fputs(s, f) != EOF;
    return fclose(f) == 0 && ok;
}
static size_t read_bytes(const char *p, unsigned char *b, size_t n)
{
    FILE *f = fopen(p, "rb");
    size_t count;
    if (!f) return 0;
    count = fread(b, 1, n, f);
    if (ferror(f) || !feof(f)) count = 0;
    if (fclose(f) != 0) count = 0;
    return count;
}
static void unchanged(void)
{
    check(consumed == 0, "Sem consumo de comandos");
    check(session.game.state == PS_GAME_PLAYING && session.game.attempts == 0,
          "Estado do treino preservado");
    check(history.count == 0 && !exists("history.txt") && !exists("pending.txt"),
          "Sem novos registos");
}
int main(void)
{
    PsHistoryEntry entry = {0};
    unsigned char before[8192], after[8192];
    size_t n, m;
    ps_resultbuffer_init(&buffer);
    ps_history_init(&history);
    ps_scores_init(&scores);
    ps_display_init(&display);
    check(ps_display_set_mode(&display, PS_DISPLAY_ACCESSIBLE), "Modo acessivel");
    check(!exists("history.txt") && !exists("pending.txt") &&
          !exists("transaction.txt") && !exists("scores.txt"), "Ambiente limpo");
    check(ps_scores_record_win(&scores, "Ana"), "Pontuacao inicial");
    check(ps_scores_save(&scores, "scores.txt") == PS_SCOREFILE_OK, "Guardar pontos");
    n = read_bytes("scores.txt", before, sizeof(before));
    check(n > 0, "Copia binaria dos pontos");
    strcpy(entry.timestamp, "2026-11-28 14:00:00");
    strcpy(entry.player, "Ana");
    strcpy(entry.winner, "Ana");
    strcpy(entry.secret, "casa");
    strcpy(entry.match_id, "11111111-1111-4111-8111-111111111111");
    entry.mode = PS_HISTORY_SOLO;
    entry.category = PS_CATEGORY_GENERAL;
    entry.difficulty = PS_UI_EASY;
    entry.result = PS_GAME_WON;
    entry.attempts = 1;
    entry.word_attempts = 1;
    entry.points = 10;
    check(ps_scoretransaction_prepare(&tx, &entry, &scores), "Preparar transacao valida");
    check(ps_scoretransaction_save(&tx, "transaction.txt") == PS_SCORETRANSACTION_OK, "Guardar transacao");
    check(prepare(), "Preparar treino");
    check(play("pending.txt", "history.txt", "scores.txt", "transaction.txt") == PS_TRAININGCOMMIT_BLOCKED, "Bloquear transacao valida");
    unchanged();
    check(ps_scoretransaction_load(&loaded, "transaction.txt") == PS_SCORETRANSACTION_OK && ps_scoretransaction_equal(&tx, &loaded), "Preservar transacao valida");
    check(ps_scoretransaction_remove(&tx, "transaction.txt") == PS_SCORETRANSACTION_OK, "Remover transacao de teste");
    check(write_text("transaction.txt", "INVALIDO"), "Criar transacao corrompida");
    check(play("pending.txt", "history.txt", "scores.txt", "transaction.txt") == PS_TRAININGCOMMIT_BLOCKED, "Bloquear transacao corrompida");
    unchanged();
    m = read_bytes("transaction.txt", after, sizeof(after));
    check(m == 8 && memcmp(after, "INVALIDO", 8) == 0, "Preservar corrupcao byte a byte");
    check(remove("transaction.txt") == 0, "Remover corrupcao de teste");
    check(play("pending.txt", "history.txt", "scores.txt", "history.txt") == PS_TRAININGCOMMIT_INVALID, "Rejeitar colisao com historico");
    unchanged();
    check(play("pending.txt", "history.txt", "scores.txt", "scores.txt.tmp") == PS_TRAININGCOMMIT_INVALID, "Rejeitar colisao com temporario");
    unchanged();
    check(play("pending.txt", "history.txt", "pending.txt", "transaction.txt") == PS_TRAININGCOMMIT_INVALID, "Rejeitar colisao com pendente");
    unchanged();
    check(play("pending.txt", "history.txt", "scores.txt", NULL) == PS_TRAININGCOMMIT_INVALID, "Rejeitar transacao nula");
    unchanged();
    check(play("pending.txt", "history.txt", "scores.txt", "transaction.txt") == PS_TRAININGCOMMIT_SAVED, "Treino normal apos remover obstaculos");
    check(history.count == 1 && history.entries[0].points == 0 && history.entries[0].mode == PS_HISTORY_TRAINING, "Registar treino sem pontos");
    check(!exists("pending.txt") && !exists("transaction.txt"), "Sem pendentes finais");
    m = read_bytes("scores.txt", after, sizeof(after));
    check(n > 0 && n == m && memcmp(before, after, n) == 0, "Pontuacoes preservadas byte a byte");
    ps_history_free(&history);
    check(remove("history.txt") == 0, "Remover historico de teste");
    check(remove("scores.txt") == 0, "Remover pontos de teste");
    printf("Aprovados: %u\nReprovados: %u\n", passed, failed);
    return failed ? 1 : 0;
}
