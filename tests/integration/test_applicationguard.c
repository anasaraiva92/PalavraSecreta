#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include "applicationguard.h"
#include "scorefile.h"
#include "historyfile.h"
#include "pending.h"
#include "matchid.h"
static unsigned int passed = 0;
static unsigned int failed = 0;
static const char *lock_path = "app.lock";
static const char *score_path = "scores.txt";
static const char *history_path = "history.txt";
static const char *pending_path = "pending.txt";
static const char *transaction_path = "transaction.txt";
static void check(int condition, const char *label)
{
    printf("%s: %s\n",
        condition ? "PASS" : "FAIL", label);
    if (condition) passed++;
    else failed++;
}
static int exists(const char *path)
{
    return GetFileAttributesA(path) !=
        INVALID_FILE_ATTRIBUTES;
}
static int write_text(
    const char *path,
    const char *text)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (!file) return 0;
    ok = fputs(text, file) != EOF;
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}
static int same_text(
    const char *path,
    const char *text)
{
    char buffer[256];
    FILE *file = fopen(path, "rb");
    size_t length;
    int ok;
    if (!file) return 0;
    length = fread(
        buffer, 1, sizeof(buffer) - 1, file
    );
    buffer[length] = '\0';
    ok = !ferror(file) &&
         feof(file) &&
         strcmp(buffer, text) == 0;
    fclose(file);
    return ok;
}
static PsApplicationGuardResult open_guard(
    PsApplicationGuard *guard,
    PsScores *scores,
    PsHistory *history,
    PsStartupRecoveryReport *report)
{
    return ps_applicationguard_open(
        guard,
        stdout,
        scores,
        history,
        lock_path,
        score_path,
        history_path,
        pending_path,
        transaction_path,
        report
    );
}
static void remove_test_file(const char *path)
{
    if (exists(path)) {
        check(DeleteFileA(path) != 0, path);
    }
}
int main(void)
{
    PsApplicationGuard first;
    PsApplicationGuard second;
    PsSessionLock probe;
    PsScores *scores = malloc(sizeof(*scores));
    PsScores *other = malloc(sizeof(*other));
    PsHistory history;
    PsHistory other_history;
    PsStartupRecoveryReport report = {0};
    PsHistoryEntry entry = {0};
    PsApplicationGuardResult result;
    if (!scores || !other) {
        free(scores);
        free(other);
        puts("FAIL: Alocacao de memoria");
        return 1;
    }
    ps_scores_init(scores);
    ps_scores_init(other);
    ps_history_init(&history);
    ps_history_init(&other_history);
    ps_applicationguard_init(&first);
    ps_applicationguard_init(&second);
    ps_sessionlock_init(&probe);
    puts("\n===== INICIALIZACAO =====");
    check(!ps_applicationguard_is_ready(&first),
        "Primeiro mecanismo inicialmente fechado");
    check(!ps_applicationguard_is_ready(&second),
        "Segundo mecanismo inicialmente fechado");
    check(!ps_applicationguard_is_ready(NULL),
        "Consultar mecanismo nulo");
    check(ps_applicationguard_close(NULL) ==
        PS_APPLICATIONGUARD_INVALID,
        "Rejeitar encerramento nulo");
    check(ps_applicationguard_close(&first) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Encerrar mecanismo inicialmente fechado");
    puts("\n===== ARGUMENTOS INVALIDOS =====");
    check(open_guard(
        NULL, scores, &history, &report) ==
        PS_APPLICATIONGUARD_INVALID,
        "Rejeitar mecanismo nulo");
    check(open_guard(
        &first, NULL, &history, &report) ==
        PS_APPLICATIONGUARD_INVALID,
        "Rejeitar pontuacoes nulas");
    check(open_guard(
        &first, scores, NULL, &report) ==
        PS_APPLICATIONGUARD_INVALID,
        "Rejeitar historico nulo");
    check(ps_applicationguard_open(
        &first, NULL, scores, &history,
        lock_path, score_path, history_path,
        pending_path, transaction_path,
        &report) == PS_APPLICATIONGUARD_INVALID,
        "Rejeitar saida nula");
    check(!exists(lock_path),
        "Argumentos invalidos nao criam bloqueio");
    puts("\n===== PROTECAO DOS CAMINHOS =====");
    check(ps_applicationguard_open(
        &first, stdout, scores, &history,
        score_path, score_path, history_path,
        pending_path, transaction_path,
        &report) == PS_APPLICATIONGUARD_INVALID,
        "Rejeitar bloqueio igual as pontuacoes");
    check(ps_applicationguard_open(
        &first, stdout, scores, &history,
        history_path, score_path, history_path,
        pending_path, transaction_path,
        &report) == PS_APPLICATIONGUARD_INVALID,
        "Rejeitar bloqueio igual ao historico");
    check(ps_applicationguard_open(
        &first, stdout, scores, &history,
        pending_path, score_path, history_path,
        pending_path, transaction_path,
        &report) == PS_APPLICATIONGUARD_INVALID,
        "Rejeitar bloqueio igual ao registo pendente");
    check(ps_applicationguard_open(
        &first, stdout, scores, &history,
        transaction_path, score_path, history_path,
        pending_path, transaction_path,
        &report) == PS_APPLICATIONGUARD_INVALID,
        "Rejeitar bloqueio igual a transacao");
    check(ps_applicationguard_open(
        &first, stdout, scores, &history,
        "scores.txt.tmp", score_path, history_path,
        pending_path, transaction_path,
        &report) == PS_APPLICATIONGUARD_INVALID,
        "Rejeitar bloqueio igual a temporario");
    check(ps_applicationguard_open(
        &first, stdout, scores, &history,
        ".\\scores.txt", score_path, history_path,
        pending_path, transaction_path,
        &report) == PS_APPLICATIONGUARD_INVALID,
        "Rejeitar caminho relativo equivalente");
    check(!exists(score_path) &&
          !exists(history_path) &&
          !exists(pending_path) &&
          !exists(transaction_path),
        "Caminhos invalidos nao criam dados");
    puts("\n===== ABERTURA NORMAL =====");
    result = open_guard(
        &first, scores, &history, &report
    );
    check(result == PS_APPLICATIONGUARD_READY,
        "Abrir aplicacao sem dados anteriores");
    check(ps_applicationguard_is_ready(&first),
        "Confirmar aplicacao pronta");
    check(ps_sessionlock_is_held(&first.lock),
        "Manter bloqueio durante utilizacao");
    check(exists(lock_path),
        "Confirmar ficheiro de bloqueio");
    check(ps_scores_count(scores) == 0,
        "Pontuacoes inicialmente vazias");
    check(ps_history_count(&history) == 0,
        "Historico inicialmente vazio");
    check(report.migrated == 0,
        "Nenhuma migracao inicial");
    check(report.transaction_recovered == 0,
        "Nenhuma transacao recuperada");
    check(report.history_recovered == 0,
        "Nenhum historico recuperado");
    check(open_guard(
        &first, scores, &history, &report) ==
        PS_APPLICATIONGUARD_INVALID,
        "Rejeitar abertura repetida");
    check(ps_applicationguard_is_ready(&first),
        "Preservar mecanismo original");
    puts("\n===== ACESSO SIMULTANEO =====");
    result = open_guard(
        &second, other, &other_history, &report
    );
    check(result == PS_APPLICATIONGUARD_BUSY,
        "Bloquear segunda aplicacao");
    check(!ps_applicationguard_is_ready(&second),
        "Segunda aplicacao nao fica pronta");
    check(!ps_sessionlock_is_held(&second.lock),
        "Segunda aplicacao sem bloqueio");
    check(ps_applicationguard_is_ready(&first),
        "Primeira aplicacao permanece pronta");
    check(ps_sessionlock_acquire(
        &probe, lock_path) == PS_SESSIONLOCK_BUSY,
        "Bloquear terceiro acesso");
    check(ps_applicationguard_close(&second) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Encerrar segunda aplicacao");
    check(ps_applicationguard_is_ready(&first),
        "Encerramento alheio nao afeta proprietario");
    puts("\n===== ENCERRAMENTO E REABERTURA =====");
    check(ps_applicationguard_close(&first) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Encerrar primeira aplicacao");
    check(!ps_applicationguard_is_ready(&first),
        "Primeira aplicacao deixa de estar pronta");
    check(!ps_sessionlock_is_held(&first.lock),
        "Libertar acesso exclusivo");
    check(exists(lock_path),
        "Preservar ficheiro de bloqueio");
    check(open_guard(
        &second, other, &other_history, &report) ==
        PS_APPLICATIONGUARD_READY,
        "Segunda aplicacao abre apos libertacao");
    check(ps_applicationguard_is_ready(&second),
        "Segunda aplicacao fica pronta");
    check(ps_applicationguard_close(&second) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Encerrar segunda aplicacao proprietaria");
    puts("\n===== RECUPERACAO BLOQUEADA =====");
    check(write_text(
        pending_path, "REGISTO_INVALIDO\n"),
        "Criar registo pendente invalido");
    result = open_guard(
        &first, scores, &history, &report
    );
    check(result == PS_APPLICATIONGUARD_BLOCKED,
        "Bloquear aplicacao com registo invalido");
    check(!ps_applicationguard_is_ready(&first),
        "Recuperacao bloqueada nao permite utilizacao");
    check(!ps_sessionlock_is_held(&first.lock),
        "Libertar bloqueio apos falha");
    check(same_text(
        pending_path, "REGISTO_INVALIDO\n"),
        "Preservar registo invalido");
    check(ps_sessionlock_acquire(
        &probe, lock_path) ==
        PS_SESSIONLOCK_ACQUIRED,
        "Outro processo pode obter bloqueio libertado");
    check(ps_sessionlock_release(&probe) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar bloqueio de verificacao");
    check(DeleteFileA(pending_path) != 0,
        "Remover registo invalido de teste");
    check(open_guard(
        &first, scores, &history, &report) ==
        PS_APPLICATIONGUARD_READY,
        "Reabrir apos resolver problema");
    check(ps_applicationguard_close(&first) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Encerrar apos reabertura");
    puts("\n===== RECUPERACAO DE PARTIDA =====");
    check(ps_history_timestamp(
        time(NULL), entry.timestamp,
        sizeof(entry.timestamp)),
        "Criar data da partida");
    entry.mode = PS_HISTORY_TRAINING;
    strcpy(entry.player, "Ana");
    strcpy(entry.winner, "Ana");
    strcpy(entry.secret, "casa");
    entry.category = PS_CATEGORY_GENERAL;
    entry.difficulty = PS_UI_EASY;
    entry.result = PS_GAME_WON;
    entry.errors = 0;
    entry.attempts = 1;
    entry.word_attempts = 1;
    entry.hints = 0;
    entry.points = 0;
    check(ps_history_assign_id(&entry),
        "Criar identificador unico");
    check(ps_history_validate(&entry),
        "Validar partida de treino");
    check(ps_pending_save(
        &entry, pending_path) == PS_PENDING_OK,
        "Guardar partida pendente");
    result = open_guard(
        &first, scores, &history, &report
    );
    check(result == PS_APPLICATIONGUARD_RECOVERED,
        "Recuperar partida durante abertura");
    check(ps_applicationguard_is_ready(&first),
        "Aplicacao pronta apos recuperacao");
    check(ps_sessionlock_is_held(&first.lock),
        "Manter bloqueio apos recuperacao");
    check(report.history_recovered != 0,
        "Confirmar recuperacao no relatorio");
    check(ps_history_count(&history) == 1,
        "Historico contem uma partida");
    check(ps_history_find_id(
        &history, entry.match_id) != NULL,
        "Encontrar partida recuperada");
    check(!exists(pending_path),
        "Remover registo pendente recuperado");
    check(exists(history_path),
        "Confirmar historico permanente");
    check(ps_scores_count(scores) == 0,
        "Treino nao atribui pontuacoes");
    check(ps_applicationguard_close(&first) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Encerrar apos recuperacao");
    puts("\n===== PREVENCAO DE DUPLICACOES =====");
    check(ps_pending_save(
        &entry, pending_path) == PS_PENDING_OK,
        "Recriar registo pendente identico");
    result = open_guard(
        &first, scores, &history, &report
    );
    check(result == PS_APPLICATIONGUARD_RECOVERED,
        "Processar registo repetido");
    check(ps_history_count(&history) == 1,
        "Nao duplicar partida recuperada");
    check(!exists(pending_path),
        "Remover registo repetido");
    check(ps_scores_count(scores) == 0,
        "Preservar pontuacoes vazias");
    check(ps_applicationguard_close(&first) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Encerrar apos verificacao de duplicacao");
    puts("\n===== VERIFICACAO PERMANENTE =====");
    check(ps_history_load(
        &other_history, history_path) ==
        PS_HISTORYFILE_OK,
        "Carregar historico permanente");
    check(ps_history_count(&other_history) == 1,
        "Confirmar uma unica partida permanente");
    check(ps_history_find_id(
        &other_history, entry.match_id) != NULL,
        "Confirmar identificador permanente");
    puts("\n===== LIMPEZA FINAL =====");
    check(ps_applicationguard_close(&first) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Garantir encerramento do primeiro mecanismo");
    check(ps_applicationguard_close(&second) ==
        PS_APPLICATIONGUARD_CLOSED,
        "Garantir encerramento do segundo mecanismo");
    check(ps_sessionlock_release(&probe) ==
        PS_SESSIONLOCK_RELEASED,
        "Garantir libertacao da verificacao");
    ps_history_free(&history);
    ps_history_free(&other_history);
    free(scores);
    free(other);
    remove_test_file(lock_path);
    remove_test_file(score_path);
    remove_test_file(history_path);
    remove_test_file(pending_path);
    remove_test_file(transaction_path);
    check(!exists(lock_path) &&
          !exists(score_path) &&
          !exists(history_path) &&
          !exists(pending_path) &&
          !exists(transaction_path),
        "Confirmar limpeza dos ficheiros");
    check(!exists("scores.txt.tmp") &&
          !exists("history.txt.tmp") &&
          !exists("pending.txt.tmp") &&
          !exists("transaction.txt.tmp"),
        "Confirmar ausencia de temporarios");
    printf("\n===== RESULTADOS APPLICATIONGUARD =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}