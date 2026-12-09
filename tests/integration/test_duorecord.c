#include "duorecord.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
static unsigned int passed;
static unsigned int failed;
static PsDuoSession session;
static PsDisplay display;
static PsScores scores;
static PsScores loaded_scores;
static PsHistory history;
static PsHistory loaded;
static PsCompetitionResult competition_result;
static const char *score_path = "duo_scores.txt";
static const char *history_path = "duo_history.txt";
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
    result = ps_duorecord_round(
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
static int has_record(
    const PsHistory *table,
    size_t index,
    const char *guesser,
    const char *chooser,
    const char *winner,
    PsGameState result,
    unsigned long points
)
{
    const PsHistoryEntry *entry =
        ps_history_at(table, index);
    return entry &&
           entry->mode == PS_HISTORY_DUO &&
           strcmp(entry->player, guesser) == 0 &&
           strcmp(entry->opponent, chooser) == 0 &&
           strcmp(entry->winner, winner) == 0 &&
           entry->result == result &&
           entry->points == points &&
           ps_history_validate(entry);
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
    const PsHistoryEntry *entry;
    PsHistoryEntry recovery;
    PsHistory invalid_history;
    PsDuoSession invalid_session;
    FILE *temporary;
    size_t previous_count;
    ps_scores_init(&scores);
    ps_scores_init(&loaded_scores);
    ps_history_init(&history);
    ps_history_init(&loaded);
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
        ps_duo_init(
            &session,
            "João",
            "Rita",
            PS_UI_EASY
        ),
        "Inicializar sessao de dois jogadores"
    );
    check(
        session.chooser == 0 &&
        session.guesser == 1,
        "Confirmar papeis iniciais"
    );
    check(
        ps_duo_start_round(
            &session,
            "casa"
        ),
        "Preparar primeira ronda"
    );
    check(
        play(
            "1\nz\n3\n2\ncasa\n",
            score_path,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar primeira vitoria"
    );
    check(
        competition_result == PS_COMPETITION_SAVED,
        "Guardar pontuacao da primeira ronda"
    );
    check(
        history.count == 1,
        "Historico com um registo"
    );
    check(
        has_record(
            &history,
            0,
            "Rita",
            "João",
            "Rita",
            PS_GAME_WON,
            10
        ),
        "Identificar corretamente os papeis originais"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Atribuir pontos a quem descobriu a palavra"
    );
    check(
        ps_scores_find(&scores, "João") == NULL,
        "Nao atribuir pontos ao outro jogador"
    );
    entry = ps_history_at(&history, 0);
    check(
        entry && strcmp(entry->secret, "casa") == 0,
        "Registar palavra secreta"
    );
    check(
        entry && entry->errors == 1,
        "Registar erro"
    );
    check(
        entry && entry->attempts == 2,
        "Registar tentativas"
    );
    check(
        entry && entry->word_attempts == 1,
        "Registar tentativa de palavra completa"
    );
    check(
        entry && entry->hints == 1,
        "Registar pista utilizada"
    );
    check(
        entry && strlen(entry->timestamp) == 19,
        "Registar data e hora"
    );
    check(
        entry && entry->category == PS_CATEGORY_ALL,
        "Categoria nao especifica"
    );
    check(
        entry && entry->difficulty == PS_UI_EASY,
        "Registar dificuldade"
    );
    check(
        session.rounds_completed == 1,
        "Confirmar primeira ronda concluida"
    );
    check(
        session.chooser == 1 &&
        session.guesser == 0,
        "Trocar papeis apos primeira ronda"
    );
    check(
        strstr(
            buffer,
            "Partida registada no histórico."
        ) != NULL,
        "Confirmacao acessivel do historico"
    );
    check(
        play("", score_path, history_path) ==
            PS_HISTORYRECORD_NOT_PLAYED,
        "Impedir repeticao de ronda concluida"
    );
    check(
        history.count == 1,
        "Impedir duplicacao do historico"
    );
    check(
        has_score(&scores, "Rita", 10, 1),
        "Impedir duplicacao de pontos"
    );
    check(
        ps_duo_start_round(
            &session,
            "mesa"
        ),
        "Preparar segunda ronda"
    );
    check(
        play(
            "1\nb\n1\nd\n1\nf\n1\ng\n1\nh\n",
            score_path,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar derrota de quem tenta descobrir"
    );
    check(
        has_record(
            &history,
            1,
            "João",
            "Rita",
            "Rita",
            PS_GAME_LOST,
            10
        ),
        "Registar vitoria de quem escolheu a palavra"
    );
    check(
        has_score(&scores, "Rita", 20, 2),
        "Atribuir pontos ao vencedor correto"
    );
    entry = ps_history_at(&history, 1);
    check(
        entry && entry->errors == 5,
        "Registar cinco erros"
    );
    check(
        session.chooser == 0 &&
        session.guesser == 1,
        "Restaurar alternancia dos papeis"
    );
    check(
        ps_duo_start_round(
            &session,
            "maçã"
        ),
        "Preparar terceira ronda Unicode"
    );
    check(
        play(
            "0\nsim\n",
            score_path,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar abandono voluntario"
    );
    check(
        competition_result ==
            PS_COMPETITION_NO_POINTS,
        "Abandono sem pontos competitivos"
    );
    check(
        has_record(
            &history,
            2,
            "Rita",
            "João",
            "",
            PS_GAME_ABANDONED,
            0
        ),
        "Abandono sem vencedor"
    );
    entry = ps_history_at(&history, 2);
    check(
        entry &&
        strcmp(entry->secret, "maçã") == 0,
        "Preservar palavra acentuada"
    );
    check(
        has_score(&scores, "Rita", 20, 2),
        "Abandono preserva classificacao"
    );
    check(
        ps_duo_start_round(
            &session,
            "casa"
        ),
        "Preparar quarta ronda"
    );
    check(
        play("", score_path, history_path) ==
            PS_HISTORYRECORD_SAVED,
        "Registar abandono por fim de entrada"
    );
    check(
        has_record(
            &history,
            3,
            "João",
            "Rita",
            "",
            PS_GAME_ABANDONED,
            0
        ),
        "Confirmar papeis no abandono por EOF"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        ps_duo_start_round(
            &session,
            "casa"
        ),
        "Preparar quinta ronda"
    );
    check(
        play(
            "2\ncasa\n",
            score_path,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar ronda visual"
    );
    check(
        has_record(
            &history,
            4,
            "Rita",
            "João",
            "Rita",
            PS_GAME_WON,
            10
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
        ps_duo_start_round(
            &session,
            "mesa"
        ),
        "Preparar sexta ronda"
    );
    check(
        play(
            "2\nmesa\n",
            score_path,
            history_path
        ) == PS_HISTORYRECORD_SAVED,
        "Registar ronda combinada"
    );
    check(
        has_record(
            &history,
            5,
            "João",
            "Rita",
            "João",
            PS_GAME_WON,
            10
        ),
        "Confirmar registo combinado"
    );
    check(
        has_score(&scores, "JOÃO", 10, 1),
        "Consultar pontuacao Unicode"
    );
    check(
        has_score(&scores, "Rita", 30, 3),
        "Confirmar pontuacao acumulada de Rita"
    );
    check(
        session.rounds_completed == 6,
        "Confirmar seis rondas concluidas"
    );
    check(
        session.victories[0] == 1 &&
        session.victories[1] == 3,
        "Confirmar classificacao da sessao"
    );
    check(
        ps_duo_start_round(
            &session,
            "casa"
        ),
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
        "Identificar erro competitivo"
    );
    check(
        has_record(
            &history,
            6,
            "Rita",
            "João",
            "Rita",
            PS_GAME_WON,
            0
        ),
        "Registar vitoria sem pontos guardados"
    );
    check(
        has_score(&scores, "Rita", 30, 3),
        "Preservar pontuacao anterior"
    );
    check(
        ps_duo_start_round(
            &session,
            "mesa"
        ),
        "Preparar falha de historico"
    );
    previous_count = history.count;
    check(
        play(
            "2\nmesa\n",
            score_path,
            "pasta_inexistente/historico.txt"
        ) == PS_HISTORYRECORD_ERROR,
        "Detetar falha de persistencia do historico"
    );
    check(
        competition_result == PS_COMPETITION_SAVED,
        "Pontuacao guardada apesar da falha"
    );
    check(
        history.count == previous_count,
        "Preservar contagem anterior"
    );
    check(
        has_score(&scores, "João", 20, 2),
        "Preservar pontos efetivamente atribuidos"
    );
    check(
        ps_history_load(
            &loaded,
            history_path
        ) == PS_HISTORYFILE_OK &&
        loaded.count == previous_count,
        "Preservar historico anterior em disco"
    );
    check(
        strstr(
            buffer,
            "Os registos anteriores foram preservados."
        ) != NULL,
        "Informar falha de gravacao"
    );
    check(
        ps_history_from_duo(
            &recovery,
            &session.game,
            "João",
            "Rita",
            PS_UI_EASY,
            time(NULL),
            10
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
        "Recuperar ronda sem repetir pontuacao"
    );
    check(
        has_record(
            &history,
            7,
            "João",
            "Rita",
            "João",
            PS_GAME_WON,
            10
        ),
        "Confirmar registo recuperado"
    );
    check(
        has_score(&scores, "João", 20, 2),
        "Recuperacao nao duplica pontos"
    );
    temporary = fopen(
        "duo_history.txt.tmp",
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
        ps_historyrecord_append(
            stdout,
            &history,
            &recovery,
            history_path
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar temporario preexistente"
    );
    check(
        history.count == 8,
        "Preservar oito registos"
    );
    temporary = fopen(
        "duo_history.txt.tmp",
        "rb"
    );
    check(
        temporary != NULL,
        "Preservar ficheiro temporario"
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
        check(
            0,
            "Preservar conteudo do temporario"
        );
    }
    remove("duo_history.txt.tmp");
    check(
        ps_duo_start_round(
            &session,
            "casa"
        ),
        "Preparar testes de argumentos invalidos"
    );
    check(
        play("2\ncasa\n", score_path, "") ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar caminho vazio"
    );
    check(
        play("2\ncasa\n", score_path, NULL) ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar caminho nulo"
    );
    check(
        play("2\ncasa\n", score_path, score_path) ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar caminhos identicos"
    );
    check(
        ps_duorecord_round(
            NULL,
            stdout,
            &session,
            &display,
            &scores,
            score_path,
            &history,
            history_path,
            &competition_result
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar entrada nula"
    );
    check(
        ps_duorecord_round(
            stdin,
            NULL,
            &session,
            &display,
            &scores,
            score_path,
            &history,
            history_path,
            &competition_result
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar saida nula"
    );
    check(
        ps_duorecord_round(
            stdin,
            stdout,
            &session,
            &display,
            &scores,
            score_path,
            &history,
            history_path,
            NULL
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar resultado competitivo nulo"
    );
    invalid_history = history;
    invalid_history.count =
        invalid_history.capacity + 1;
    check(
        ps_duorecord_round(
            stdin,
            stdout,
            &session,
            &display,
            &scores,
            score_path,
            &invalid_history,
            history_path,
            &competition_result
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar historico inconsistente"
    );
    invalid_session = session;
    invalid_session.chooser = 2;
    check(
        ps_duorecord_round(
            stdin,
            stdout,
            &invalid_session,
            &display,
            &scores,
            score_path,
            &history,
            history_path,
            &competition_result
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar papel invalido"
    );
    invalid_session = session;
    invalid_session.chooser =
        invalid_session.guesser;
    check(
        ps_duorecord_round(
            stdin,
            stdout,
            &invalid_session,
            &display,
            &scores,
            score_path,
            &history,
            history_path,
            &competition_result
        ) == PS_HISTORYRECORD_ERROR,
        "Rejeitar papeis coincidentes"
    );
    display.mode = (PsDisplayMode)99;
    check(
        play("2\ncasa\n", score_path, history_path) ==
            PS_HISTORYRECORD_ERROR,
        "Rejeitar apresentacao invalida"
    );
    ps_display_init(&display);
    check(
        session.game.state == PS_GAME_PLAYING &&
        session.round_ready,
        "Argumentos invalidos nao executam ronda"
    );
    check(
        history.count == 8,
        "Confirmar oito registos antes da sessao"
    );
    /*
     * Testar a sessao completa, incluindo preparacao,
     * leitura da palavra e registo automatico.
     */
    {
        FILE *input = tmpfile();
        FILE *output = tmpfile();
        PsDuoSession complete_session;
        int result = 0;
        memset(
            &complete_session,
            0,
            sizeof(complete_session)
        );
        check(
            input != NULL && output != NULL,
            "Preparar sessao completa isolada"
        );
        if (input && output) {
            fputs(
                "Ana\nLuís\n1\n"
                "casa\n2\ncasa\n1\n"
                "mesa\n2\nmesa\n0\n",
                input
            );
            fflush(input);
            rewind(input);
            result = ps_duorecord_session(
                input,
                output,
                &complete_session,
                &display,
                &scores,
                score_path,
                &history,
                history_path
            );
        }
        if (input) {
            fclose(input);
        }
        if (output) {
            fclose(output);
        }
        check(
            result == 1,
            "Executar sessao completa"
        );
        check(
            complete_session.rounds_completed == 2,
            "Concluir duas rondas na sessao completa"
        );
        check(
            complete_session.victories[0] == 1 &&
            complete_session.victories[1] == 1,
            "Confirmar empate na sessao completa"
        );
        check(
            has_record(
                &history,
                8,
                "Luís",
                "Ana",
                "Luís",
                PS_GAME_WON,
                10
            ),
            "Registar primeira ronda da sessao completa"
        );
        check(
            has_record(
                &history,
                9,
                "Ana",
                "Luís",
                "Ana",
                PS_GAME_WON,
                10
            ),
            "Registar segunda ronda da sessao completa"
        );
    }
    check(
        ps_history_load(
            &loaded,
            history_path
        ) == PS_HISTORYFILE_OK,
        "Recarregar historico final"
    );
    check(
        loaded.count == 10,
        "Confirmar dez registos permanentes"
    );
    check(
        ps_scores_load(
            &loaded_scores,
            score_path
        ) == PS_SCOREFILE_OK,
        "Recarregar classificacao final"
    );
    check(
        has_score(&loaded_scores, "João", 20, 2),
        "Confirmar pontuacao final de Joao"
    );
    check(
        has_score(&loaded_scores, "Rita", 30, 3),
        "Confirmar pontuacao final de Rita"
    );
    check(
        has_score(&loaded_scores, "Ana", 10, 1),
        "Confirmar pontuacao final de Ana"
    );
    check(
        has_score(&loaded_scores, "Luís", 10, 1),
        "Confirmar pontuacao final de Luis"
    );
    check(
        loaded_scores.count == 4,
        "Confirmar quatro jogadores competitivos"
    );
    printf(
        "\n===== HISTORICO FINAL DE DOIS JOGADORES =====\n"
    );
    for (size_t i = 0; i < loaded.count; ++i) {
        entry = ps_history_at(&loaded, i);
        if (entry) {
            printf(
                "Registo %zu. "
                "Tentou descobrir: %s. "
                "Escolheu: %s. "
                "Vencedor: %s. "
                "Resultado: %s. "
                "Pontos: %lu.\n",
                i + 1,
                entry->player,
                entry->opponent,
                entry->winner[0] ?
                    entry->winner : "Nenhum",
                ps_history_result_name(entry->result),
                entry->points
            );
            check(
                entry->mode == PS_HISTORY_DUO &&
                ps_history_validate(entry),
                "Validar registo permanente"
            );
        }
    }
    printf("\n===== TESTES DE IDENTIDADE DAS RONDAS =====\n");
    {
        size_t identified = 0;
        size_t legacy = 0;
        int valid = 1;
        int unique = 1;
        int persisted = 1;
        int searchable = 1;
        int won = 0;
        int lost = 0;
        int abandoned = 0;
        int failed_score = 0;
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
            if (current->match_id[0] == '\0') {
                ++legacy;
                continue;
            }
            ++identified;
            if (!ps_matchid_validate(
                    current->match_id
                )) {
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
            if (current->result == PS_GAME_WON) {
                won = 1;
                if (current->points == 0) {
                    failed_score = 1;
                }
            }
            if (current->result == PS_GAME_LOST) {
                lost = 1;
            }
            if (current->result == PS_GAME_ABANDONED) {
                abandoned = 1;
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
            identified == 9,
            "Identificar nove rondas automaticamente"
        );
        check(
            legacy == 1,
            "Preservar registo recuperado manualmente"
        );
        check(
            valid,
            "Validar UUID das rondas"
        );
        check(
            unique,
            "Identificadores das rondas distintos"
        );
        check(
            persisted,
            "Preservar UUID apos carregamento"
        );
        check(
            searchable,
            "Pesquisar rondas por identificador"
        );
        check(
            won,
            "Identificar vitoria de quem adivinha"
        );
        check(
            lost,
            "Identificar derrota de quem adivinha"
        );
        check(
            abandoned,
            "Identificar ronda abandonada"
        );
        check(
            failed_score,
            "Identificar ronda com falha de pontuacao"
        );
        {
            const PsHistoryEntry *first =
                ps_history_at(&history, 8);
            const PsHistoryEntry *second =
                ps_history_at(&history, 9);
            check(
                first && second &&
                ps_matchid_validate(first->match_id) &&
                ps_matchid_validate(second->match_id) &&
                !ps_matchid_equal(
                    first->match_id,
                    second->match_id
                ),
                "Identificar cada ronda da sessao completa"
            );
            check(
                first && second &&
                strcmp(
                    first->player,
                    second->opponent
                ) == 0 &&
                strcmp(
                    first->opponent,
                    second->player
                ) == 0,
                "Preservar identidades e alternancia"
            );
        }
        printf(
            "Rondas identificadas: %zu\n",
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
            ps_duo_init(
                &session,
                "João",
                "Rita",
                PS_UI_EASY
            ),
            "Inicializar primeira sessao identica"
        );
        check(
            ps_duo_start_round(&session, "casa"),
            "Preparar primeira ronda identica"
        );
        check(
            play(
                "2\ncasa\n",
                score_path,
                history_path
            ) == PS_HISTORYRECORD_SAVED,
            "Registar primeira ronda identica"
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
            "Primeira ronda com UUID valido"
        );
        check(
            ps_duo_init(
                &session,
                "João",
                "Rita",
                PS_UI_EASY
            ),
            "Inicializar segunda sessao identica"
        );
        check(
            ps_duo_start_round(&session, "casa"),
            "Preparar segunda ronda identica"
        );
        check(
            play(
                "2\ncasa\n",
                score_path,
                history_path
            ) == PS_HISTORYRECORD_SAVED,
            "Registar segunda ronda identica"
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
            "Segunda ronda com UUID valido"
        );
        check(
            !ps_matchid_equal(first_id, second_id),
            "Distinguir duas rondas identicas"
        );
        check(
            history.count == count_before + 2,
            "Preservar ambas as rondas"
        );
        check(
            has_record(
                &history,
                count_before,
                "Rita",
                "João",
                "Rita",
                PS_GAME_WON,
                10
            ) &&
            has_record(
                &history,
                count_before + 1,
                "Rita",
                "João",
                "Rita",
                PS_GAME_WON,
                10
            ),
            "Preservar papeis e vencedor das rondas"
        );
        check(
            has_score(&scores, "Rita", 50, 5),
            "Atribuir pontos a duas rondas legitimas"
        );
        check(
            play(
                "",
                score_path,
                history_path
            ) == PS_HISTORYRECORD_NOT_PLAYED,
            "Impedir repeticao da ronda terminada"
        );
        check(
            history.count == count_before + 2,
            "Repeticao nao duplica historico"
        );
        check(
            has_score(&scores, "Rita", 50, 5),
            "Repeticao nao duplica pontos"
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
            "Recarregar classificacao permanente"
        );
        check(
            has_score(
                &loaded_scores,
                "Rita",
                50,
                5
            ),
            "Preservar pontuacao permanente de Rita"
        );
        check(
            has_score(
                &loaded_scores,
                "João",
                20,
                2
            ) &&
            has_score(
                &loaded_scores,
                "Ana",
                10,
                1
            ) &&
            has_score(
                &loaded_scores,
                "Luís",
                10,
                1
            ),
            "Preservar pontuacoes dos restantes jogadores"
        );
        check(
            loaded_scores.count == 4,
            "Preservar numero de jogadores competitivos"
        );
        printf("\n===== DEMONSTRACAO DOS UUID =====\n");
        printf("Primeira ronda: %s\n", first_id);
        printf("Segunda ronda: %s\n", second_id);
    }
    ps_history_free(&history);
    ps_history_free(&loaded);
    check(
        history.count == 0 &&
        loaded.count == 0,
        "Libertar memoria"
    );
    printf("\n===== RESULTADOS DUORECORD =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}