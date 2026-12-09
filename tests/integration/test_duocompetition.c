#include "duocompetition.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
static unsigned int passed;
static unsigned int failed;
static PsScores scores;
static PsScores loaded;
static PsScores backup;
static PsDuoSession session;
static PsDisplay display;
static char buffer[65536];
static const char *path = "duo_scores.txt";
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
static int contains(const char *text)
{
    return strstr(buffer, text) != NULL;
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
    *result = ps_duocompetition_round(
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
static int run_session(
    const char *commands,
    const char *destination,
    int *result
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
    *result = ps_duocompetition_session(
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
int main(void)
{
    PsCompetitionResult result;
    int session_result;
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
        ps_duo_init(
            &session,
            "Ana",
            "Rita",
            PS_UI_EASY
        ),
        "Preparar dois jogadores"
    );
    check(
        session.chooser == 0 &&
        session.guesser == 1,
        "Confirmar funcoes iniciais"
    );
    check(
        ps_duo_start_round(&session, "casa"),
        "Preparar primeira partida"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria de quem adivinha"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Atribuir dez pontos a Rita"
    );
    check(
        ps_scores_find(&scores, "Ana") == NULL,
        "Nao atribuir pontos a quem escolheu"
    );
    check(
        session.victories[1] == 1,
        "Registar vitoria na sessao"
    );
    check(
        session.rounds_completed == 1,
        "Registar primeira partida terminada"
    );
    check(
        session.chooser == 1 &&
        session.guesser == 0,
        "Trocar funcoes apos vitoria"
    );
    check(
        !session.round_ready,
        "Marcar partida como terminada"
    );
    check(
        contains("Vencedor: Rita."),
        "Informar vencedor correto"
    );
    check(
        contains("Foram atribuídos 10 pontos."),
        "Informar pontos atribuidos"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        has_score(&loaded, "Rita", 10, 1),
        "Confirmar primeira vitoria em disco"
    );
    backup = scores;
    check(
        play("", path, &result) &&
        result == PS_COMPETITION_ERROR,
        "Impedir repeticao da partida"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Impedir duplicacao de pontos"
    );
    check(
        ps_duo_start_round(&session, "mesa"),
        "Preparar segunda partida"
    );
    check(
        play("2\nmesa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria de Ana"
    );
    check(
        has_score(&scores, "Ana", 10, 1),
        "Atribuir dez pontos a Ana"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Preservar pontuacao de Rita"
    );
    check(
        session.victories[0] == 1 &&
        session.victories[1] == 1,
        "Confirmar empate na sessao"
    );
    check(
        session.chooser == 0 &&
        session.guesser == 1,
        "Restaurar funcoes iniciais"
    );
    check(
        ps_duo_start_round(&session, "casa"),
        "Preparar derrota de quem adivinha"
    );
    check(
        play(
            "1\nb\n1\nd\n1\nf\n1\ng\n1\nh\n",
            path,
            &result
        ) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria de quem escolheu"
    );
    check(
        session.game.state == PS_GAME_LOST,
        "Confirmar derrota de quem adivinha"
    );
    check(
        has_score(&scores, "Ana", 20, 2),
        "Atribuir pontos a quem escolheu"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Nao atribuir pontos ao derrotado"
    );
    check(
        contains("Vencedor: Ana."),
        "Informar vencedor apos derrota"
    );
    check(
        session.victories[0] == 2 &&
        session.victories[1] == 1,
        "Confirmar resultados da sessao"
    );
    check(
        session.rounds_completed == 3,
        "Confirmar tres partidas terminadas"
    );
    check(
        session.chooser == 1 &&
        session.guesser == 0,
        "Trocar funcoes apos derrota"
    );
    backup = scores;
    check(
        ps_duo_start_round(&session, "mesa"),
        "Preparar abandono"
    );
    check(
        play("0\nsim\n", path, &result) &&
        result == PS_COMPETITION_NO_POINTS,
        "Abandonar sem pontos"
    );
    check(
        session.game.state == PS_GAME_ABANDONED,
        "Confirmar estado de abandono"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Abandono preserva classificacao"
    );
    check(
        session.victories[0] == 2 &&
        session.victories[1] == 1,
        "Abandono nao atribui vitorias"
    );
    check(
        session.rounds_completed == 4,
        "Contabilizar partida abandonada"
    );
    check(
        session.chooser == 0 &&
        session.guesser == 1,
        "Trocar funcoes apos abandono"
    );
    check(
        contains("Não foram atribuídos pontos competitivos."),
        "Informar ausencia de pontos"
    );
    check(
        ps_duo_start_round(&session, "casa"),
        "Preparar fim de entrada"
    );
    check(
        play("", path, &result) &&
        result == PS_COMPETITION_NO_POINTS,
        "Fim de entrada sem pontos"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Fim de entrada preserva classificacao"
    );
    check(
        ps_duo_start_round(&session, "mesa"),
        "Preparar falha de persistencia"
    );
    check(
        play(
            "2\nmesa\n",
            "pasta_inexistente/pontos.txt",
            &result
        ) &&
        result == PS_COMPETITION_ERROR,
        "Detetar falha de gravacao"
    );
    check(
        session.game.state == PS_GAME_WON,
        "Preservar resultado apesar da falha"
    );
    check(
        !session.round_ready,
        "Impedir repeticao apos falha"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Preservar classificacao em memoria"
    );
    check(
        contains("A classificação anterior foi preservada."),
        "Informar falha de persistencia"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        has_score(&loaded, "Ana", 20, 2) &&
        has_score(&loaded, "Rita", 10, 1),
        "Preservar classificacao em disco"
    );
    check(
        ps_duo_init(
            &session,
            "João",
            "Luís",
            PS_UI_EASY
        ),
        "Preparar jogadores Unicode"
    );
    check(
        ps_duo_start_round(&session, "casa"),
        "Preparar partida Unicode"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria de jogador Unicode"
    );
    check(
        has_score(&scores, "LUÍS", 10, 1),
        "Consultar nome Unicode em maiusculas"
    );
    check(
        ps_duo_start_round(&session, "mesa"),
        "Preparar segunda partida Unicode"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        play("2\nmesa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria no modo visual"
    );
    check(
        has_score(&scores, "João", 10, 1),
        "Confirmar pontos no modo visual"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );
    check(
        ps_duo_start_round(&session, "casa"),
        "Preparar partida combinada"
    );
    check(
        play("2\ncasa\n", path, &result) &&
        result == PS_COMPETITION_SAVED,
        "Guardar vitoria no modo combinado"
    );
    check(
        has_score(&scores, "Luís", 20, 2),
        "Acumular pontos no modo combinado"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        loaded.count == 4,
        "Confirmar quatro jogadores em disco"
    );
    backup = scores;
    check(
        ps_duo_start_round(&session, "mesa"),
        "Preparar validacao de argumentos"
    );
    check(
        play("2\nmesa\n", "", &result) &&
        result == PS_COMPETITION_ERROR,
        "Rejeitar caminho vazio"
    );
    check(
        play("2\nmesa\n", NULL, &result) &&
        result == PS_COMPETITION_ERROR,
        "Rejeitar caminho nulo"
    );
    check(
        ps_duocompetition_round(
            NULL, stdout, &session,
            &display, &scores, path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar entrada nula"
    );
    check(
        ps_duocompetition_round(
            stdin, NULL, &session,
            &display, &scores, path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar saida nula"
    );
    check(
        ps_duocompetition_round(
            stdin, stdout, NULL,
            &display, &scores, path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar sessao nula"
    );
    check(
        ps_duocompetition_round(
            stdin, stdout, &session,
            NULL, &scores, path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar apresentacao nula"
    );
    check(
        ps_duocompetition_round(
            stdin, stdout, &session,
            &display, NULL, path
        ) == PS_COMPETITION_ERROR,
        "Rejeitar classificacao nula"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Argumentos invalidos nao iniciam partida"
    );
    session.game.training = 1;
    check(
        play("2\nmesa\n", path, &result) &&
        result == PS_COMPETITION_ERROR,
        "Rejeitar treino em competicao dupla"
    );
    session.game.training = 0;
    session.rounds_completed = UINT_MAX;
    check(
        play("2\nmesa\n", path, &result) &&
        result == PS_COMPETITION_ERROR,
        "Proteger limite do contador de partidas"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Validacoes preservam classificacao"
    );
    check(
        run_session(
            "Ana\nRita\n0\n",
            path,
            &session_result
        ) &&
        session_result == 0,
        "Cancelar preparacao da sessao"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Cancelamento nao atribui pontos"
    );
    check(
        run_session(
            "Ana\nRita\n1\n",
            path,
            &session_result
        ) &&
        session_result == 1,
        "Cancelar introducao da palavra"
    );
    check(
        memcmp(&scores, &backup, sizeof(scores)) == 0,
        "Palavra cancelada nao atribui pontos"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel para sessao"
    );
    check(
        run_session(
            "Ana\nRita\n1\n"
            "casa\n2\ncasa\n1\n"
            "mesa\n2\nmesa\n0\n",
            path,
            &session_result
        ) &&
        session_result == 1,
        "Executar sessao completa de duas partidas"
    );
    check(
        session.rounds_completed == 2,
        "Confirmar duas partidas na sessao completa"
    );
    check(
        session.victories[0] == 1 &&
        session.victories[1] == 1,
        "Confirmar empate na sessao completa"
    );
    check(
        has_score(&scores, "Ana", 30, 3),
        "Acumular pontos permanentes de Ana"
    );
    check(
        has_score(&scores, "Rita", 20, 2),
        "Acumular pontos permanentes de Rita"
    );
    check(
        contains("Sessão competitiva terminada."),
        "Informar encerramento da sessao"
    );
    check(
        contains("Regresso ao menu principal."),
        "Informar regresso ao menu"
    );
    check(
        ps_scores_load(&loaded, path) ==
            PS_SCOREFILE_OK &&
        has_score(&loaded, "Ana", 30, 3) &&
        has_score(&loaded, "Rita", 20, 2) &&
        has_score(&loaded, "João", 10, 1) &&
        has_score(&loaded, "Luís", 20, 2),
        "Confirmar classificacao permanente final"
    );
    printf("\n===== DEMONSTRACAO DA SESSAO =====\n");
    printf("%s\n", buffer);
    printf("\n===== RESULTADOS DUOCOMPETITION =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}