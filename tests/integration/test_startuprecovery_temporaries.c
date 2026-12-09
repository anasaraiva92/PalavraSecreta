#include "startuprecovery.h"
#include "scorefile.h"
#include "historyfile.h"
#include <stdio.h>
#include <string.h>
#include <direct.h>
static PsScores scores, disk;
static PsHistory history;
static PsStartupRecoveryReport report;
static int passed, failed;
static const char *paths[] = {"scores.txt.tmp", "history.txt.tmp", "pending.txt.tmp", "transaction.txt.tmp"};
static void check(int ok, const char *label)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", label);
    if (ok) ++passed; else ++failed;
}
static int put(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    int ok;
    if (!f) return 0;
    ok = fputs(text, f) >= 0;
    return fclose(f) == 0 && ok;
}
static int same(const char *path, const char *text)
{
    FILE *f = fopen(path, "rb");
    char b[256];
    size_t n;
    int ok;
    if (!f) return 0;
    n = fread(b, 1, sizeof(b), f);
    ok = !ferror(f) && n == strlen(text) && memcmp(b, text, n) == 0;
    return fclose(f) == 0 && ok;
}
static PsStartupRecoveryResult run(void)
{
    return ps_startuprecovery_run(stdout, &scores, &history, "scores.txt", "history.txt", "pending.txt", "transaction.txt", &report);
}
static void blocked(void)
{
    check(run() == PS_STARTUPRECOVERY_BLOCKED, "Bloqueio antecipado");
    check(scores.count == 1 && ps_scores_find(&scores, "Memoria") != NULL, "Memoria preservada");
    check(history.count == 0, "Historico em memoria preservado");
    check(report.migrated == 0 && !report.transaction_recovered && !report.history_recovered, "Nenhuma recuperacao executada");
    check(ps_scores_load(&disk, "scores.txt") == PS_SCOREFILE_OK && disk.count == 1 && ps_scores_find(&disk, "Disco") != NULL, "Pontuacoes permanentes preservadas");
    check(same("history.txt", PS_HISTORYFILE_SIGNATURE_V1 "\n"), "Historico permanente preservado byte a byte");
}
int main(void)
{
    size_t i;
    ps_scores_init(&scores);
    ps_scores_init(&disk);
    ps_history_init(&history);
    check(run() == PS_STARTUPRECOVERY_READY, "Arranque limpo");
    check(ps_scores_register(&disk, "Disco"), "Preparar dados permanentes");
    check(ps_scores_save(&disk, "scores.txt") == PS_SCOREFILE_OK, "Guardar dados permanentes");
    check(ps_history_save(&history, "history.txt") == PS_HISTORYFILE_OK, "Guardar historico vazio");
    check(ps_scores_register(&scores, "Memoria"), "Preparar dados em memoria");
    for (i = 0; i < 4; ++i) {
        printf("===== %s =====\n", paths[i]);
        check(put(paths[i], "obstaculo"), "Criar temporario");
        blocked();
        check(same(paths[i], "obstaculo"), "Temporario preservado byte a byte");
        check(remove(paths[i]) == 0, "Remover fixture");
    }
    check(put(paths[0], ""), "Criar temporario vazio");
    check(put(paths[1], "outro"), "Criar segundo temporario");
    blocked();
    check(same(paths[0], "") && same(paths[1], "outro"), "Preservar ambos os temporarios");
    check(remove(paths[0]) == 0, "Remover primeiro fixture");
    check(remove(paths[1]) == 0, "Remover segundo fixture");
    check(_mkdir(paths[2]) == 0, "Criar pasta temporaria");
    blocked();
    check(_rmdir(paths[2]) == 0, "Pasta preservada e removida pelo teste");
    check(run() == PS_STARTUPRECOVERY_READY, "Retomar arranque normal");
    check(scores.count == 1 && ps_scores_find(&scores, "Disco") != NULL, "Carregar dados permanentes");
    ps_history_free(&history);
    check(remove("scores.txt") == 0, "Limpar pontuacoes de teste");
    check(remove("history.txt") == 0, "Limpar historico de teste");
    printf("Aprovados: %d\nReprovados: %d\n", passed, failed);
    return failed ? 1 : 0;
}
