#include "trainingcommit.h"
#include "scorefile.h"
#include "historyfile.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed;
static unsigned int failed;
static PsHistory history;
static PsHistory loaded;
static PsScores scores;
static PsSoloSession session;
static PsDisplay display;
static PsResultBuffer buffer;
static const char *pending_path = "pending.txt";
static const char *history_path = "history.txt";
static const char *score_path = "scores.txt";
static void check(int condition, const char *label)
{
    if (condition) {
        ++passed;
        printf("PASS: %s\n", label);
    } else {
        ++failed;
        printf("FAIL: %s\n", label);
    }
}
static int prepare(
    const char *name,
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
        "casa",
        5,
        training ? 4 : 3,
        training
    );
}
static PsTrainingCommitResult play(
    const char *commands
)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    PsTrainingCommitResult result;
    if (!input || !output) {
        if (input) {
            fclose(input);
        }
        if (output) {
            fclose(output);
        }
        return PS_TRAININGCOMMIT_ERROR;
    }
    if (fputs(commands, input) == EOF ||
        fflush(input) != 0) {
        fclose(input);
        fclose(output);
        return PS_TRAININGCOMMIT_ERROR;
    }
    rewind(input);
    result = ps_trainingcommit_play(
        input,
        output,
        &session,
        &display,
        &history,
        pending_path,
        history_path,
        score_path,
        "transaction.txt", &buffer
    );
    fclose(input);
    fclose(output);
    return result;
}
static int exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        return 0;
    }
    fclose(file);
    return 1;
}
static int write_text(
    const char *path,
    const char *text
)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (!file) {
        return 0;
    }
    ok = fputs(text, file) != EOF;
    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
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
    length = fread(
        buffer,
        1,
        capacity,
        file
    );
    if (ferror(file) || !feof(file)) {
        fclose(file);
        return 0;
    }
    fclose(file);
    return length;
}
static int record_is(
    size_t index,
    const char *player,
    PsGameState result
)
{
    const PsHistoryEntry *entry =
        ps_history_at(&history, index);
    return entry &&
           entry->mode == PS_HISTORY_TRAINING &&
           entry->result == result &&
           entry->points == 0 &&
           strcmp(entry->player, player) == 0 &&
           ps_history_validate(entry) &&
           ps_matchid_validate(entry->match_id);
}
int main(void)
{
    PsHistoryEntry pending;
    PsHistoryEntry saved_pending;
    unsigned char before[8192];
    unsigned char after[8192];
    size_t before_size;
    size_t after_size;
    int all_valid = 1;
    int all_unique = 1;
    ps_resultbuffer_init(&buffer);
    ps_history_init(&history);
    ps_history_init(&loaded);
    ps_scores_init(&scores);
    ps_display_init(&display);
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel"
    );
    check(
        !exists(history_path),
        "Historico inicialmente inexistente"
    );
    check(
        !exists(pending_path),
        "Pendente inicialmente inexistente"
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
    before_size = read_bytes(
        score_path,
        before,
        sizeof(before)
    );
    check(
        before_size > 0,
        "Guardar copia binaria da classificacao"
    );
    check(
        prepare("João", 1),
        "Preparar primeiro treino"
    );
    check(
        play("2\ncasa\n") ==
            PS_TRAININGCOMMIT_SAVED,
        "Guardar primeiro treino protegido"
    );
    check(
        history.count == 1,
        "Confirmar primeiro registo"
    );
    check(
        record_is(0, "João", PS_GAME_WON),
        "Preservar vitoria e UUID"
    );
    check(
        !exists(pending_path),
        "Eliminar pendente apos sucesso"
    );
    check(
        play("") ==
            PS_TRAININGCOMMIT_NOT_PLAYED,
        "Impedir repeticao de treino terminado"
    );
    check(
        history.count == 1,
        "Repeticao nao duplica historico"
    );
    check(
        write_text(
            "history.txt.tmp",
            "PROTEGIDO"
        ),
        "Criar falha controlada do historico"
    );
    check(
        prepare("Rita", 1),
        "Preparar segundo treino"
    );
    check(play("2\ncasa\n") == PS_TRAININGCOMMIT_BLOCKED,
          "Bloquear temporario antes do treino");
    check(session.game.state == PS_GAME_PLAYING && session.game.attempts == 0,
          "Nao iniciar treino bloqueado");
    check(!buffer.occupied && !exists(pending_path) && history.count == 1,
          "Nao criar resultado nem pendente antes de jogar");
    check(read_bytes("history.txt.tmp", after, sizeof(after)) == 9 &&
          memcmp(after, "PROTEGIDO", 9) == 0, "Preservar temporario original");
    check(remove("history.txt.tmp") == 0, "Remover obstaculo de teste");
    /* Simulate a completed result at the persistence boundary. */
    saved_pending = history.entries[0];
    strcpy(saved_pending.player, "Rita");
    strcpy(saved_pending.winner, "Rita");
    saved_pending.match_id[0] = '\0';
    check(ps_history_assign_id(&saved_pending), "Gerar UUID do segundo resultado");
    check(ps_resultbuffer_store_history(&buffer, &saved_pending), "Conservar resultado terminado");
    check(write_text("history.txt.tmp", "PROTEGIDO"), "Simular falha apos resultado");
    check(!ps_resultbuffer_retry(&buffer, stdout, &scores, &history, score_path,
          history_path, pending_path, "transaction.txt"), "Falha na nova tentativa");
    check(buffer.occupied && ps_historyrecovery_equal(&buffer.entry, &saved_pending),
          "Preservar resultado e UUID em memoria");
    check(ps_pending_load(&pending, pending_path) == PS_PENDING_OK &&
          ps_historyrecovery_equal(&pending, &saved_pending), "Confirmar pendente persistente");
    check(prepare("Luís", 1), "Preparar terceiro treino");
    check(play("2\ncasa\n") == PS_TRAININGCOMMIT_BLOCKED, "Bloquear novo treino");
    check(session.game.state == PS_GAME_PLAYING && session.game.attempts == 0,
          "Preservar treino bloqueado");
    check(remove("history.txt.tmp") == 0, "Remover falha controlada");
    check(ps_resultbuffer_retry(&buffer, stdout, &scores, &history, score_path,
          history_path, pending_path, "transaction.txt"), "Recuperar resultado");
    check(!buffer.occupied && !exists(pending_path), "Libertar resultado confirmado");
    check(history.count == 2 && ps_historyrecovery_equal(ps_history_at(&history, 1),
          &saved_pending), "Preservar UUID original");
    check(!ps_resultbuffer_retry(&buffer, stdout, &scores, &history, score_path,
          history_path, pending_path, "transaction.txt") && history.count == 2,
          "Nao duplicar resultado");
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        play("0\nsim\n") ==
            PS_TRAININGCOMMIT_SAVED,
        "Realizar treino anteriormente bloqueado"
    );
    check(
        record_is(
            2,
            "Luís",
            PS_GAME_ABANDONED
        ),
        "Identificar abandono sem pontos"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );
    check(
        prepare("Ana", 1),
        "Preparar treino combinado"
    );
    check(
        play("2\ncasa\n") ==
            PS_TRAININGCOMMIT_SAVED,
        "Guardar treino combinado"
    );
    check(
        record_is(3, "Ana", PS_GAME_WON),
        "Validar treino combinado"
    );
    check(
        prepare("Ana", 0),
        "Preparar partida competitiva"
    );
    check(
        play("2\ncasa\n") ==
            PS_TRAININGCOMMIT_NOT_PLAYED,
        "Rejeitar competicao no modulo de treino"
    );
    check(
        session.game.state == PS_GAME_PLAYING,
        "Nao executar partida competitiva"
    );
    check(
        write_text(
            pending_path,
            "INVALIDO\n"
        ),
        "Preparar pendente corrompido"
    );
    check(
        prepare("João", 1),
        "Preparar treino com pendente corrompido"
    );
    check(
        play("2\ncasa\n") ==
            PS_TRAININGCOMMIT_BLOCKED,
        "Bloquear treino perante corrupcao"
    );
    check(
        session.game.attempts == 0,
        "Corrupcao impede inicio do treino"
    );
    check(
        exists(pending_path),
        "Preservar pendente corrompido"
    );
    check(
        remove(pending_path) == 0,
        "Remover corrupcao de teste"
    );
    check(
        history.count == 4,
        "Confirmar quatro treinos finais"
    );
    check(
        ps_history_load(
            &loaded,
            history_path
        ) == PS_HISTORYFILE_OK,
        "Recarregar historico final"
    );
    check(
        loaded.count == history.count,
        "Preservar contagem permanente"
    );
    for (size_t i = 0; i < history.count; ++i) {
        const PsHistoryEntry *entry =
            ps_history_at(&history, i);
        const PsHistoryEntry *stored =
            ps_history_at(&loaded, i);
        if (!entry ||
            !stored ||
            !ps_matchid_validate(entry->match_id) ||
            entry->points != 0 ||
            !ps_historyrecovery_equal(
                entry,
                stored
            )) {
            all_valid = 0;
            continue;
        }
        for (size_t j = 0; j < i; ++j) {
            const PsHistoryEntry *previous =
                ps_history_at(&history, j);
            if (!previous ||
                ps_matchid_equal(
                    entry->match_id,
                    previous->match_id
                )) {
                all_unique = 0;
            }
        }
    }
    check(
        all_valid,
        "Preservar todos os registos sem pontos"
    );
    check(
        all_unique,
        "Preservar unicidade dos UUID"
    );
    after_size = read_bytes(
        score_path,
        after,
        sizeof(after)
    );
    check(
        before_size > 0 &&
        before_size == after_size &&
        memcmp(
            before,
            after,
            before_size
        ) == 0,
        "Preservar classificacao byte a byte"
    );
    printf("\n===== HISTORICO FINAL =====\n");
    for (size_t i = 0; i < history.count; ++i) {
        printf(
            "Treino %zu: %s. %s. %lu pontos.\n",
            i + 1,
            history.entries[i].player,
            ps_history_result_name(
                history.entries[i].result
            ),
            history.entries[i].points
        );
        printf(
            "UUID: %s\n",
            history.entries[i].match_id
        );
    }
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
    printf("\n===== RESULTADOS TRAININGCOMMIT =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}
