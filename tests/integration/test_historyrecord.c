#include "historyrecord.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed;
static unsigned int failed;
static PsScores scores;
static PsScores loaded_scores;
static PsSoloSession session;
static PsDisplay display;
static PsHistory history;
static PsHistory loaded_history;
static PsCompetitionResult competition_result;
static const char *score_path = "record_scores.txt";
static const char *history_path = "record_history.txt";
static char buffer[65536];
static void check(int condition, const char *name)
{
    if (condition) {
        passed++;
        printf("PASS: %s\n", name);
    } else {
        failed++;
        printf("FAIL: %s\n", name);
    }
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
        training ? 4 : 3,
        training
    );
}
static PsHistoryRecordResult play(
    const char *commands,
    const char *scores_destination,
    const char *history_destination
)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    PsHistoryRecordResult result;
    size_t length;
    buffer[0] = '\0';
    if (!input || !output) {
        if (input) {
            fclose(input);
        }
        if (output) {
            fclose(output);
        }
        return PS_HISTORYRECORD_ERROR;
    }
    if (fputs(commands, input) < 0 ||
        fflush(input) != 0) {
        fclose(input);
        fclose(output);
        return PS_HISTORYRECORD_ERROR;
    }
    rewind(input);
    result = ps_historyrecord_solo(
        input,
        output,
        &session,
        &display,
        &scores,
        scores_destination,
        &history,
        history_destination,
        &competition_result
    );
    fclose(input);
    if (fflush(output) != 0) {
        fclose(output);
        return PS_HISTORYRECORD_ERROR;
    }
    rewind(output);
    length = fread(
        buffer,
        1,
        sizeof(buffer) - 1,
        output
    );
    buffer[length] = '\0';
    if (ferror(output) || !feof(output)) {
        fclose(output);
        return PS_HISTORYRECORD_ERROR;
    }
    if (fclose(output) != 0) {
        return PS_HISTORYRECORD_ERROR;
    }
    return result;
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
static int has_record(
    const PsHistory *table,
    size_t index,
    const char *name,
    PsGameState state,
    unsigned long points
)
{
    const PsHistoryEntry *entry =
        ps_history_at(table, index);
    return entry &&
           entry->mode == PS_HISTORY_SOLO &&
           strcmp(entry->player, name) == 0 &&
           entry->result == state &&
           entry->points == points &&
           ps_history_validate(entry);
}
int main(void)
{
    const PsHistoryEntry *entry;
    PsHistoryEntry copy;
    FILE *temporary;
    size_t before;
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
        ps_history_load(&history, history_path) ==
            PS_HISTORYFILE_NOT_FOUND,
        "Historico inicialmente inexistente"
    );
    check(
        ps_scores_load(&scores, score_path) ==
            PS_SCOREFILE_NOT_FOUND,
        "Classificacao inicialmente inexistente"
    );
    check(
        prepare("João", 0),
        "Preparar primeira partida"
    );
    check(
        play(
            "1\nz\n3\n2\ncasa\n",
            score_path,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar automaticamente primeira vitoria"
    );
    check(
        competition_result == PS_COMPETITION_SAVED,
        "Pontuacao guardada com sucesso"
    );
    check(
        history.count == 1,
        "Historico com um registo"
    );
    check(
        has_record(
            &history, 0, "João",
            PS_GAME_WON, 10
        ),
        "Registo de vitoria com dez pontos"
    );
    check(
        has_score(&scores, "JOÃO", 10, 1),
        "Pontuacao Unicode correta"
    );
    entry = ps_history_at(&history, 0);
    check(
        entry && strcmp(entry->secret, "casa") == 0,
        "Palavra secreta registada"
    );
    check(
        entry && entry->errors == 1,
        "Erro registado"
    );
    check(
        entry && entry->attempts == 2,
        "Tentativas registadas"
    );
    check(
        entry && entry->word_attempts == 1,
        "Tentativa de palavra completa registada"
    );
    check(
        entry && entry->hints == 1,
        "Pista registada"
    );
    check(
        entry && strlen(entry->timestamp) == 19,
        "Data e hora registadas"
    );
    check(
        entry && entry->difficulty == PS_UI_EASY,
        "Dificuldade registada"
    );
    check(
        entry && entry->category == PS_CATEGORY_ALL,
        "Categoria registada"
    );
    check(
        entry && strcmp(entry->winner, "João") == 0,
        "Vencedor registado"
    );
    check(
        contains("Partida registada no histórico."),
        "Mensagem de confirmacao acessivel"
    );
    check(
        ps_history_load(
            &loaded_history,
            history_path
        ) == PS_HISTORYFILE_OK,
        "Recarregar historico"
    );
    check(
        has_record(
            &loaded_history, 0, "João",
            PS_GAME_WON, 10
        ),
        "Confirmar vitoria em disco"
    );
    check(
        play("", score_path, history_path) ==
            PS_HISTORYRECORD_NOT_PLAYED,
        "Impedir repeticao da partida concluida"
    );
    check(
        history.count == 1,
        "Impedir duplicacao do historico"
    );
    check(
        has_score(&scores, "João", 10, 1),
        "Impedir duplicacao dos pontos"
    );
    check(
        prepare("Ana", 0),
        "Preparar derrota"
    );
    check(
        play(
            "1\nb\n1\nd\n1\nf\n1\ng\n1\nh\n",
            score_path,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar derrota automaticamente"
    );
    check(
        competition_result ==
            PS_COMPETITION_NO_POINTS,
        "Derrota sem pontuacao"
    );
    check(
        has_record(
            &history, 1, "Ana",
            PS_GAME_LOST, 0
        ),
        "Derrota registada corretamente"
    );
    entry = ps_history_at(&history, 1);
    check(
        entry && entry->errors == 5,
        "Registar cinco erros"
    );
    check(
        entry && entry->winner[0] == '\0',
        "Derrota sem vencedor"
    );
    check(
        ps_scores_find(&scores, "Ana") == NULL,
        "Derrota nao cria jogador competitivo"
    );
    check(
        prepare("Rita", 0),
        "Preparar abandono"
    );
    check(
        play(
            "0\nsim\n",
            score_path,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar abandono automaticamente"
    );
    check(
        has_record(
            &history, 2, "Rita",
            PS_GAME_ABANDONED, 0
        ),
        "Abandono registado corretamente"
    );
    check(
        prepare("Luís", 0),
        "Preparar fim de entrada"
    );
    check(
        play("", score_path, history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar abandono por fim de entrada"
    );
    check(
        has_record(
            &history, 3, "Luís",
            PS_GAME_ABANDONED, 0
        ),
        "Fim de entrada registado"
    );
    check(
        prepare("Treinador", 1),
        "Preparar treino"
    );
    check(
        play("2\ncasa\n", score_path, history_path) ==
            PS_HISTORYRECORD_NOT_PLAYED,
        "Rejeitar treino neste modulo"
    );
    check(
        history.count == 4,
        "Treino nao cria registo individual"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Treino nao executado"
    );
    check(
        prepare("João", 0),
        "Preparar falha de pontuacao"
    );
    check(
        play(
            "2\ncasa\n",
            "pasta_inexistente/pontos.txt",
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Guardar historico apesar da falha de pontos"
    );
    check(
        competition_result == PS_COMPETITION_ERROR,
        "Identificar falha da classificacao"
    );
    check(
        has_record(
            &history, 4, "João",
            PS_GAME_WON, 0
        ),
        "Vitoria sem pontos efetivamente guardados"
    );
    check(
        has_score(&scores, "João", 10, 1),
        "Preservar pontuacao anterior"
    );
    check(
        prepare("Rita", 0),
        "Preparar falha do historico"
    );
    before = history.count;
    check(
        play(
            "2\ncasa\n",
            score_path,
            "pasta_inexistente/historico.txt"
        ) == PS_HISTORYRECORD_ERROR,
        "Detetar falha de gravacao do historico"
    );
    check(
        competition_result == PS_COMPETITION_SAVED,
        "Pontuacao guardada apesar da falha do historico"
    );
    check(
        history.count == before,
        "Restaurar contagem anterior do historico"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Preservar pontos efetivamente atribuidos"
    );
    check(
        contains("Os registos anteriores foram preservados."),
        "Informar falha de persistencia"
    );
    check(
        ps_history_load(
            &loaded_history,
            history_path
        ) == PS_HISTORYFILE_OK &&
        loaded_history.count == before,
        "Historico anterior preservado em disco"
    );
    check(
        ps_history_from_solo(
            &copy,
            &session,
            time(NULL),
            10
        ),
        "Construir registo para recuperar falha"
    );
    check(
        ps_historyrecord_append(
            stdout,
            &history,
            &copy,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Recuperar registo sem repetir pontuacao"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Recuperacao nao duplica pontos"
    );
    check(
        has_record(
            &history, 5, "Rita",
            PS_GAME_WON, 10
        ),
        "Confirmar registo recuperado"
    );
    temporary = fopen(
        "record_history.txt.tmp",
        "wb"
    );
    check(
        temporary != NULL,
        "Criar colisao controlada de temporario"
    );
    if (temporary) {
        fputs("PRESERVAR", temporary);
        fclose(temporary);
    }
    before = history.count;
    check(
        ps_historyrecord_append(
            stdout,
            &history,
            &copy,
            history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar temporario preexistente"
    );
    check(
        history.count == before,
        "Colisao nao altera registos"
    );
    temporary = fopen(
        "record_history.txt.tmp",
        "rb"
    );
    check(
        temporary != NULL,
        "Preservar temporario preexistente"
    );
    if (temporary) {
        char content[32] = {0};
        size_t length = fread(
            content, 1,
            sizeof(content) - 1,
            temporary
        );
        fclose(temporary);
        check(
            length == 9 &&
            strcmp(content, "PRESERVAR") == 0,
            "Conteudo do temporario preservado"
        );
    } else {
        check(0, "Conteudo do temporario preservado");
    }
    remove("record_history.txt.tmp");
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        prepare("Ana", 0),
        "Preparar partida visual"
    );
    check(
        play("2\ncasa\n", score_path, history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar partida em modo visual"
    );
    check(
        has_record(
            &history, 6, "Ana",
            PS_GAME_WON, 10
        ),
        "Confirmar registo visual"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );
    check(
        prepare("ANA", 0),
        "Preparar partida combinada"
    );
    check(
        play("2\ncasa\n", score_path, history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar partida em modo combinado"
    );
    check(
        has_record(
            &history, 7, "ANA",
            PS_GAME_WON, 10
        ),
        "Confirmar registo combinado"
    );
    check(
        has_score(&scores, "Ana", 20, 2),
        "Acumular pontos sem duplicar jogador"
    );
    check(
        prepare("Teste", 0),
        "Preparar argumentos invalidos"
    );
    check(
        play("2\ncasa\n", score_path, "") ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar caminho de historico vazio"
    );
    check(
        play("2\ncasa\n", score_path, NULL) ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar caminho de historico nulo"
    );
    check(
        play("2\ncasa\n", score_path, score_path) ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar caminhos identicos"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Argumentos invalidos nao iniciam partida"
    );
    check(
        ps_historyrecord_append(
            stdout, NULL, &copy, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar historico nulo"
    );
    check(
        ps_historyrecord_append(
            stdout, &history, NULL, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar registo nulo"
    );
    check(
        ps_historyrecord_append(
            NULL, &history, &copy, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar saida nula"
    );
    check(
        history.count == 8,
        "Confirmar oito registos finais"
    );
    check(
        ps_history_load(
            &loaded_history,
            history_path
        ) == PS_HISTORYFILE_OK,
        "Recarregar historico final"
    );
    check(
        loaded_history.count == 8,
        "Confirmar oito registos em disco"
    );
    check(
        ps_scores_load(
            &loaded_scores,
            score_path
        ) == PS_SCOREFILE_OK,
        "Recarregar classificacao final"
    );
    check(
        has_score(&loaded_scores, "João", 10, 1) &&
        has_score(&loaded_scores, "Rita", 10, 1) &&
        has_score(&loaded_scores, "Ana", 20, 2),
        "Confirmar classificacao final"
    );
    printf("\n===== HISTORICO INDIVIDUAL FINAL =====\n");
    for (size_t i = 0; i < loaded_history.count; ++i) {
        entry = ps_history_at(&loaded_history, i);
        if (entry) {
            printf(
                "Registo %zu: %s. %s. %lu pontos.\n",
                i + 1,
                entry->player,
                ps_history_result_name(entry->result),
                entry->points
            );
        }
    }
    printf("\n===== TESTES DE IDENTIDADE INDIVIDUAL =====\n");
    {
        size_t identified = 0;
        size_t legacy = 0;
        int unique = 1;
        int persisted = 1;
        int searchable = 1;
        int valid = 1;
        for (size_t i = 0; i < history.count; ++i) {
            const PsHistoryEntry *current =
                ps_history_at(&history, i);
            const PsHistoryEntry *stored =
                ps_history_at(&loaded_history, i);
            if (!current || !stored) {
                valid = 0;
                persisted = 0;
                continue;
            }
            if (current->match_id[0] == '\0') {
                ++legacy;
                continue;
            }
            ++identified;
            if (!ps_matchid_validate(current->match_id)) {
                valid = 0;
            }
            if (!ps_matchid_equal(
                    current->match_id,
                    stored->match_id
                )) {
                persisted = 0;
            }
            if (ps_history_find_id(
                    &history,
                    current->match_id
                ) != current) {
                searchable = 0;
            }
            for (size_t j = 0; j < i; ++j) {
                const PsHistoryEntry *previous =
                    ps_history_at(&history, j);
                if (previous &&
                    ps_matchid_equal(
                        current->match_id,
                        previous->match_id
                    )) {
                    unique = 0;
                }
            }
        }
        check(
            identified > 0,
            "Existem partidas identificadas"
        );
        check(
            identified + legacy == history.count,
            "Contabilizar todos os registos"
        );
        check(
            valid,
            "Validar todos os UUID individuais"
        );
        check(
            unique,
            "Identificadores individuais distintos"
        );
        check(
            persisted,
            "Preservar UUID apos carregamento"
        );
        check(
            searchable,
            "Pesquisar partidas individuais por UUID"
        );
        check(
            identified >= 7,
            "Identificar partidas registadas automaticamente"
        );
        printf(
            "Partidas identificadas: %zu\n",
            identified
        );
        printf(
            "Registos antigos ou manuais: %zu\n",
            legacy
        );
    }
    {
        size_t count_before = history.count;
        const PsHistoryEntry *last;
        char first_id[PS_MATCHID_CAPACITY] = {0};
        check(
            prepare("Identidade", 0),
            "Preparar primeira partida identica"
        );
        check(
            play("2\ncasa\n", score_path, history_path) ==
                PS_HISTORYRECORD_SAVED,
            "Registar primeira partida identica"
        );
        last = ps_history_at(
            &history,
            count_before
        );
        if (last) {
            memcpy(
                first_id,
                last->match_id,
                sizeof(first_id)
            );
        }
        check(
            ps_matchid_validate(first_id),
            "Primeira partida com UUID valido"
        );
        check(
            prepare("Identidade", 0),
            "Preparar segunda partida identica"
        );
        check(
            play("2\ncasa\n", score_path, history_path) ==
                PS_HISTORYRECORD_SAVED,
            "Registar segunda partida identica"
        );
        last = ps_history_at(
            &history,
            count_before + 1
        );
        check(
            last &&
            ps_matchid_validate(last->match_id),
            "Segunda partida com UUID valido"
        );
        check(
            last &&
            !ps_matchid_equal(
                first_id,
                last->match_id
            ),
            "Distinguir duas partidas identicas"
        );
        check(
            history.count == count_before + 2,
            "Preservar ambas as partidas"
        );
        check(
            has_score(
                &scores,
                "Identidade",
                20,
                2
            ),
            "Preservar regras de pontuacao"
        );
        check(
            play("2\ncasa\n", score_path, history_path) ==
                PS_HISTORYRECORD_NOT_PLAYED,
            "Impedir novo registo da partida terminada"
        );
        check(
            history.count == count_before + 2,
            "Repeticao nao duplica historico"
        );
        check(
            has_score(
                &scores,
                "Identidade",
                20,
                2
            ),
            "Repeticao nao duplica pontos"
        );
        check(
            ps_history_load(
                &loaded_history,
                history_path
            ) == PS_HISTORYFILE_OK,
            "Recarregar historico identificado"
        );
        check(
            loaded_history.count == count_before + 2,
            "Preservar contagem permanente"
        );
        check(
            ps_history_find_id(
                &loaded_history,
                first_id
            ) != NULL,
            "Recuperar primeira identidade permanente"
        );
        {
            FILE *file = fopen(history_path, "rb");
            char signature[128] = {0};
            int version_ok = 0;
            if (file) {
                if (fgets(
                        signature,
                        sizeof(signature),
                        file
                    )) {
                    signature[
                        strcspn(signature, "\r\n")
                    ] = '\0';
                    version_ok = strcmp(
                        signature,
                        PS_HISTORYFILE_SIGNATURE_V2
                    ) == 0;
                }
                fclose(file);
            }
            check(
                version_ok,
                "Confirmar formato permanente V2"
            );
        }
    }
    ps_history_free(&history);
    ps_history_free(&loaded_history);
    printf("\n===== RESULTADOS HISTORYRECORD =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}