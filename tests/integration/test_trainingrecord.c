#include "trainingrecord.h"
#include "scorefile.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed;
static unsigned int failed;
static PsHistory history;
static PsHistory loaded;
static PsSoloSession session;
static PsDisplay display;
static PsScores scores;
static PsScores backup;
static PsScores loaded_scores;
static const char *history_path = "training_history.txt";
static const char *score_path = "training_scores.txt";
static char buffer[65536];
static unsigned char before_file[65536];
static unsigned char after_file[65536];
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
static int prepare(
    const char *name,
    const char *word,
    int training
)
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
        word,
        5,
        training ? 4 : 3,
        training
    );
}
static PsHistoryRecordResult play(
    const char *commands,
    const char *destination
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
    result = ps_trainingrecord_play(
        input,
        output,
        &session,
        &display,
        &history,
        destination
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
static int has_record(
    const PsHistory *table,
    size_t index,
    const char *name,
    PsGameState state
)
{
    const PsHistoryEntry *entry =
        ps_history_at(table, index);
    return entry &&
           entry->mode == PS_HISTORY_TRAINING &&
           strcmp(entry->player, name) == 0 &&
           entry->result == state &&
           entry->points == 0 &&
           entry->opponent[0] == '\0' &&
           ps_history_validate(entry);
}
static int snapshot(
    unsigned char *destination,
    size_t capacity,
    size_t *length
)
{
    FILE *file = fopen(score_path, "rb");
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
        after_file,
        sizeof(after_file),
        &current_length
    ) &&
    previous_length == current_length &&
    memcmp(
        before_file,
        after_file,
        current_length
    ) == 0;
}
int main(void)
{
    const PsHistoryEntry *entry;
    const PsScoreEntry *score;
    PsHistoryEntry recovery;
    PsHistory invalid_history;
    size_t before_length = 0;
    size_t previous_count;
    FILE *temporary;
    ps_history_init(&history);
    ps_history_init(&loaded);
    ps_scores_init(&scores);
    ps_scores_init(&loaded_scores);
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
        prepare("João", "casa", 1),
        "Preparar primeiro treino"
    );
    check(
        play("2\ncasa\n", history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar primeira vitoria de treino"
    );
    check(
        session.game.state == PS_GAME_WON,
        "Confirmar vitoria no treino"
    );
    check(
        history.count == 1,
        "Historico com um registo"
    );
    check(
        has_record(
            &history, 0, "João",
            PS_GAME_WON
        ),
        "Registar treino Unicode sem pontos"
    );
    entry = ps_history_at(&history, 0);
    check(
        entry &&
        strcmp(entry->secret, "casa") == 0,
        "Registar palavra secreta"
    );
    check(
        entry &&
        strcmp(entry->winner, "João") == 0,
        "Registar vencedor do treino"
    );
    check(
        entry && strlen(entry->timestamp) == 19,
        "Registar data e hora"
    );
    check(
        contains("Partida registada no histórico."),
        "Confirmacao acessivel do registo"
    );
    check(
        ps_scores_load(&scores, score_path) ==
            PS_SCOREFILE_NOT_FOUND,
        "Treino nao cria ficheiro de pontuacoes"
    );
    check(
        ps_scores_count(&scores) == 0,
        "Treino nao cria jogadores competitivos"
    );
    check(
        play("", history_path) ==
            PS_HISTORYRECORD_NOT_PLAYED,
        "Impedir repeticao do treino terminado"
    );
    check(
        history.count == 1,
        "Impedir duplicacao do historico"
    );
    check(
        ps_scores_record_win(&scores, "Ana"),
        "Preparar classificacao competitiva"
    );
    check(
        ps_scores_save(&scores, score_path) ==
            PS_SCOREFILE_OK,
        "Guardar classificacao de teste"
    );
    backup = scores;
    check(
        snapshot(
            before_file,
            sizeof(before_file),
            &before_length
        ),
        "Guardar copia binaria da classificacao"
    );
    check(
        prepare("Ana", "casa", 1),
        "Preparar treino com oito erros"
    );
    check(
        play(
            "1\nb\n1\nd\n1\nf\n1\ng\n"
            "1\nh\n1\nj\n1\nk\n1\nl\n"
            "2\ncasa\n",
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar vitoria apos oito erros"
    );
    check(
        has_record(
            &history, 1, "Ana",
            PS_GAME_WON
        ),
        "Confirmar segundo treino"
    );
    entry = ps_history_at(&history, 1);
    check(
        entry && entry->errors == 8,
        "Registar oito erros sem limite"
    );
    check(
        entry && entry->attempts == 9,
        "Registar nove tentativas"
    );
    check(
        entry && entry->word_attempts == 1,
        "Registar tentativa completa"
    );
    check(
        unchanged_file(before_length),
        "Treino com erros preserva classificacao"
    );
    check(
        prepare("Rita", "casa", 1),
        "Preparar treino exclusivamente com pistas"
    );
    check(
        play("3\n3\n3\n3\n", history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar vitoria obtida por pistas"
    );
    check(
        has_record(
            &history, 2, "Rita",
            PS_GAME_WON
        ),
        "Confirmar vitoria por pistas sem pontos"
    );
    entry = ps_history_at(&history, 2);
    check(
        entry && entry->hints > 0 &&
        entry->hints <= 4,
        "Registar pistas utilizadas"
    );
    check(
        entry && entry->errors == 0,
        "Registar ausencia de erros"
    );
    check(
        unchanged_file(before_length),
        "Pistas preservam classificacao"
    );
    check(
        prepare("Luís", "mesa", 1),
        "Preparar abandono de treino"
    );
    check(
        play("0\nsim\n", history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar abandono voluntario"
    );
    check(
        has_record(
            &history, 3, "Luís",
            PS_GAME_ABANDONED
        ),
        "Confirmar abandono sem pontos"
    );
    entry = ps_history_at(&history, 3);
    check(
        entry && entry->winner[0] == '\0',
        "Abandono sem vencedor"
    );
    check(
        prepare("Rita", "mesa", 1),
        "Preparar fim de entrada"
    );
    check(
        play("", history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar abandono por fim de entrada"
    );
    check(
        has_record(
            &history, 4, "Rita",
            PS_GAME_ABANDONED
        ),
        "Confirmar abandono por fim de entrada"
    );
    check(
        prepare("Competidor", "casa", 0),
        "Preparar partida competitiva"
    );
    check(
        play("2\ncasa\n", history_path) ==
            PS_HISTORYRECORD_NOT_PLAYED,
        "Rejeitar competicao no modulo de treino"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Competicao nao executada"
    );
    check(
        history.count == 5,
        "Competicao nao altera historico de treino"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        prepare("Ana", "mesa", 1),
        "Preparar treino visual"
    );
    check(
        play("2\nmesa\n", history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar treino visual"
    );
    check(
        has_record(
            &history, 5, "Ana",
            PS_GAME_WON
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
        prepare("João", "maçã", 1),
        "Preparar treino combinado Unicode"
    );
    check(
        play("2\nmaçã\n", history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar treino combinado"
    );
    check(
        has_record(
            &history, 6, "João",
            PS_GAME_WON
        ),
        "Confirmar registo combinado"
    );
    entry = ps_history_at(&history, 6);
    check(
        entry &&
        strcmp(entry->secret, "maçã") == 0,
        "Preservar palavra acentuada"
    );
    check(
        unchanged_file(before_length),
        "Tres modos preservam classificacao"
    );
    check(
        prepare("Rita", "casa", 1),
        "Preparar falha de gravacao"
    );
    previous_count = history.count;
    check(
        play(
            "2\ncasa\n",
            "pasta_inexistente/historico.txt"
        ) == PS_HISTORYRECORD_ERROR,
        "Detetar falha de gravacao do treino"
    );
    check(
        session.game.state == PS_GAME_WON,
        "Preservar resultado do treino"
    );
    check(
        history.count == previous_count,
        "Preservar contagem anterior"
    );
    check(
        contains("Os registos anteriores foram preservados."),
        "Informar falha de persistencia"
    );
    check(
        ps_history_load(&loaded, history_path) ==
            PS_HISTORYFILE_OK &&
        loaded.count == previous_count,
        "Preservar historico anterior em disco"
    );
    check(
        ps_history_from_solo(
            &recovery,
            &session,
            time(NULL),
            0
        ),
        "Construir registo de recuperacao"
    );
    check(
        ps_historyrecord_append(
            stdout,
            &history,
            &recovery,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Recuperar treino sem pontos"
    );
    check(
        has_record(
            &history, 7, "Rita",
            PS_GAME_WON
        ),
        "Confirmar treino recuperado"
    );
    temporary = fopen(
        "training_history.txt.tmp",
        "wb"
    );
    check(
        temporary != NULL,
        "Criar colisao controlada"
    );
    if (temporary) {
        fputs("PRESERVAR", temporary);
        fclose(temporary);
    }
    check(
        prepare("Ana", "casa", 1),
        "Preparar treino com colisao"
    );
    check(
        play("2\ncasa\n", history_path) ==
            PS_HISTORYRECORD_ERROR,
        "Detetar temporario preexistente"
    );
    check(
        history.count == 8,
        "Colisao preserva oito registos"
    );
    temporary = fopen(
        "training_history.txt.tmp",
        "rb"
    );
    check(
        temporary != NULL,
        "Preservar temporario preexistente"
    );
    if (temporary) {
        char content[32] = {0};
        size_t length = fread(
            content,
            1,
            sizeof(content) - 1,
            temporary
        );
        fclose(temporary);
        check(
            length == 9 &&
            strcmp(content, "PRESERVAR") == 0,
            "Preservar conteudo do temporario"
        );
    } else {
        check(0, "Preservar conteudo do temporario");
    }
    remove("training_history.txt.tmp");
    check(
        prepare("Teste", "casa", 1),
        "Preparar argumentos invalidos"
    );
    check(
        play("2\ncasa\n", "") ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar caminho vazio"
    );
    check(
        play("2\ncasa\n", NULL) ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar caminho nulo"
    );
    check(
        ps_trainingrecord_play(
            NULL, stdout,
            &session, &display,
            &history, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar entrada nula"
    );
    check(
        ps_trainingrecord_play(
            stdin, NULL,
            &session, &display,
            &history, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar saida nula"
    );
    check(
        ps_trainingrecord_play(
            stdin, stdout,
            NULL, &display,
            &history, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar sessao nula"
    );
    check(
        ps_trainingrecord_play(
            stdin, stdout,
            &session, NULL,
            &history, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar apresentacao nula"
    );
    check(
        ps_trainingrecord_play(
            stdin, stdout,
            &session, &display,
            NULL, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar historico nulo"
    );
    invalid_history = history;
    invalid_history.count =
        invalid_history.capacity + 1;
    check(
        ps_trainingrecord_play(
            stdin, stdout,
            &session, &display,
            &invalid_history, history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar historico inconsistente"
    );
    display.mode = (PsDisplayMode)99;
    check(
        play("2\ncasa\n", history_path) ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar modo de apresentacao invalido"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Argumentos invalidos nao iniciam treino"
    );
    ps_display_init(&display);
    check(
        memcmp(
            &scores,
            &backup,
            sizeof(scores)
        ) == 0,
        "Classificacao em memoria preservada"
    );
    check(
        unchanged_file(before_length),
        "Classificacao preservada byte a byte"
    );
    check(
        ps_scores_load(
            &loaded_scores,
            score_path
        ) == PS_SCOREFILE_OK,
        "Recarregar classificacao final"
    );
    score = ps_scores_find(
        &loaded_scores,
        "Ana"
    );
    check(
        score &&
        score->points == 10 &&
        score->wins == 1,
        "Preservar pontuacao competitiva de Ana"
    );
    check(
        loaded_scores.count == 1,
        "Treino nao adiciona jogadores competitivos"
    );
    check(
        ps_history_load(&loaded, history_path) ==
            PS_HISTORYFILE_OK,
        "Recarregar historico final"
    );
    check(
        loaded.count == 8,
        "Confirmar oito treinos em disco"
    );
    printf("\n===== HISTORICO FINAL DO TREINO =====\n");
    for (size_t i = 0; i < loaded.count; ++i) {
        entry = ps_history_at(&loaded, i);
        if (entry) {
            printf(
                "Registo %zu: %s. %s. "
                "Erros: %u. Pistas: %u. Pontos: %lu.\n",
                i + 1,
                entry->player,
                ps_history_result_name(entry->result),
                entry->errors,
                entry->hints,
                entry->points
            );
            check(
                entry->mode == PS_HISTORY_TRAINING &&
                entry->points == 0 &&
                ps_history_validate(entry),
                "Validar registo permanente de treino"
            );
        }
    }
    printf("\n===== TESTES DE IDENTIDADE DO TREINO =====\n");
    {
        size_t identified = 0;
        size_t legacy = 0;
        int valid = 1;
        int unique = 1;
        int persisted = 1;
        int searchable = 1;
        int no_points = 1;
        int abandoned = 0;
        int won = 0;
        for (size_t i = 0; i < history.count; ++i) {
            const PsHistoryEntry *current =
                ps_history_at(&history, i);
            const PsHistoryEntry *stored =
                ps_history_at(&loaded, i);
            if (!current || !stored) {
                valid = 0;
                persisted = 0;
                continue;
            }
            if (current->points != 0 ||
                current->mode != PS_HISTORY_TRAINING) {
                no_points = 0;
            }
            if (current->match_id[0] == '\0') {
                ++legacy;
                continue;
            }
            ++identified;
            if (current->result == PS_GAME_WON) {
                won = 1;
            }
            if (current->result == PS_GAME_ABANDONED) {
                abandoned = 1;
            }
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
            identified == 7,
            "Identificar sete treinos automaticamente"
        );
        check(
            legacy == 1,
            "Preservar registo recuperado manualmente"
        );
        check(
            valid,
            "Validar UUID dos treinos"
        );
        check(
            unique,
            "Identificadores de treino distintos"
        );
        check(
            persisted,
            "Preservar UUID apos carregamento"
        );
        check(
            searchable,
            "Pesquisar treinos por identificador"
        );
        check(
            no_points,
            "Preservar treino sem pontos competitivos"
        );
        check(
            won,
            "Identificar treino concluido com vitoria"
        );
        check(
            abandoned,
            "Identificar treino abandonado"
        );
        printf(
            "Treinos identificados: %zu\n",
            identified
        );
        printf(
            "Registos manuais sem UUID: %zu\n",
            legacy
        );
    }
    {
        size_t count_before = history.count;
        const PsHistoryEntry *last;
        char first_id[PS_MATCHID_CAPACITY] = {0};
        char second_id[PS_MATCHID_CAPACITY] = {0};
        check(
            prepare("Identidade", "casa", 1),
            "Preparar primeiro treino identico"
        );
        check(
            play("2\ncasa\n", history_path) ==
                PS_HISTORYRECORD_SAVED,
            "Registar primeiro treino identico"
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
            "Primeiro treino com UUID valido"
        );
        check(
            prepare("Identidade", "casa", 1),
            "Preparar segundo treino identico"
        );
        check(
            play("2\ncasa\n", history_path) ==
                PS_HISTORYRECORD_SAVED,
            "Registar segundo treino identico"
        );
        last = ps_history_at(
            &history,
            count_before + 1
        );
        if (last) {
            memcpy(
                second_id,
                last->match_id,
                sizeof(second_id)
            );
        }
        check(
            ps_matchid_validate(second_id),
            "Segundo treino com UUID valido"
        );
        check(
            !ps_matchid_equal(first_id, second_id),
            "Distinguir dois treinos identicos"
        );
        check(
            history.count == count_before + 2,
            "Preservar ambos os treinos"
        );
        check(
            last && last->points == 0,
            "Novo treino sem pontos"
        );
        check(
            ps_scores_find(
                &scores,
                "Identidade"
            ) == NULL,
            "Treino nao cria jogador competitivo"
        );
        check(
            play("2\ncasa\n", history_path) ==
                PS_HISTORYRECORD_NOT_PLAYED,
            "Impedir repeticao do treino terminado"
        );
        check(
            history.count == count_before + 2,
            "Repeticao nao duplica historico"
        );
        check(
            ps_history_load(
                &loaded,
                history_path
            ) == PS_HISTORYFILE_OK,
            "Recarregar historico identificado"
        );
        check(
            loaded.count == count_before + 2,
            "Preservar contagem permanente"
        );
        check(
            ps_history_find_id(
                &loaded,
                first_id
            ) != NULL,
            "Recuperar primeira identidade"
        );
        check(
            ps_history_find_id(
                &loaded,
                second_id
            ) != NULL,
            "Recuperar segunda identidade"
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
        check(
            ps_scores_load(
                &loaded_scores,
                score_path
            ) == PS_SCOREFILE_OK,
            "Recarregar classificacao apos novos treinos"
        );
        check(
            loaded_scores.count == 1,
            "Preservar numero de jogadores competitivos"
        );
        check(
            ps_scores_find(
                &loaded_scores,
                "Identidade"
            ) == NULL,
            "Treinos nao alteram classificacao permanente"
        );
        printf("\n===== DEMONSTRACAO DOS UUID =====\n");
        printf("Primeiro treino: %s\n", first_id);
        printf("Segundo treino: %s\n", second_id);
    }
    ps_history_free(&history);
    ps_history_free(&loaded);
    check(
        history.count == 0 &&
        loaded.count == 0,
        "Libertar memoria"
    );
    printf("\n===== RESULTADOS TRAININGRECORD =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}