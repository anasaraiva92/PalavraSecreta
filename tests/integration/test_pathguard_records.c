#include "pathguard.h"
#include "historyrecord.h"
#include "duorecord.h"
#include "trainingrecord.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
#endif
static int passed = 0;
static int failed = 0;
static void check(int condition, const char *name)
{
    if (condition) {
        ++passed;
        printf("PASS: %s\n", name);
    } else {
        ++failed;
        printf("FAIL: %s\n", name);
    }
}
static int file_exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        return 0;
    }
    fclose(file);
    return 1;
}
static int prepare_solo(PsSoloSession *session)
{
    memset(session, 0, sizeof(*session));
    strcpy(session->player, "João");
    session->category = PS_CATEGORY_GENERAL;
    session->difficulty = PS_UI_EASY;
    return ps_game_init(
        &session->game,
        "casa",
        5,
        3,
        0
    );
}
static int prepare_duo(PsDuoSession *session)
{
    return ps_duo_init(
        session,
        "Ana",
        "Rita",
        PS_UI_EASY
    ) &&
    ps_duo_start_round(
        session,
        "casa"
    );
}
static FILE *commands(const char *text)
{
    FILE *file = tmpfile();
    if (!file) {
        return NULL;
    }
    if (fputs(text, file) < 0 ||
        fflush(file) != 0) {
        fclose(file);
        return NULL;
    }
    rewind(file);
    return file;
}
static void reject_pair(
    const char *score_path,
    const char *history_path,
    const char *description
)
{
    PsSoloSession solo;
    PsDuoSession duo;
    PsScores scores;
    PsHistory history;
    PsDisplay display;
    PsCompetitionResult competition;
    PsHistoryRecordResult result;
    FILE *input = commands("2\ncasa\n");
    FILE *output = tmpfile();
    int ready_solo = prepare_solo(&solo);
    int ready_duo = prepare_duo(&duo);
    ps_scores_init(&scores);
    ps_history_init(&history);
    ps_display_init(&display);
    printf("\nCenario: %s\n", description);
    check(
        input && output &&
        ready_solo && ready_duo,
        "Preparar ambiente isolado"
    );
    if (!input || !output ||
        !ready_solo || !ready_duo) {
        if (input) {
            fclose(input);
        }
        if (output) {
            fclose(output);
        }
        ps_history_free(&history);
        return;
    }
    competition = PS_COMPETITION_SAVED;
    result = ps_historyrecord_solo(
        input,
        output,
        &solo,
        &display,
        &scores,
        score_path,
        &history,
        history_path,
        &competition
    );
    check(
        result == PS_HISTORYRECORD_ERROR,
        "Individual rejeita caminhos inseguros"
    );
    check(
        competition == PS_COMPETITION_ERROR,
        "Individual informa erro competitivo"
    );
    check(
        solo.game.state == PS_GAME_PLAYING,
        "Individual preserva estado inicial"
    );
    check(
        ftell(input) == 0,
        "Individual nao consome comandos"
    );
    check(
        scores.count == 0 &&
        history.count == 0,
        "Individual preserva dados em memoria"
    );
    rewind(input);
    competition = PS_COMPETITION_SAVED;
    result = ps_duorecord_round(
        input,
        output,
        &duo,
        &display,
        &scores,
        score_path,
        &history,
        history_path,
        &competition
    );
    check(
        result == PS_HISTORYRECORD_ERROR,
        "Dois jogadores rejeita caminhos inseguros"
    );
    check(
        competition == PS_COMPETITION_ERROR,
        "Dois jogadores informa erro competitivo"
    );
    check(
        duo.game.state == PS_GAME_PLAYING &&
        duo.round_ready,
        "Dois jogadores preserva ronda"
    );
    check(
        duo.rounds_completed == 0 &&
        duo.chooser == 0 &&
        duo.guesser == 1,
        "Dois jogadores preserva papeis"
    );
    check(
        ftell(input) == 0,
        "Dois jogadores nao consome comandos"
    );
    check(
        scores.count == 0 &&
        history.count == 0,
        "Dois jogadores preserva dados em memoria"
    );
    rewind(input);
    check(
        !ps_duorecord_session(
            input,
            output,
            &duo,
            &display,
            &scores,
            score_path,
            &history,
            history_path
        ),
        "Sessao completa rejeita caminhos inseguros"
    );
    check(
        ftell(input) == 0,
        "Sessao rejeitada antes de ler comandos"
    );
    fclose(input);
    fclose(output);
    ps_history_free(&history);
}
int main(void)
{
    PsSoloSession solo;
    PsDuoSession duo;
    PsScores scores;
    PsScores loaded_scores;
    PsHistory history;
    PsHistory loaded_history;
    PsDisplay display;
    PsCompetitionResult competition;
    FILE *input;
    FILE *output;
    const char *score_path = "scores.txt";
    const char *history_path = "history.txt";
    reject_pair(
        "same.txt",
        "same.txt",
        "Caminhos identicos"
    );
    reject_pair(
        "same.txt",
        "SAME.TXT",
        "Maiusculas e minusculas"
    );
    reject_pair(
        "same.txt",
        ".\\same.txt",
        "Diretorio atual"
    );
    reject_pair(
        "folder\\..\\same.txt",
        "same.txt",
        "Diretorio anterior"
    );
    reject_pair(
        "folder/same.txt",
        "folder\\same.txt",
        "Barras equivalentes"
    );
    reject_pair(
        "same.txt",
        "same.txt.tmp",
        "Colisao com temporario dos pontos"
    );
    reject_pair(
        "same.txt.tmp",
        "same.txt",
        "Colisao com temporario do historico"
    );
    reject_pair(
        "same.txt",
        ".\\SAME.TXT.TMP",
        "Colisao temporaria equivalente"
    );
    reject_pair(
        "same.txt",
        "same.txt:extra",
        "Fluxo alternativo"
    );
    reject_pair(
        "same.txt",
        "invalid?.txt",
        "Caracteres invalidos"
    );
    reject_pair(
        NULL,
        "same.txt",
        "Caminho nulo"
    );
    reject_pair(
        "same.txt",
        "",
        "Caminho vazio"
    );
#ifdef _WIN32
    {
        char absolute[4097];
        DWORD length = GetFullPathNameA(
            "same.txt",
            sizeof(absolute),
            absolute,
            NULL
        );
        check(
            length > 0 &&
            length < sizeof(absolute),
            "Obter caminho absoluto"
        );
        if (length > 0 &&
            length < sizeof(absolute)) {
            reject_pair(
                "same.txt",
                absolute,
                "Caminho absoluto equivalente"
            );
        }
    }
    {
        FILE *file = fopen("original.txt", "wb");
        check(
            file != NULL,
            "Criar ficheiro para alias fisico"
        );
        if (file) {
            int written = fputs("original", file) >= 0;
            int closed = fclose(file) == 0;
            check(
                written && closed,
                "Guardar conteudo original"
            );
            if (CreateHardLinkA(
                    "alias.txt",
                    "original.txt",
                    NULL
                )) {
                reject_pair(
                    "original.txt",
                    "alias.txt",
                    "Mesmo ficheiro fisico"
                );
                file = fopen("original.txt", "rb");
                check(
                    file != NULL,
                    "Reabrir ficheiro original"
                );
                if (file) {
                    char buffer[32] = {0};
                    size_t length = fread(
                        buffer,
                        1,
                        sizeof(buffer) - 1,
                        file
                    );
                    check(
                        length == 8 &&
                        strcmp(buffer, "original") == 0,
                        "Preservar conteudo original"
                    );
                    fclose(file);
                }
                check(
                    DeleteFileA("alias.txt") != 0,
                    "Remover alias isolado"
                );
            } else {
                check(
                    0,
                    "Criar alias fisico"
                );
            }
            check(
                DeleteFileA("original.txt") != 0,
                "Remover original isolado"
            );
        }
    }
#endif
    check(
        !file_exists("same.txt") &&
        !file_exists("same.txt.tmp") &&
        !file_exists("same.txt.tmp.tmp"),
        "Caminhos rejeitados nao criam ficheiros"
    );
    printf("\n===== CAMINHOS VALIDOS =====\n");
    ps_scores_init(&scores);
    ps_scores_init(&loaded_scores);
    ps_history_init(&history);
    ps_history_init(&loaded_history);
    ps_display_init(&display);
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel"
    );
    check(
        prepare_solo(&solo),
        "Preparar partida individual valida"
    );
    input = commands("2\ncasa\n");
    output = tmpfile();
    check(
        input && output,
        "Preparar comandos individuais"
    );
    if (input && output) {
        check(
            ps_historyrecord_solo(
                input,
                output,
                &solo,
                &display,
                &scores,
                score_path,
                &history,
                history_path,
                &competition
            ) == PS_HISTORYRECORD_SAVED,
            "Guardar partida individual valida"
        );
        check(
            competition == PS_COMPETITION_SAVED,
            "Guardar pontuacao individual"
        );
        check(
            history.count == 1,
            "Confirmar primeiro registo"
        );
    }
    if (input) {
        fclose(input);
    }
    if (output) {
        fclose(output);
    }
    check(
        prepare_duo(&duo),
        "Preparar ronda valida"
    );
    input = commands("2\ncasa\n");
    output = tmpfile();
    check(
        input && output,
        "Preparar comandos de dois jogadores"
    );
    if (input && output) {
        check(
            ps_duorecord_round(
                input,
                output,
                &duo,
                &display,
                &scores,
                score_path,
                &history,
                history_path,
                &competition
            ) == PS_HISTORYRECORD_SAVED,
            "Guardar ronda valida"
        );
        check(
            competition == PS_COMPETITION_SAVED,
            "Guardar pontuacao de dois jogadores"
        );
        check(
            history.count == 2,
            "Confirmar segundo registo"
        );
    }
    if (input) {
        fclose(input);
    }
    if (output) {
        fclose(output);
    }
    check(
        ps_history_load(
            &loaded_history,
            history_path
        ) == PS_HISTORYFILE_OK,
        "Recarregar historico"
    );
    check(
        loaded_history.count == 2,
        "Confirmar dois registos permanentes"
    );
    check(
        ps_scores_load(
            &loaded_scores,
            score_path
        ) == PS_SCOREFILE_OK,
        "Recarregar classificacao"
    );
    {
        const PsScoreEntry *joao =
            ps_scores_find(&loaded_scores, "João");
        const PsScoreEntry *rita =
            ps_scores_find(&loaded_scores, "Rita");
        check(
            joao && joao->points == 10,
            "Confirmar pontuacao individual"
        );
        check(
            rita && rita->points == 10,
            "Confirmar pontuacao de dois jogadores"
        );
    }
    check(
        loaded_scores.count == 2,
        "Confirmar dois jogadores competitivos"
    );
    ps_history_free(&history);
    ps_history_free(&loaded_history);
    printf("\n===== RESULTADOS PATHGUARD RECORDS =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0 ? 0 : 1;
}