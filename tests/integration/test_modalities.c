#include "competition.h"
#include "duocompetition.h"
#include "training.h"
#include "scorefile.h"
#include "scores.h"
#include "display.h"
#include "dictionary.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static unsigned int passed;
static unsigned int failed;
static PsScores scores;
static PsScores loaded;
static PsScores backup;
static PsSoloSession solo;
static PsDuoSession duo;
static PsSoloSession training;
static PsDictionary dictionary;
static PsDisplay display;
static char buffer[65536];
static unsigned char file_before[65536];
static unsigned char file_after[65536];
static const char *path = "shared_scores.txt";
static void check(
    int condition,
    const char *description
)
{
    if (condition) {
        passed++;
        printf("PASS: %s\n", description);
    }
    else {
        failed++;
        printf("FAIL: %s\n", description);
    }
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
static int contains(const char *text)
{
    return strstr(buffer, text) != NULL;
}
static int prepare_solo(
    const char *name,
    const char *word
)
{
    memset(&solo, 0, sizeof(solo));
    if (strlen(name) >= sizeof(solo.player)) {
        return 0;
    }
    strcpy(solo.player, name);
    solo.category = PS_CATEGORY_ALL;
    solo.difficulty = PS_UI_EASY;
    return ps_game_init(
        &solo.game,
        word,
        5,
        3,
        0
    );
}
static int prepare_training(
    const char *name,
    const char *word
)
{
    memset(&training, 0, sizeof(training));
    if (strlen(name) >= sizeof(training.player)) {
        return 0;
    }
    strcpy(training.player, name);
    training.category = PS_CATEGORY_ALL;
    training.difficulty = PS_UI_EASY;
    return ps_game_init(
        &training.game,
        word,
        5,
        4,
        1
    );
}
static int capture_output(FILE *output)
{
    size_t count;
    if (fflush(output) != 0) {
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
    return !ferror(output) && feof(output);
}
static int run_mode(
    int mode,
    const char *commands,
    int expected
)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    int result;
    int captured;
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
    switch (mode) {
        case 1:
            result = ps_competition_solo(
                input,
                output,
                &solo,
                &display,
                &scores,
                path
            );
            break;
        case 2:
            result = ps_duocompetition_round(
                input,
                output,
                &duo,
                &display,
                &scores,
                path
            );
            break;
        case 3:
            result = ps_training_play(
                input,
                output,
                &training,
                &display
            );
            break;
        default:
            fclose(input);
            fclose(output);
            return 0;
    }
    captured = capture_output(output);
    fclose(input);
    fclose(output);
    return captured && result == expected;
}
static int snapshot(
    unsigned char *destination,
    size_t capacity,
    size_t *length
)
{
    FILE *file = fopen(path, "rb");
    int ok;
    if (!file) {
        return 0;
    }
    *length = fread(
        destination,
        1,
        capacity,
        file
    );
    ok = !ferror(file) && feof(file);
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}
static int unchanged_file(size_t previous_length)
{
    size_t current_length = 0;
    return snapshot(
        file_after,
        sizeof(file_after),
        &current_length
    ) &&
    previous_length == current_length &&
    memcmp(
        file_before,
        file_after,
        current_length
    ) == 0;
}
int main(void)
{
    size_t before_length = 0;
    PsScoreEntry top[PS_SCORE_TOP_LIMIT];
    ps_scores_init(&scores);
    ps_scores_init(&loaded);
    ps_display_init(&display);
    ps_dictionary_init(&dictionary);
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
        "Classificacao inicialmente inexistente"
    );
    check(
        prepare_training("Treinador", "casa"),
        "Preparar treino sem classificacao"
    );
    check(
        run_mode(3, "2\ncasa\n", 1),
        "Vencer treino antes de existir classificacao"
    );
    check(
        training.game.state == PS_GAME_WON,
        "Confirmar primeira vitoria no treino"
    );
    check(
        ps_scores_count(&scores) == 0,
        "Treino nao cria jogadores competitivos"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_NOT_FOUND,
        "Treino nao cria ficheiro de pontuacoes"
    );
    check(
        prepare_solo("Ana", "casa"),
        "Preparar primeira partida individual"
    );
    check(
        run_mode(
            1,
            "2\ncasa\n",
            PS_COMPETITION_SAVED
        ),
        "Guardar primeira vitoria individual"
    );
    check(
        has_score(&scores, "Ana", 10, 1),
        "Ana recebe dez pontos individuais"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK,
        "Carregar classificacao individual"
    );
    check(
        has_score(&loaded, "Ana", 10, 1),
        "Confirmar primeira vitoria em disco"
    );
    check(
        ps_duo_init(
            &duo,
            "Rita",
            "ANA",
            PS_UI_EASY
        ),
        "Preparar jogador individual em modo duplo"
    );
    check(
        ps_duo_start_round(&duo, "mesa"),
        "Preparar primeira partida dupla"
    );
    check(
        run_mode(
            2,
            "2\nmesa\n",
            PS_COMPETITION_SAVED
        ),
        "Guardar vitoria dupla de Ana"
    );
    check(
        has_score(&scores, "Ana", 20, 2),
        "Acumular pontos individuais e duplos"
    );
    check(
        ps_scores_count(&scores) == 1,
        "Maiusculas nao duplicam jogadores"
    );
    check(
        ps_duo_start_round(&duo, "casa"),
        "Preparar partida com funcoes trocadas"
    );
    check(
        run_mode(
            2,
            "2\ncasa\n",
            PS_COMPETITION_SAVED
        ),
        "Guardar vitoria dupla de Rita"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Rita recebe dez pontos"
    );
    check(
        has_score(&scores, "Ana", 20, 2),
        "Preservar pontuacao acumulada de Ana"
    );
    check(
        prepare_solo("Rita", "mesa"),
        "Preparar Rita em modo individual"
    );
    check(
        run_mode(
            1,
            "2\nmesa\n",
            PS_COMPETITION_SAVED
        ),
        "Guardar vitoria individual de Rita"
    );
    check(
        has_score(&scores, "Rita", 20, 2),
        "Acumular pontos duplos e individuais"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        has_score(&loaded, "Ana", 20, 2) &&
        has_score(&loaded, "Rita", 20, 2),
        "Confirmar classificacao partilhada em disco"
    );
    backup = scores;
    check(
        snapshot(
            file_before,
            sizeof(file_before),
            &before_length
        ),
        "Guardar copia binaria da classificacao"
    );
    check(
        prepare_training("Ana", "casa"),
        "Preparar treino de jogador competitivo"
    );
    check(
        run_mode(3, "2\ncasa\n", 1),
        "Vencer treino com jogador competitivo"
    );
    check(
        training.game.state == PS_GAME_WON,
        "Confirmar vitoria no treino"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Treino preserva classificacao em memoria"
    );
    check(
        unchanged_file(before_length),
        "Treino preserva ficheiro byte a byte"
    );
    check(
        prepare_training("Novo Jogador", "mesa"),
        "Preparar treino de jogador novo"
    );
    check(
        run_mode(3, "2\nmesa\n", 1),
        "Vencer treino com jogador novo"
    );
    check(
        ps_scores_find(&scores, "Novo Jogador") == NULL,
        "Treino nao regista jogador novo"
    );
    check(
        unchanged_file(before_length),
        "Treino de jogador novo nao altera ficheiro"
    );
    check(
        prepare_training("Rita", "casa"),
        "Preparar treino com pistas"
    );
    check(
        run_mode(
            3,
            "3\n3\n3\n3\n",
            1
        ),
        "Concluir treino apenas com pistas"
    );
    check(
        training.game.state == PS_GAME_WON,
        "Confirmar vitoria por pistas"
    );
    check(
        unchanged_file(before_length),
        "Pistas no treino nao alteram classificacao"
    );
    check(
        prepare_training("Ana", "casa"),
        "Preparar treino com muitos erros"
    );
    check(
        run_mode(
            3,
            "1\nb\n1\nd\n1\nf\n1\ng\n"
            "1\nh\n1\nj\n1\nk\n1\nl\n"
            "2\ncasa\n",
            1
        ),
        "Vencer treino apos oito erros"
    );
    check(
        training.game.errors == 8 &&
        training.game.state == PS_GAME_WON,
        "Confirmar treino sem limite de erros"
    );
    check(
        unchanged_file(before_length),
        "Erros no treino nao alteram classificacao"
    );
    check(
        prepare_training("Rita", "mesa"),
        "Preparar abandono do treino"
    );
    check(
        run_mode(3, "0\nsim\n", 1),
        "Abandonar treino"
    );
    check(
        training.game.state == PS_GAME_ABANDONED,
        "Confirmar abandono do treino"
    );
    check(
        unchanged_file(before_length),
        "Abandono do treino preserva ficheiro"
    );
    check(
        prepare_solo("Ana", "casa"),
        "Preparar derrota individual"
    );
    check(
        run_mode(
            1,
            "1\nb\n1\nd\n1\nf\n1\ng\n1\nh\n",
            PS_COMPETITION_NO_POINTS
        ),
        "Derrota individual sem pontos"
    );
    check(
        unchanged_file(before_length),
        "Derrota individual preserva ficheiro"
    );
    check(
        prepare_solo("Rita", "mesa"),
        "Preparar abandono individual"
    );
    check(
        run_mode(
            1,
            "0\nsim\n",
            PS_COMPETITION_NO_POINTS
        ),
        "Abandono individual sem pontos"
    );
    check(
        unchanged_file(before_length),
        "Abandono individual preserva ficheiro"
    );
    check(
        ps_duo_start_round(&duo, "mesa"),
        "Preparar abandono duplo"
    );
    check(
        run_mode(
            2,
            "0\nsim\n",
            PS_COMPETITION_NO_POINTS
        ),
        "Abandono duplo sem pontos"
    );
    check(
        unchanged_file(before_length),
        "Abandono duplo preserva ficheiro"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Modalidades sem pontos preservam memoria"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK,
        "Recarregar classificacao apos treino"
    );
    check(
        has_score(&loaded, "Ana", 20, 2) &&
        has_score(&loaded, "Rita", 20, 2),
        "Confirmar pontuacoes inalteradas"
    );
    scores = loaded;
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        prepare_solo("Ana", "casa"),
        "Preparar partida apos recarregamento"
    );
    check(
        run_mode(
            1,
            "2\ncasa\n",
            PS_COMPETITION_SAVED
        ),
        "Acumular pontos apos recarregamento"
    );
    check(
        has_score(&scores, "Ana", 30, 3),
        "Confirmar trinta pontos de Ana"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );
    check(
        ps_duo_init(
            &duo,
            "Ana",
            "Rita",
            PS_UI_EASY
        ),
        "Preparar nova sessao dupla"
    );
    check(
        ps_duo_start_round(&duo, "mesa"),
        "Preparar nova partida dupla"
    );
    check(
        run_mode(
            2,
            "2\nmesa\n",
            PS_COMPETITION_SAVED
        ),
        "Guardar vitoria dupla em modo combinado"
    );
    check(
        has_score(&scores, "Rita", 30, 3),
        "Confirmar trinta pontos de Rita"
    );
    check(
        prepare_solo("João", "casa"),
        "Preparar jogador Unicode"
    );
    check(
        run_mode(
            1,
            "2\ncasa\n",
            PS_COMPETITION_SAVED
        ),
        "Guardar vitoria individual Unicode"
    );
    check(
        ps_duo_init(
            &duo,
            "Luís",
            "JOÃO",
            PS_UI_EASY
        ),
        "Preparar jogador Unicode em modo duplo"
    );
    check(
        ps_duo_start_round(&duo, "mesa"),
        "Preparar partida dupla Unicode"
    );
    check(
        run_mode(
            2,
            "2\nmesa\n",
            PS_COMPETITION_SAVED
        ),
        "Guardar vitoria dupla Unicode"
    );
    check(
        has_score(&scores, "João", 20, 2),
        "Acumular pontos Unicode entre modalidades"
    );
    check(
        ps_scores_count(&scores) == 3,
        "Confirmar tres jogadores distintos"
    );
    check(
        ps_scores_top(
            &scores,
            top,
            PS_SCORE_TOP_LIMIT
        ) == 3,
        "Gerar classificacao partilhada"
    );
    check(
        strcmp(top[0].name, "Ana") == 0 &&
        top[0].points == 30,
        "Confirmar primeira posicao"
    );
    check(
        strcmp(top[1].name, "Rita") == 0 &&
        top[1].points == 30,
        "Confirmar segunda posicao"
    );
    check(
        strcmp(top[2].name, "João") == 0 &&
        top[2].points == 20,
        "Confirmar terceira posicao"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        has_score(&loaded, "Ana", 30, 3) &&
        has_score(&loaded, "Rita", 30, 3) &&
        has_score(&loaded, "João", 20, 2),
        "Confirmar classificacao final em disco"
    );
    check(
        contains("Foram atribuídos 10 pontos."),
        "Confirmar mensagem de pontuacao"
    );
    printf("\n===== CLASSIFICACAO FINAL PARTILHADA =====\n");
    for (size_t i = 0; i < 3; i++) {
        printf(
            "Posição %zu: %s. %lu pontos. %lu vitórias.\n",
            i + 1,
            top[i].name,
            top[i].points,
            top[i].wins
        );
    }
    ps_dictionary_free(&dictionary);
    printf("\n===== RESULTADOS MODALITIES =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}