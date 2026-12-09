#include "competition.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed;
static unsigned int failed;
static PsScores scores;
static PsScores loaded;
static PsScores backup;
static PsSoloSession session;
static PsDisplay display;
static char buffer[32768];
static const char *path = "competition_scores.txt";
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
static int contains(const char *text)
{
    return strstr(buffer, text) != NULL;
}
static int prepare(const char *name, int training)
{
    memset(&session, 0, sizeof(session));
    if (strlen(name) >= sizeof(session.player)) {
        return 0;
    }
    strcpy(session.player, name);
    session.category = PS_CATEGORY_ALL;
    session.difficulty = PS_UI_EASY;
    return ps_game_init(
        &session.game,
        "casa",
        5,
        3,
        training
    );
}
static int play(
    const char *commands,
    const char *destination,
    PsCompetitionResult *result
)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    size_t count;
    int ok;
    buffer[0] = '\0';
    if (!input || !output) {
        if (input) {
            fclose(input);
        }
        if (output) {
            fclose(output);
        }
        return 0;
    }
    if (fputs(commands, input) < 0 ||
        fflush(input) != 0) {
        fclose(input);
        fclose(output);
        return 0;
    }
    rewind(input);
    *result = ps_competition_solo(
        input,
        output,
        &session,
        &display,
        &scores,
        destination
    );
    fclose(input);
    if (fflush(output) != 0) {
        fclose(output);
        return 0;
    }
    rewind(output);
    count = fread(
        buffer,
        1,
        sizeof(buffer) - 1,
        output
    );
    buffer[count] = '\0';
    ok = !ferror(output) && feof(output);
    if (fclose(output) != 0) {
        ok = 0;
    }
    return ok;
}
static int has_score(
    const PsScores *table,
    const char *name,
    unsigned long points,
    unsigned long wins
)
{
    const PsScoreEntry *entry =
        ps_scores_find(table, name);
    return entry &&
        entry->points == points &&
        entry->wins == wins;
}
int main(void)
{
    PsCompetitionResult result;
    ps_scores_init(&scores);
    ps_scores_init(&loaded);
    ps_display_init(&display);
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_NOT_FOUND,
        "Ficheiro inicialmente inexistente"
    );
    check(
        prepare("Ana", 0),
        "Preparar primeira partida"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Vencer e guardar primeira partida"
    );
    check(
        session.game.state == PS_GAME_WON,
        "Estado final de vitoria"
    );
    check(
        has_score(&scores, "Ana", 10, 1),
        "Atribuir dez pontos e uma vitoria"
    );
    check(
        contains("Foram atribuídos 10 pontos."),
        "Informar atribuicao de pontos"
    );
    check(
        contains("Pontuação acumulada: 10 pontos."),
        "Informar pontuacao acumulada"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK,
        "Carregar primeira vitoria"
    );
    check(
        has_score(&loaded, "Ana", 10, 1),
        "Confirmar primeira vitoria em disco"
    );
    backup = scores;
    check(
        play("", path, &result) &&
        result == PS_COMPETITION_ERROR,
        "Impedir repeticao da mesma partida"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Impedir duplicacao de pontos"
    );
    check(
        prepare("ANA", 0),
        "Preparar segunda partida"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar segunda vitoria"
    );
    check(
        has_score(&scores, "Ana", 20, 2),
        "Acumular vinte pontos"
    );
    check(
        scores.count == 1,
        "Impedir duplicacao por maiusculas"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        has_score(&loaded, "Ana", 20, 2),
        "Confirmar acumulacao permanente"
    );
    check(
        prepare("João", 0),
        "Preparar jogador Unicode"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria de jogador Unicode"
    );
    check(
        has_score(&scores, "JOÃO", 10, 1),
        "Consultar jogador Unicode"
    );
    check(
        scores.count == 2,
        "Manter dois jogadores distintos"
    );
    backup = scores;
    check(
        prepare("Ana", 0),
        "Preparar partida para derrota"
    );
    check(
        play(
            "1\nb\n1\nd\n1\nf\n1\ng\n1\nh\n",
            path,
            &result
        ) &&
        result == PS_COMPETITION_NO_POINTS,
        "Terminar partida com derrota"
    );
    check(
        session.game.state == PS_GAME_LOST,
        "Confirmar estado de derrota"
    );
    check(
        contains("Não foram atribuídos pontos."),
        "Informar ausencia de pontos"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Derrota nao altera classificacao"
    );
    check(
        prepare("Ana", 0),
        "Preparar abandono"
    );
    check(
        play("0\nsim\n", path, &result) &&
        result == PS_COMPETITION_NO_POINTS,
        "Abandonar partida sem pontos"
    );
    check(
        session.game.state == PS_GAME_ABANDONED,
        "Confirmar abandono"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Abandono nao altera classificacao"
    );
    check(
        prepare("Ana", 0),
        "Preparar fim de entrada"
    );
    check(
        play("", path, &result) &&
        result == PS_COMPETITION_NO_POINTS,
        "Tratar fim de entrada sem pontos"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Fim de entrada preserva classificacao"
    );
    check(
        prepare("Rita", 1),
        "Preparar partida de treino"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_ERROR,
        "Rejeitar treino no modulo competitivo"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Nao executar treino como competicao"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Treino nao altera classificacao"
    );
    check(
        prepare("Ana", 0),
        "Preparar falha de gravacao"
    );
    check(
        play(
            "2\ncasa\n",
            "pasta_inexistente/pontos.txt",
            &result
        ) &&
        result == PS_COMPETITION_ERROR,
        "Detetar falha de gravacao"
    );
    check(
        session.game.state == PS_GAME_WON,
        "Preservar resultado da partida"
    );
    check(
        contains("A classificação anterior foi preservada."),
        "Informar falha de persistencia"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Preservar pontuacoes em memoria"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        has_score(&loaded, "Ana", 20, 2) &&
        has_score(&loaded, "João", 10, 1),
        "Preservar pontuacoes em disco"
    );
    check(
        prepare("Rita", 0),
        "Preparar teste de caminho invalido"
    );
    check(
        play("2\ncasa\n", "", &result) &&
        result == PS_COMPETITION_ERROR,
        "Rejeitar caminho vazio"
    );
    check(
        play("2\ncasa\n", NULL, &result) &&
        result == PS_COMPETITION_ERROR,
        "Rejeitar caminho nulo"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Caminho invalido nao inicia partida"
    );
    check(
        ps_competition_solo(
            NULL,
            stdout,
            &session,
            &display,
            &scores,
            path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar entrada nula"
    );
    check(
        ps_competition_solo(
            stdin,
            NULL,
            &session,
            &display,
            &scores,
            path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar saida nula"
    );
    check(
        ps_competition_solo(
            stdin,
            stdout,
            NULL,
            &display,
            &scores,
            path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar sessao nula"
    );
    check(
        ps_competition_solo(
            stdin,
            stdout,
            &session,
            NULL,
            &scores,
            path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar apresentacao nula"
    );
    check(
        ps_competition_solo(
            stdin,
            stdout,
            &session,
            &display,
            NULL,
            path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar classificacao nula"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria no modo visual"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Pontuacao independente do modo visual"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );
    check(
        prepare("Rita", 0),
        "Preparar partida combinada"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria no modo combinado"
    );
    check(
        has_score(&scores, "Rita", 20, 2),
        "Acumular pontos no modo combinado"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        loaded.count == 3,
        "Confirmar tres jogadores em disco"
    );
    check(
        has_score(&loaded, "Ana", 20, 2) &&
        has_score(&loaded, "João", 10, 1) &&
        has_score(&loaded, "Rita", 20, 2),
        "Confirmar classificacao permanente final"
    );
    printf("\n===== DEMONSTRACAO DA ULTIMA PARTIDA =====\n");
    printf("%s\n", buffer);
    printf("\n===== RESULTADOS COMPETITION =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}