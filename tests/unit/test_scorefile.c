#include "scorefile.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
static unsigned int passed = 0;
static unsigned int failed = 0;
static PsScores original;
static PsScores loaded;
static void check(int condition, const char *description)
{
    if (condition) {
        passed++;
        printf("PASS: %s\n", description);
    } else {
        failed++;
        printf("FAIL: %s\n", description);
    }
}
static int write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (!file) {
        return 0;
    }
    ok = fputs(text, file) >= 0;
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}
static int invalid_file(const char *text)
{
    const PsScoreEntry *entry;
    if (!write_text("invalid.txt", text)) {
        return 0;
    }
    if (
        ps_scores_load(&loaded, "invalid.txt")
        != PS_SCOREFILE_INVALID
    ) {
        return 0;
    }
    entry = ps_scores_find(&loaded, "Protegido");
    return loaded.count == 1 &&
        entry &&
        entry->points == 10 &&
        entry->wins == 1;
}
int main(void)
{
    const PsScoreEntry *entry;
    PsScoreEntry top[PS_SCORE_TOP_LIMIT];
    size_t count;
    size_t i;
    ps_scores_init(&original);
    ps_scores_init(&loaded);
    check(
        ps_scores_load(&loaded, "missing.txt")
        == PS_SCOREFILE_NOT_FOUND,
        "Detetar ficheiro inexistente"
    );
    check(
        ps_scores_save(&original, "empty.txt")
        == PS_SCOREFILE_OK,
        "Guardar classificacao vazia"
    );
    check(
        ps_scores_record_win(&loaded, "Ana"),
        "Preparar classificacao anterior"
    );
    check(
        ps_scores_load(&loaded, "empty.txt")
        == PS_SCOREFILE_OK,
        "Carregar classificacao vazia"
    );
    check(
        loaded.count == 0,
        "Substituir classificacao por tabela vazia"
    );
    check(
        ps_scores_record_win(&original, "Ana") &&
        ps_scores_record_win(&original, "ANA") &&
        ps_scores_record_win(&original, "João") &&
        ps_scores_record_win(&original, "Luís") &&
        ps_scores_register(&original, "Rita"),
        "Preparar jogadores e pontuacoes"
    );
    check(
        ps_scores_save(&original, "scores.txt")
        == PS_SCOREFILE_OK,
        "Guardar classificacao completa"
    );
    check(
        ps_scores_load(&loaded, "scores.txt")
        == PS_SCOREFILE_OK,
        "Carregar classificacao completa"
    );
    check(
        loaded.count == 4,
        "Preservar quantidade de jogadores"
    );
    entry = ps_scores_find(&loaded, "ANA");
    check(
        entry && entry->points == 20,
        "Preservar pontos acumulados"
    );
    check(
        entry && entry->wins == 2,
        "Preservar numero de vitorias"
    );
    check(
        entry && strcmp(entry->name, "Ana") == 0,
        "Preservar grafia original"
    );
    entry = ps_scores_find(&loaded, "JOÃO");
    check(
        entry && entry->points == 10,
        "Preservar nome com til"
    );
    entry = ps_scores_find(&loaded, "LUÍS");
    check(
        entry && entry->points == 10,
        "Preservar nome com acento"
    );
    entry = ps_scores_find(&loaded, "Rita");
    check(
        entry && entry->points == 0 && entry->wins == 0,
        "Preservar jogador sem vitorias"
    );
    count = ps_scores_top(&loaded, top, 10);
    check(
        count == 4 && strcmp(top[0].name, "Ana") == 0,
        "Preservar ordenacao da classificacao"
    );
    check(
        ps_scores_record_win(&loaded, "Rita"),
        "Atualizar pontuacao carregada"
    );
    check(
        ps_scores_save(&loaded, "scores.txt")
        == PS_SCOREFILE_OK,
        "Substituir ficheiro existente"
    );
    ps_scores_init(&original);
    check(
        ps_scores_load(&original, "scores.txt")
        == PS_SCOREFILE_OK,
        "Reabrir classificacao atualizada"
    );
    entry = ps_scores_find(&original, "Rita");
    check(
        entry && entry->points == 10,
        "Preservar atualizacao apos reabertura"
    );
    check(
        write_text("scores.txt.tmp", "PROTEGIDO"),
        "Preparar ficheiro temporario existente"
    );
    check(
        ps_scores_save(&loaded, "scores.txt")
        == PS_SCOREFILE_IO_ERROR,
        "Impedir substituicao de temporario existente"
    );
    {
        FILE *file = fopen("scores.txt.tmp", "rb");
        char buffer[32] = {0};
        int ok = 0;
        if (file) {
            if (fgets(buffer, sizeof(buffer), file)) {
                ok = strcmp(buffer, "PROTEGIDO") == 0;
            }
            fclose(file);
        }
        check(ok, "Preservar temporario existente");
    }
    remove("scores.txt.tmp");
    check(
        ps_scores_load(&original, "scores.txt")
        == PS_SCOREFILE_OK &&
        original.count == 4,
        "Preservar ficheiro definitivo apos falha"
    );
    check(
        ps_scores_save(
            &original,
            "missing_directory/scores.txt"
        ) == PS_SCOREFILE_IO_ERROR,
        "Tratar pasta de destino inexistente"
    );
    ps_scores_init(&loaded);
    check(
        ps_scores_record_win(&loaded, "Protegido"),
        "Preparar classificacao protegida"
    );
    check(
        invalid_file(""),
        "Rejeitar ficheiro sem assinatura"
    );
    check(
        invalid_file("VERSAO_DESCONHECIDA\n"),
        "Rejeitar versao desconhecida"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\n"
        ),
        "Rejeitar campos em falta"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t10\t1\textra\n"
        ),
        "Rejeitar campos adicionais"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t-10\t1\n"
        ),
        "Rejeitar pontos negativos"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t10\t-1\n"
        ),
        "Rejeitar vitorias negativas"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\tabc\t1\n"
        ),
        "Rejeitar pontuacao nao numerica"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t10\tabc\n"
        ),
        "Rejeitar vitorias nao numericas"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t20\t1\n"
        ),
        "Rejeitar pontos inconsistentes"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t999999999999999999999999999\t1\n"
        ),
        "Rejeitar excesso numerico"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "123\t10\t1\n"
        ),
        "Rejeitar nome invalido"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t10\t1\n"
            "ANA\t20\t2\n"
        ),
        "Rejeitar jogadores duplicados"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "João\t10\t1\n"
            "JOÃO\t10\t1\n"
        ),
        "Rejeitar duplicados Unicode"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t10\t1\n"
            "Registo invalido\n"
        ),
        "Preservar memoria apos erro parcial"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "Ana\t\t1\n"
        ),
        "Rejeitar campo numerico vazio"
    );
    check(
        invalid_file(
            PS_SCOREFILE_SIGNATURE "\n"
            "\n"
        ),
        "Rejeitar linha vazia inesperada"
    );
    check(
        ps_scores_load(&loaded, "missing.txt")
        == PS_SCOREFILE_NOT_FOUND &&
        loaded.count == 1,
        "Preservar memoria se ficheiro nao existir"
    );
    check(
        write_text(
            "crlf.txt",
            PS_SCOREFILE_SIGNATURE "\r\n"
            "João\t20\t2\r\n"
            "Rita\t10\t1"
        ),
        "Criar ficheiro CRLF sem quebra final"
    );
    check(
        ps_scores_load(&loaded, "crlf.txt")
        == PS_SCOREFILE_OK,
        "Carregar CRLF e ultima linha"
    );
    check(
        loaded.count == 2,
        "Preservar registos CRLF"
    );
    check(
        ps_scores_save(NULL, "scores.txt")
        == PS_SCOREFILE_INVALID,
        "Rejeitar classificacao nula na gravacao"
    );
    check(
        ps_scores_save(&loaded, NULL)
        == PS_SCOREFILE_INVALID,
        "Rejeitar caminho nulo na gravacao"
    );
    check(
        ps_scores_load(NULL, "scores.txt")
        == PS_SCOREFILE_INVALID,
        "Rejeitar classificacao nula no carregamento"
    );
    check(
        ps_scores_load(&loaded, NULL)
        == PS_SCOREFILE_INVALID,
        "Rejeitar caminho nulo no carregamento"
    );
    check(
        ps_scores_save(&loaded, "")
        == PS_SCOREFILE_INVALID,
        "Rejeitar caminho vazio"
    );
    loaded.entries[0].points = 999;
    check(
        ps_scores_save(&loaded, "scores.txt")
        == PS_SCOREFILE_INVALID,
        "Impedir gravacao de pontos inconsistentes"
    );
    loaded.entries[0].points = 20;
    check(
        ps_scores_load(&original, "scores.txt")
        == PS_SCOREFILE_OK &&
        original.count == 4,
        "Preservar disco apos gravacao invalida"
    );
    ps_scores_init(&original);
    {
        int ok = 1;
        char name[PS_SCORE_NAME_CAPACITY];
        for (i = 0; i < PS_SCORE_MAX_PLAYERS; ++i) {
            snprintf(
                name,
                sizeof(name),
                "Jogador %c%c%c",
                (int)('A' + (i / 676) % 26),
                (int)('A' + (i / 26) % 26),
                (int)('A' + i % 26)
            );
            if (!ps_scores_record_win(&original, name)) {
                ok = 0;
                break;
            }
        }
        check(
            ok && original.count == PS_SCORE_MAX_PLAYERS,
            "Preparar mil jogadores"
        );
    }
    check(
        ps_scores_save(&original, "maximum.txt")
        == PS_SCOREFILE_OK,
        "Guardar mil jogadores"
    );
    check(
        ps_scores_load(&loaded, "maximum.txt")
        == PS_SCOREFILE_OK,
        "Carregar mil jogadores"
    );
    check(
        loaded.count == PS_SCORE_MAX_PLAYERS,
        "Preservar capacidade maxima"
    );
    entry = ps_scores_find(&loaded, "Jogador AAA");
    check(
        entry && entry->points == 10 && entry->wins == 1,
        "Preservar primeiro jogador da tabela cheia"
    );
    {
        FILE *file = fopen("maximum.txt", "ab");
        int ok = 0;
        if (file) {
            ok = fputs("Extra\t10\t1\n", file) >= 0;
            if (fclose(file) != 0) {
                ok = 0;
            }
        }
        check(ok, "Preparar ficheiro acima da capacidade");
    }
    check(
        ps_scores_load(&loaded, "maximum.txt")
        == PS_SCOREFILE_INVALID,
        "Rejeitar mais de mil jogadores"
    );
    check(
        loaded.count == PS_SCORE_MAX_PLAYERS,
        "Preservar tabela cheia apos erro"
    );
    printf("\n===== DEMONSTRACAO DA PERSISTENCIA =====\n");
    {
        FILE *file = fopen("scores.txt", "rb");
        char buffer[512];
        if (file) {
            while (fgets(buffer, sizeof(buffer), file)) {
                fputs(buffer, stdout);
            }
            fclose(file);
        }
    }
    printf("\n===== RESULTADOS SCOREFILE =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}