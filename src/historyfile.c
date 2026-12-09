#include "historyfile.h"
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
#define HISTORY_LINE_CAPACITY 2048
#define HISTORY_FIELD_COUNT_V1 14
#define HISTORY_FIELD_COUNT_V2 15
#define HISTORY_FIELD_COUNT HISTORY_FIELD_COUNT_V2
#define HISTORY_PATH_LIMIT 4096
static int valid_path(const char *path)
{
    return path != NULL &&
           path[0] != '\0' &&
           strlen(path) <= HISTORY_PATH_LIMIT;
}
static int valid_container(const PsHistory *history)
{
    if (history == NULL ||
        history->count > history->capacity ||
        history->capacity > PS_HISTORY_MAX_RECORDS) {
        return 0;
    }
    if (history->capacity == 0) {
        return history->entries == NULL;
    }
    return history->entries != NULL;
}
static int safe_field(const char *text)
{
    return strpbrk(text, "\t\r\n") == NULL;
}
static int valid_record(const PsHistoryEntry *entry)
{
    return ps_history_validate(entry) &&
           safe_field(entry->timestamp) &&
           safe_field(entry->player) &&
           safe_field(entry->opponent) &&
           safe_field(entry->winner) &&
           safe_field(entry->secret) &&
           safe_field(entry->match_id);
}
static FILE *open_exclusive(const char *path)
{
#ifdef _WIN32
    HANDLE handle;
    int descriptor;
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
    descriptor = _open_osfhandle(
        (intptr_t)handle,
        _O_WRONLY | _O_BINARY
    );
    if (descriptor == -1) {
        CloseHandle(handle);
        DeleteFileA(path);
        return NULL;
    }
    file = _fdopen(descriptor, "wb");
    if (file == NULL) {
        _close(descriptor);
        DeleteFileA(path);
        return NULL;
    }
    return file;
#else
    return fopen(path, "wbx");
#endif
}
static int replace_file(
    const char *temporary,
    const char *destination
)
{
#ifdef _WIN32
    return MoveFileExA(
        temporary,
        destination,
        MOVEFILE_REPLACE_EXISTING |
        MOVEFILE_WRITE_THROUGH
    ) != 0;
#else
    return rename(temporary, destination) == 0;
#endif
}
static int flush_file(FILE *file)
{
    if (fflush(file) != 0) {
        return 0;
    }
#ifdef _WIN32
    if (_commit(_fileno(file)) != 0) {
        return 0;
    }
#endif
    return 1;
}
static int write_record(
    FILE *file,
    const PsHistoryEntry *entry,
    int version
)
{
    if (fprintf(
        file,
        "%s\t%d\t%s\t%s\t%s\t%d\t%d\t%s\t%d\t"
        "%u\t%u\t%u\t%u\t%lu",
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
        entry->points
    ) < 0) {
        return 0;
    }
    if (version == 2) {
        if (fprintf(file, "\t%s", entry->match_id) < 0) {
            return 0;
        }
    }
    return fputc('\n', file) != EOF;
}
PsHistoryFileResult ps_history_save(
    const PsHistory *history,
    const char *path
)
{
    FILE *file;
    char *temporary;
    size_t i;
    size_t length;
    int success = 1;
    int version = 1;
    size_t j;
    if (!valid_container(history) ||
        !valid_path(path)) {
        return PS_HISTORYFILE_INVALID;
    }
    for (i = 0; i < history->count; ++i) {
        if (!valid_record(&history->entries[i])) {
            return PS_HISTORYFILE_INVALID;
        }
        if (history->entries[i].match_id[0] != '\0') {
            version = 2;
            for (j = 0; j < i; ++j) {
                if (ps_matchid_equal(
                        history->entries[i].match_id,
                        history->entries[j].match_id
                    )) {
                    return PS_HISTORYFILE_INVALID;
                }
            }
        }
    }
    length = strlen(path);
    temporary = malloc(length + 5);
    if (temporary == NULL) {
        return PS_HISTORYFILE_IO_ERROR;
    }
    memcpy(temporary, path, length);
    memcpy(temporary + length, ".tmp", 5);
    file = open_exclusive(temporary);
    if (file == NULL) {
        free(temporary);
        return PS_HISTORYFILE_IO_ERROR;
    }
    if (fprintf(
            file,
            "%s\n",
            version == 2
                ? PS_HISTORYFILE_SIGNATURE_V2
                : PS_HISTORYFILE_SIGNATURE_V1
        ) < 0) {
        success = 0;
    }
    for (i = 0; success && i < history->count; ++i) {
        success = write_record(
            file,
            &history->entries[i],
            version
        );
    }
    if (success) {
        success = flush_file(file);
    }
    if (fclose(file) != 0) {
        success = 0;
    }
    if (success) {
        success = replace_file(temporary, path);
    }
    if (!success) {
        remove(temporary);
    }
    free(temporary);
    return success
        ? PS_HISTORYFILE_OK
        : PS_HISTORYFILE_IO_ERROR;
}
static int parse_unsigned(
    const char *text,
    unsigned long maximum,
    unsigned long *result
)
{
    const char *cursor;
    char *end;
    unsigned long value;
    if (text == NULL ||
        text[0] == '\0' ||
        result == NULL) {
        return 0;
    }
    for (cursor = text; *cursor; ++cursor) {
        if (*cursor < '0' || *cursor > '9') {
            return 0;
        }
    }
    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno == ERANGE ||
        *end != '\0' ||
        value > maximum) {
        return 0;
    }
    *result = value;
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
    char *fields[HISTORY_FIELD_COUNT],
    size_t expected
)
{
    size_t count = 1;
    char *cursor;
    fields[0] = line;
    for (cursor = line; *cursor; ++cursor) {
        if (*cursor == '\t') {
            if (count >= expected) {
                return 0;
            }
            *cursor = '\0';
            fields[count++] = cursor + 1;
        }
    }
    return count == expected;
}
static int parse_record(
    char *line,
    PsHistoryEntry *entry,
    int version
)
{
    char *fields[HISTORY_FIELD_COUNT];
    unsigned long value;
    memset(entry, 0, sizeof(*entry));
    if (!split_fields(
            line,
            fields,
            version == 2
                ? HISTORY_FIELD_COUNT_V2
                : HISTORY_FIELD_COUNT_V1
        )) {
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
        )) {
        return 0;
    }
    if (!parse_unsigned(fields[1], 3, &value)) {
        return 0;
    }
    entry->mode = (PsHistoryMode)value;
    if (!parse_unsigned(
            fields[5],
            PS_CATEGORY_COUNT - 1,
            &value
        )) {
        return 0;
    }
    entry->category = (PsCategory)value;
    if (!parse_unsigned(fields[6], 3, &value)) {
        return 0;
    }
    entry->difficulty = (PsUiDifficulty)value;
    if (!parse_unsigned(fields[8], 3, &value)) {
        return 0;
    }
    entry->result = (PsGameState)value;
    if (!parse_unsigned(
            fields[9], UINT_MAX, &value
        )) {
        return 0;
    }
    entry->errors = (unsigned int)value;
    if (!parse_unsigned(
            fields[10], UINT_MAX, &value
        )) {
        return 0;
    }
    entry->attempts = (unsigned int)value;
    if (!parse_unsigned(
            fields[11], UINT_MAX, &value
        )) {
        return 0;
    }
    entry->word_attempts = (unsigned int)value;
    if (!parse_unsigned(
            fields[12], UINT_MAX, &value
        )) {
        return 0;
    }
    entry->hints = (unsigned int)value;
    if (!parse_unsigned(
            fields[13], ULONG_MAX, &value
        )) {
        return 0;
    }
    entry->points = value;
    if (version == 2) {
        if (!copy_field(
                entry->match_id,
                sizeof(entry->match_id),
                fields[14]
            )) {
            return 0;
        }
        if (entry->match_id[0] != '\0' &&
            !ps_matchid_validate(entry->match_id)) {
            return 0;
        }
    }
    return valid_record(entry);
}
PsHistoryFileResult ps_history_load(
    PsHistory *history,
    const char *path
)
{
    FILE *file;
    PsHistory temporary;
    PsHistoryEntry entry;
    PsInputResult status;
    PsHistoryFileResult result;
    char line[HISTORY_LINE_CAPACITY];
    int version = 0;
    size_t j;
    if (!valid_container(history) ||
        !valid_path(path)) {
        return PS_HISTORYFILE_INVALID;
    }
    errno = 0;
    file = fopen(path, "rb");
    if (file == NULL) {
        return errno == ENOENT
            ? PS_HISTORYFILE_NOT_FOUND
            : PS_HISTORYFILE_IO_ERROR;
    }
    ps_history_init(&temporary);
    result = PS_HISTORYFILE_OK;
    status = ps_read_line(
        file,
        line,
        sizeof(line)
    );
    if (status == PS_INPUT_ERROR) {
        result = PS_HISTORYFILE_IO_ERROR;
    } else if (status != PS_INPUT_OK) {
        result = PS_HISTORYFILE_INVALID;
    } else if (
        strcmp(line, PS_HISTORYFILE_SIGNATURE_V1) == 0
    ) {
        version = 1;
    } else if (
        strcmp(line, PS_HISTORYFILE_SIGNATURE_V2) == 0
    ) {
        version = 2;
    } else {
        result = PS_HISTORYFILE_INVALID;
    }
    while (result == PS_HISTORYFILE_OK) {
        status = ps_read_line(
            file,
            line,
            sizeof(line)
        );
        if (status == PS_INPUT_EOF) {
            break;
        }
        if (status == PS_INPUT_ERROR) {
            result = PS_HISTORYFILE_IO_ERROR;
            break;
        }
        if (status != PS_INPUT_OK ||
            !parse_record(line, &entry, version) ||
            temporary.count >= PS_HISTORY_MAX_RECORDS) {
            result = PS_HISTORYFILE_INVALID;
            break;
        }
        if (entry.match_id[0] != '\0') {
            for (j = 0; j < temporary.count; ++j) {
                if (ps_matchid_equal(
                        entry.match_id,
                        temporary.entries[j].match_id
                    )) {
                    result = PS_HISTORYFILE_INVALID;
                    break;
                }
            }
        }
        if (result != PS_HISTORYFILE_OK) {
            break;
        }
        if (!ps_history_add(&temporary, &entry)) {
            result = PS_HISTORYFILE_IO_ERROR;
            break;
        }
    }
    if (fclose(file) != 0 &&
        result == PS_HISTORYFILE_OK) {
        result = PS_HISTORYFILE_IO_ERROR;
    }
    if (result == PS_HISTORYFILE_OK) {
        ps_history_free(history);
        *history = temporary;
    } else {
        ps_history_free(&temporary);
    }
    return result;
}