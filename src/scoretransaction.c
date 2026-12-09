#include "scoretransaction.h"
#include "historyrecovery.h"
#include "matchid.h"
#include "input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#endif
static int valid_path(const char *path)
{
    return path &&
           path[0] != '\0' &&
           strlen(path) <= 4096;
}
static int safe_field(const char *text)
{
    return text && !strpbrk(text, "\t\r\n");
}
static int valid_entry(const PsHistoryEntry *entry)
{
    return entry &&
           ps_history_validate(entry) &&
           ps_matchid_validate(entry->match_id) &&
           entry->mode != PS_HISTORY_TRAINING &&
           entry->points == PS_SCORE_WIN_POINTS &&
           entry->winner[0] != '\0' &&
           safe_field(entry->timestamp) &&
           safe_field(entry->player) &&
           safe_field(entry->opponent) &&
           safe_field(entry->winner) &&
           safe_field(entry->secret);
}
int ps_scoretransaction_validate(
    const PsScoreTransaction *transaction
)
{
    return transaction &&
           valid_entry(&transaction->entry) &&
           ps_scoretransition_validate(
               &transaction->transition
           ) &&
           strcmp(
               transaction->entry.winner,
               transaction->transition.winner
           ) == 0;
}
int ps_scoretransaction_prepare(
    PsScoreTransaction *transaction,
    const PsHistoryEntry *entry,
    const PsScores *scores
)
{
    PsScoreTransaction *temporary;
    if (!transaction ||
        !valid_entry(entry) ||
        !ps_scoretransition_valid_scores(scores)) {
        return 0;
    }
    temporary = calloc(1, sizeof(*temporary));
    if (!temporary) {
        return 0;
    }
    temporary->entry = *entry;
    if (!ps_scoretransition_prepare(
            &temporary->transition,
            scores,
            entry->winner
        ) ||
        !ps_scoretransaction_validate(temporary)) {
        free(temporary);
        return 0;
    }
    *transaction = *temporary;
    free(temporary);
    return 1;
}
int ps_scoretransaction_equal(
    const PsScoreTransaction *first,
    const PsScoreTransaction *second
)
{
    return ps_scoretransaction_validate(first) &&
           ps_scoretransaction_validate(second) &&
           ps_historyrecovery_equal(
               &first->entry,
               &second->entry
           ) &&
           ps_scoretransition_equal(
               &first->transition.before,
               &second->transition.before
           ) &&
           ps_scoretransition_equal(
               &first->transition.after,
               &second->transition.after
           );
}
static FILE *exclusive_open(const char *path)
{
#ifdef _WIN32
    HANDLE handle;
    int fd;
    FILE *file;
    handle = CreateFileA(
        path,
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (handle == INVALID_HANDLE_VALUE) {
        return NULL;
    }
    fd = _open_osfhandle(
        (intptr_t)handle,
        _O_WRONLY | _O_BINARY
    );
    if (fd == -1) {
        CloseHandle(handle);
        remove(path);
        return NULL;
    }
    file = _fdopen(fd, "wb");
    if (!file) {
        _close(fd);
        remove(path);
    }
    return file;
#else
    return fopen(path, "wbx");
#endif
}
static int publish_file(
    const char *temporary,
    const char *path
)
{
#ifdef _WIN32
    return MoveFileExA(
        temporary,
        path,
        MOVEFILE_WRITE_THROUGH
    ) != 0;
#else
    (void)temporary;
    (void)path;
    return 0;
#endif
}
static int write_entry(
    FILE *file,
    const PsHistoryEntry *entry
)
{
    return fprintf(
        file,
        "%s\t%d\t%s\t%s\t%s\t%d\t%d\t%s\t%d\t%u\t%u\t%u\t%u\t%lu\t%s\n",
        entry->timestamp,
        (int)entry->mode,
        entry->player,
        entry->opponent,
        entry->winner,
        (int)entry->category,
        (int)entry->difficulty,
        entry->secret,
        (int)entry->result,
        entry->errors,
        entry->attempts,
        entry->word_attempts,
        entry->hints,
        entry->points,
        entry->match_id
    ) >= 0;
}
static int write_transaction(
    FILE *file,
    const PsScoreTransaction *transaction
)
{
    size_t i;
    const PsScores *before =
        &transaction->transition.before;
    if (fprintf(
            file,
            "%s\n",
            PS_SCORETRANSACTION_SIGNATURE
        ) < 0 ||
        !write_entry(file, &transaction->entry) ||
        fprintf(file, "%zu\n", before->count) < 0) {
        return 0;
    }
    for (i = 0; i < before->count; ++i) {
        const PsScoreEntry *entry =
            &before->entries[i];
        if (fprintf(
                file,
                "%s\t%lu\t%lu\n",
                entry->name,
                entry->points,
                entry->wins
            ) < 0) {
            return 0;
        }
    }
    return 1;
}
static int parse_number(
    const char *text,
    unsigned long maximum,
    unsigned long *value
)
{
    const char *p;
    char *end;
    unsigned long number;
    if (!text || !text[0] || !value) {
        return 0;
    }
    for (p = text; *p; ++p) {
        if (*p < '0' || *p > '9') {
            return 0;
        }
    }
    errno = 0;
    number = strtoul(text, &end, 10);
    if (errno == ERANGE ||
        *end != '\0' ||
        number > maximum) {
        return 0;
    }
    *value = number;
    return 1;
}
static int copy_field(
    char *destination,
    size_t capacity,
    const char *source
)
{
    size_t length = strlen(source);
    if (length >= capacity) {
        return 0;
    }
    memcpy(destination, source, length + 1);
    return 1;
}
static int split_fields(
    char *line,
    char **fields,
    size_t expected
)
{
    size_t count = 1;
    char *p;
    if (!line || !fields || expected == 0) {
        return 0;
    }
    fields[0] = line;
    for (p = line; *p; ++p) {
        if (*p == '\t') {
            if (count >= expected) {
                return 0;
            }
            *p = '\0';
            fields[count++] = p + 1;
        }
    }
    return count == expected;
}
static int parse_entry(
    char *line,
    PsHistoryEntry *entry
)
{
    char *fields[15];
    unsigned long value;
    memset(entry, 0, sizeof(*entry));
    if (!split_fields(line, fields, 15)) {
        return 0;
    }
    if (!copy_field(
            entry->timestamp,
            sizeof(entry->timestamp),
            fields[0]
        ) ||
        !copy_field(
            entry->player,
            sizeof(entry->player),
            fields[2]
        ) ||
        !copy_field(
            entry->opponent,
            sizeof(entry->opponent),
            fields[3]
        ) ||
        !copy_field(
            entry->winner,
            sizeof(entry->winner),
            fields[4]
        ) ||
        !copy_field(
            entry->secret,
            sizeof(entry->secret),
            fields[7]
        ) ||
        !copy_field(
            entry->match_id,
            sizeof(entry->match_id),
            fields[14]
        )) {
        return 0;
    }
    if (!parse_number(fields[1], 3, &value)) {
        return 0;
    }
    entry->mode = (PsHistoryMode)value;
    if (!parse_number(
            fields[5],
            PS_CATEGORY_COUNT - 1,
            &value
        )) {
        return 0;
    }
    entry->category = (PsCategory)value;
    if (!parse_number(fields[6], 3, &value)) {
        return 0;
    }
    entry->difficulty = (PsUiDifficulty)value;
    if (!parse_number(
            fields[8],
            PS_GAME_ABANDONED,
            &value
        )) {
        return 0;
    }
    entry->result = (PsGameState)value;
    if (!parse_number(fields[9], UINT_MAX, &value)) {
        return 0;
    }
    entry->errors = (unsigned int)value;
    if (!parse_number(fields[10], UINT_MAX, &value)) {
        return 0;
    }
    entry->attempts = (unsigned int)value;
    if (!parse_number(fields[11], UINT_MAX, &value)) {
        return 0;
    }
    entry->word_attempts = (unsigned int)value;
    if (!parse_number(fields[12], UINT_MAX, &value)) {
        return 0;
    }
    entry->hints = (unsigned int)value;
    if (!parse_number(fields[13], ULONG_MAX, &value)) {
        return 0;
    }
    entry->points = value;
    return valid_entry(entry);
}
PsScoreTransactionResult ps_scoretransaction_load(
    PsScoreTransaction *transaction,
    const char *path
)
{
    FILE *file;
    PsScoreTransaction *temporary;
    PsScores *before;
    PsHistoryEntry entry;
    PsScoreTransactionResult result =
        PS_SCORETRANSACTION_INVALID;
    char line[2048];
    char *fields[3];
    unsigned long count;
    unsigned long points;
    unsigned long wins;
    unsigned long i;
    if (!transaction || !valid_path(path)) {
        return PS_SCORETRANSACTION_INVALID;
    }
    file = fopen(path, "rb");
    if (!file) {
        return errno == ENOENT
            ? PS_SCORETRANSACTION_NOT_FOUND
            : PS_SCORETRANSACTION_IO_ERROR;
    }
    temporary = calloc(1, sizeof(*temporary));
    before = calloc(1, sizeof(*before));
    if (!temporary || !before) {
        free(temporary);
        free(before);
        fclose(file);
        return PS_SCORETRANSACTION_IO_ERROR;
    }
    ps_scores_init(before);
    if (ps_read_line(file, line, sizeof(line)) !=
            PS_INPUT_OK ||
        strcmp(
            line,
            PS_SCORETRANSACTION_SIGNATURE
        ) != 0) {
        goto cleanup;
    }
    if (ps_read_line(file, line, sizeof(line)) !=
            PS_INPUT_OK ||
        !parse_entry(line, &entry)) {
        goto cleanup;
    }
    if (ps_read_line(file, line, sizeof(line)) !=
            PS_INPUT_OK ||
        !parse_number(
            line,
            PS_SCORE_MAX_PLAYERS,
            &count
        )) {
        goto cleanup;
    }
    for (i = 0; i < count; ++i) {
        if (ps_read_line(file, line, sizeof(line)) !=
                PS_INPUT_OK ||
            !split_fields(line, fields, 3) ||
            !ps_validate_name(fields[0]) ||
            strlen(fields[0]) >= PS_SCORE_NAME_CAPACITY ||
            !parse_number(
                fields[1],
                ULONG_MAX,
                &points
            ) ||
            !parse_number(
                fields[2],
                ULONG_MAX,
                &wins
            ) ||
            wins > ULONG_MAX / PS_SCORE_WIN_POINTS ||
            points != wins * PS_SCORE_WIN_POINTS ||
            ps_scores_find(before, fields[0]) ||
            !ps_scores_register(before, fields[0])) {
            goto cleanup;
        }
        before->entries[before->count - 1].points =
            points;
        before->entries[before->count - 1].wins =
            wins;
    }
    if (ps_read_line(file, line, sizeof(line)) !=
        PS_INPUT_EOF) {
        goto cleanup;
    }
    if (!ps_scoretransaction_prepare(
            temporary,
            &entry,
            before
        )) {
        goto cleanup;
    }
    result = PS_SCORETRANSACTION_OK;
cleanup:
    if (ferror(file)) {
        result = PS_SCORETRANSACTION_IO_ERROR;
    }
    if (fclose(file) != 0) {
        result = PS_SCORETRANSACTION_IO_ERROR;
    }
    if (result == PS_SCORETRANSACTION_OK) {
        *transaction = *temporary;
    }
    free(before);
    free(temporary);
    return result;
}
PsScoreTransactionResult ps_scoretransaction_save(
    const PsScoreTransaction *transaction,
    const char *path
)
{
    PsScoreTransaction *existing;
    PsScoreTransactionResult status;
    char *temporary;
    FILE *file;
    size_t length;
    int ok;
    if (!valid_path(path) ||
        !ps_scoretransaction_validate(transaction)) {
        return PS_SCORETRANSACTION_INVALID;
    }
    existing = malloc(sizeof(*existing));
    if (!existing) {
        return PS_SCORETRANSACTION_IO_ERROR;
    }
    status = ps_scoretransaction_load(existing, path);
    if (status == PS_SCORETRANSACTION_OK) {
        int equal = ps_scoretransaction_equal(
            transaction,
            existing
        );
        free(existing);
        return equal
            ? PS_SCORETRANSACTION_OK
            : PS_SCORETRANSACTION_EXISTS;
    }
    free(existing);
    if (status != PS_SCORETRANSACTION_NOT_FOUND) {
        return status;
    }
    length = strlen(path);
    temporary = malloc(length + 5);
    if (!temporary) {
        return PS_SCORETRANSACTION_IO_ERROR;
    }
    memcpy(temporary, path, length);
    memcpy(temporary + length, ".tmp", 5);
    file = exclusive_open(temporary);
    if (!file) {
        free(temporary);
        return PS_SCORETRANSACTION_IO_ERROR;
    }
    ok = write_transaction(file, transaction);
    if (fflush(file) != 0) {
        ok = 0;
    }
#ifdef _WIN32
    if (ok && _commit(_fileno(file)) != 0) {
        ok = 0;
    }
#endif
    if (fclose(file) != 0) {
        ok = 0;
    }
    if (ok) {
        ok = publish_file(temporary, path);
    }
    if (!ok) {
        remove(temporary);
    }
    free(temporary);
    return ok
        ? PS_SCORETRANSACTION_OK
        : PS_SCORETRANSACTION_IO_ERROR;
}
PsScoreTransactionResult ps_scoretransaction_remove(
    const PsScoreTransaction *transaction,
    const char *path
)
{
    PsScoreTransaction *existing;
    PsScoreTransactionResult status;
    if (!valid_path(path) ||
        !ps_scoretransaction_validate(transaction)) {
        return PS_SCORETRANSACTION_INVALID;
    }
    existing = malloc(sizeof(*existing));
    if (!existing) {
        return PS_SCORETRANSACTION_IO_ERROR;
    }
    status = ps_scoretransaction_load(existing, path);
    if (status != PS_SCORETRANSACTION_OK) {
        free(existing);
        return status;
    }
    if (!ps_scoretransaction_equal(
            transaction,
            existing
        )) {
        free(existing);
        return PS_SCORETRANSACTION_EXISTS;
    }
    free(existing);
    return remove(path) == 0
        ? PS_SCORETRANSACTION_OK
        : PS_SCORETRANSACTION_IO_ERROR;
}