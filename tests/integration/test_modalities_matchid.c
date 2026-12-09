#include "historyrecord.h"
#include "trainingrecord.h"
#include "duorecord.h"
#include "historyrecovery.h"
#include "historymigration.h"
#include "matchid.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed;
static unsigned int failed;
static PsHistory history;
static PsHistory loaded;
static PsScores scores;
static PsScores loaded_scores;
static PsDisplay display;
static const char *score_path = "scores.txt";
static const char *history_path = "history.txt";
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
static FILE *commands_file(const char *commands)
{
    FILE *file = tmpfile();
    if (!file) {
        return NULL;
    }
    if (fputs(commands, file) < 0 ||
        fflush(file) != 0) {
        fclose(file);
        return NULL;
    }
    rewind(file);
    return file;
}
static int solo(
    const char *player,
    const char *commands,
    int training
)
{
    PsSoloSession session;
    PsCompetitionResult competition;
    PsHistoryRecordResult result;
    FILE *input;
    FILE *output;
    memset(&session, 0, sizeof(session));
    if (strlen(player) >= sizeof(session.player)) {
        return 0;
    }
    strcpy(session.player, player);
    session.category = PS_CATEGORY_ALL;
    session.difficulty = PS_UI_EASY;
    if (!ps_game_init(
            &session.game,
            "casa",
            5,
            training ? 4 : 3,
            training
        )) {
        return 0;
    }
    input = commands_file(commands);
    output = tmpfile();
    if (!input || !output) {
        if (input) {
            fclose(input);
        }
        if (output) {
            fclose(output);
        }
        return 0;
    }
    if (training) {
        result = ps_trainingrecord_play(
            input,
            output,
            &session,
            &display,
            &history,
            history_path
        );
    } else {
        result = ps_historyrecord_solo(
            input,
            output,
            &session,
            &display,
            &scores,
            score_path,
            &history,
            history_path,
            &competition
        );
    }
    fclose(input);
    fclose(output);
    return result == PS_HISTORYRECORD_SAVED;
}
static int duo(
    PsDuoSession *session,
    const char *word,
    const char *commands
)
{
    FILE *input;
    FILE *output;
    PsCompetitionResult competition;
    PsHistoryRecordResult result;
    if (!ps_duo_start_round(session, word)) {
        return 0;
    }
    input = commands_file(commands);
    output = tmpfile();
    if (!input || !output) {
        if (input) {
            fclose(input);
        }
        if (output) {
            fclose(output);
        }
        return 0;
    }
    result = ps_duorecord_round(
        input,
        output,
        session,
        &display,
        &scores,
        score_path,
        &history,
        history_path,
        &competition
    );
    fclose(input);
    fclose(output);
    return result == PS_HISTORYRECORD_SAVED;
}
static int score_is(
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
static int record_is(
    size_t index,
    PsHistoryMode mode,
    PsGameState state,
    unsigned long points,
    const char *winner
)
{
    const PsHistoryEntry *entry =
        ps_history_at(&history, index);
    return entry &&
           entry->mode == mode &&
           entry->result == state &&
           entry->points == points &&
           strcmp(entry->winner, winner) == 0 &&
           ps_history_validate(entry) &&
           ps_matchid_validate(entry->match_id);
}
static int all_unique(const PsHistory *table)
{
    for (size_t i = 0; i < table->count; ++i) {
        const PsHistoryEntry *first =
            ps_history_at(table, i);
        if (!first ||
            !ps_matchid_validate(first->match_id)) {
            return 0;
        }
        for (size_t j = 0; j < i; ++j) {
            const PsHistoryEntry *second =
                ps_history_at(table, j);
            if (!second ||
                ps_matchid_equal(
                    first->match_id,
                    second->match_id
                )) {
                return 0;
            }
        }
    }
    return 1;
}
static int same_history(
    const PsHistory *first,
    const PsHistory *second
)
{
    if (first->count != second->count) {
        return 0;
    }
    for (size_t i = 0; i < first->count; ++i) {
        if (!ps_historyrecovery_equal(
                ps_history_at(first, i),
                ps_history_at(second, i)
            )) {
            return 0;
        }
    }
    return 1;
}
static size_t read_bytes(
    const char *path,
    unsigned char *buffer,
    size_t capacity
)
{
    FILE *file = fopen(path, "rb");
    size_t length;
    if (!file) {
        return 0;
    }
    length = fread(buffer, 1, capacity, file);
    if (ferror(file) || !feof(file)) {
        fclose(file);
        return 0;
    }
    fclose(file);
    return length;
}
int main(void)
{
    PsDuoSession session;
    PsHistoryEntry recovery;
    const PsHistoryEntry *entry;
    unsigned char before[8192];
    unsigned char after[8192];
    size_t before_size;
    size_t after_size;
    size_t assigned = 0;
    size_t solo_count = 0;
    size_t training_count = 0;
    size_t duo_count = 0;
    unsigned long history_points = 0;
    unsigned long score_points = 0;
    int searchable = 1;
    ps_history_init(&history);
    ps_history_init(&loaded);
    ps_scores_init(&scores);
    ps_scores_init(&loaded_scores);
    ps_display_init(&display);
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
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel"
    );
    check(
        solo("Ana", "2\ncasa\n", 0),
        "Registar primeira partida individual"
    );
    check(
        record_is(
            0,
            PS_HISTORY_SOLO,
            PS_GAME_WON,
            10,
            "Ana"
        ),
        "Identificar vitoria individual"
    );
    check(
        score_is(&scores, "Ana", 10, 1),
        "Confirmar dez pontos individuais"
    );
    before_size = read_bytes(
        score_path,
        before,
        sizeof(before)
    );
    check(
        before_size > 0,
        "Guardar classificacao antes do treino"
    );
    check(
        solo("João", "2\ncasa\n", 1),
        "Registar primeiro treino"
    );
    check(
        record_is(
            1,
            PS_HISTORY_TRAINING,
            PS_GAME_WON,
            0,
            "João"
        ),
        "Identificar treino sem pontos"
    );
    after_size = read_bytes(
        score_path,
        after,
        sizeof(after)
    );
    check(
        before_size > 0 &&
        before_size == after_size &&
        memcmp(before, after, before_size) == 0,
        "Treino preserva classificacao byte a byte"
    );
    check(
        ps_scores_find(&scores, "João") == NULL,
        "Treino nao cria jogador competitivo"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        ps_duo_init(
            &session,
            "Ana",
            "Rita",
            PS_UI_EASY
        ),
        "Inicializar sessao dupla"
    );
    check(
        duo(&session, "casa", "2\ncasa\n"),
        "Registar primeira ronda dupla"
    );
    check(
        record_is(
            2,
            PS_HISTORY_DUO,
            PS_GAME_WON,
            10,
            "Rita"
        ),
        "Identificar primeira ronda dupla"
    );
    check(
        session.chooser == 1 &&
        session.guesser == 0,
        "Confirmar alternancia dos jogadores"
    );
    check(
        duo(&session, "mesa", "2\nmesa\n"),
        "Registar segunda ronda dupla"
    );
    check(
        record_is(
            3,
            PS_HISTORY_DUO,
            PS_GAME_WON,
            10,
            "Ana"
        ),
        "Identificar segunda ronda dupla"
    );
    check(
        session.rounds_completed == 2,
        "Confirmar duas rondas concluidas"
    );
    check(
        score_is(&scores, "Ana", 20, 2),
        "Acumular pontos das modalidades competitivas"
    );
    check(
        score_is(&scores, "Rita", 10, 1),
        "Preservar pontuacao de Rita"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );
    check(
        solo(
            "Ana",
            "1\nb\n1\nd\n1\nf\n1\ng\n1\nh\n",
            0
        ),
        "Registar derrota individual"
    );
    check(
        record_is(
            4,
            PS_HISTORY_SOLO,
            PS_GAME_LOST,
            0,
            ""
        ),
        "Identificar derrota sem pontos"
    );
    check(
        solo("Luís", "0\nsim\n", 1),
        "Registar abandono de treino"
    );
    check(
        record_is(
            5,
            PS_HISTORY_TRAINING,
            PS_GAME_ABANDONED,
            0,
            ""
        ),
        "Identificar treino abandonado"
    );
    check(
        duo(&session, "casa", "0\nsim\n"),
        "Registar abandono de ronda dupla"
    );
    check(
        record_is(
            6,
            PS_HISTORY_DUO,
            PS_GAME_ABANDONED,
            0,
            ""
        ),
        "Identificar ronda dupla abandonada"
    );
    check(
        solo("ANA", "2\ncasa\n", 0),
        "Registar nova partida individual"
    );
    check(
        record_is(
            7,
            PS_HISTORY_SOLO,
            PS_GAME_WON,
            10,
            "ANA"
        ),
        "Identificar nova vitoria individual"
    );
    check(
        solo("João", "2\ncasa\n", 1),
        "Registar novo treino identico"
    );
    check(
        record_is(
            8,
            PS_HISTORY_TRAINING,
            PS_GAME_WON,
            0,
            "João"
        ),
        "Identificar novo treino"
    );
    check(
        history.count == 9,
        "Confirmar nove partidas partilhadas"
    );
    check(
        all_unique(&history),
        "Confirmar unicidade global dos UUID"
    );
    for (size_t i = 0; i < history.count; ++i) {
        entry = ps_history_at(&history, i);
        if (!entry) {
            searchable = 0;
            continue;
        }
        if (entry->mode == PS_HISTORY_SOLO) {
            ++solo_count;
        }
        if (entry->mode == PS_HISTORY_TRAINING) {
            ++training_count;
        }
        if (entry->mode == PS_HISTORY_DUO) {
            ++duo_count;
        }
        history_points += entry->points;
        if (ps_history_find_id(
                &history,
                entry->match_id
            ) != entry) {
            searchable = 0;
        }
    }
    check(
        solo_count == 3,
        "Confirmar tres partidas individuais"
    );
    check(
        training_count == 3,
        "Confirmar tres treinos"
    );
    check(
        duo_count == 3,
        "Confirmar tres rondas duplas"
    );
    check(
        searchable,
        "Pesquisar todos os identificadores"
    );
    check(
        ps_history_load(&loaded, history_path) ==
            PS_HISTORYFILE_OK,
        "Recarregar historico partilhado"
    );
    check(
        loaded.count == 9,
        "Confirmar nove registos permanentes"
    );
    check(
        all_unique(&loaded),
        "Preservar unicidade apos carregamento"
    );
    check(
        same_history(&history, &loaded),
        "Preservar todos os campos e UUID"
    );
    check(
        ps_scores_load(
            &loaded_scores,
            score_path
        ) == PS_SCOREFILE_OK,
        "Recarregar classificacao partilhada"
    );
    check(
        score_is(&loaded_scores, "ana", 30, 3),
        "Confirmar pontuacao final de Ana"
    );
    check(
        score_is(&loaded_scores, "Rita", 10, 1),
        "Confirmar pontuacao final de Rita"
    );
    check(
        loaded_scores.count == 2,
        "Confirmar apenas dois jogadores competitivos"
    );
    check(
        ps_scores_find(
            &loaded_scores,
            "João"
        ) == NULL,
        "Preservar independencia do treino de Joao"
    );
    check(
        ps_scores_find(
            &loaded_scores,
            "Luís"
        ) == NULL,
        "Preservar independencia do treino de Luis"
    );
    for (size_t i = 0; i < loaded_scores.count; ++i) {
        score_points += loaded_scores.entries[i].points;
    }
    check(
        history_points == 40,
        "Confirmar quarenta pontos no historico"
    );
    check(
        score_points == history_points,
        "Confirmar consistencia dos pontos neste cenario"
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
            "Confirmar formato V2 partilhado"
        );
    }
    check(
        ps_history_migrate(
            &loaded,
            history_path,
            &assigned
        ) == PS_HISTORYMIGRATION_UNCHANGED,
        "Historico identificado nao necessita migracao"
    );
    check(
        assigned == 0,
        "Migracao nao substitui UUID existentes"
    );
    check(
        same_history(&history, &loaded),
        "Preservar identidades apos verificacao da migracao"
    );
    printf("\n===== RECUPERACAO SEM DUPLICACOES =====\n");
    before_size = read_bytes(
        history_path,
        before,
        sizeof(before)
    );
    check(
        before_size > 0,
        "Guardar historico antes da recuperacao"
    );
    for (size_t i = 0; i < history.count; ++i) {
        entry = ps_history_at(&history, i);
        if (entry) {
            recovery = *entry;
            check(
                ps_historyrecovery_save(
                    &loaded,
                    &recovery,
                    history_path
                ) == PS_HISTORYRECOVERY_ALREADY_SAVED,
                "Reconhecer partida existente pelo UUID"
            );
        } else {
            check(0, "Obter partida para recuperacao");
        }
    }
    check(
        loaded.count == 9,
        "Recuperacao nao duplica partidas"
    );
    after_size = read_bytes(
        history_path,
        after,
        sizeof(after)
    );
    check(
        before_size > 0 &&
        before_size == after_size &&
        memcmp(before, after, before_size) == 0,
        "Recuperacao preserva historico byte a byte"
    );
    check(
        same_history(&history, &loaded),
        "Recuperacao preserva todos os registos"
    );
    entry = ps_history_at(&history, 0);
    if (entry) {
        recovery = *entry;
        recovery.timestamp[18] =
            recovery.timestamp[18] == '0' ? '1' : '0';
        check(
            ps_historyrecovery_save(
                &loaded,
                &recovery,
                history_path
            ) == PS_HISTORYRECOVERY_CONFLICT,
            "Rejeitar mesmo UUID com dados diferentes"
        );
    } else {
        check(0, "Preparar conflito de identidade");
    }
    check(
        loaded.count == 9,
        "Conflito preserva nove partidas"
    );
    check(
        same_history(&history, &loaded),
        "Conflito preserva dados anteriores"
    );
    check(
        ps_scores_load(
            &loaded_scores,
            score_path
        ) == PS_SCOREFILE_OK,
        "Recarregar classificacao apos recuperacao"
    );
    check(
        score_is(&loaded_scores, "Ana", 30, 3) &&
        score_is(&loaded_scores, "Rita", 10, 1),
        "Recuperacao nao duplica pontos"
    );
    printf("\n===== HISTORICO PARTILHADO =====\n");
    for (size_t i = 0; i < loaded.count; ++i) {
        entry = ps_history_at(&loaded, i);
        if (entry) {
            printf(
                "Partida %zu. %s. %s. %s. %lu pontos.\n",
                i + 1,
                ps_history_mode_name(entry->mode),
                entry->player,
                ps_history_result_name(entry->result),
                entry->points
            );
            printf(
                "UUID: %s\n",
                entry->match_id
            );
        }
    }
    printf("\n===== RESUMO =====\n");
    printf("Partidas individuais: %zu\n", solo_count);
    printf("Treinos: %zu\n", training_count);
    printf("Rondas duplas: %zu\n", duo_count);
    printf("Partidas permanentes: %zu\n", loaded.count);
    printf("Pontos competitivos: %lu\n", score_points);
    ps_history_free(&history);
    ps_history_free(&loaded);
    check(
        history.count == 0 &&
        loaded.count == 0,
        "Libertar memoria"
    );
    check(
        remove(history_path) == 0,
        "Remover historico de teste"
    );
    check(
        remove(score_path) == 0,
        "Remover classificacao de teste"
    );
    printf("\n===== RESULTADOS MODALITIES MATCHID =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}