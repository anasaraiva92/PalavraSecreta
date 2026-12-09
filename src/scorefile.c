#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "scorefile.h"
#include "input.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <stdint.h>
#endif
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
    if (!file) {
        _close(descriptor);
        DeleteFileA(path);
        return NULL;
    }
    return file;
#else
    return fopen(path, "wbx");
#endif
}
static int valid_entry(const PsScoreEntry *entry)
{
    if (!entry) {
        return 0;
    }
    if (!memchr(entry->name, '\0', sizeof(entry->name))) {
        return 0;
    }
    if (!ps_validate_name(entry->name)) {
        return 0;
    }
    if (strpbrk(entry->name, "\t\r\n")) {
        return 0;
    }
    if (entry->wins > ULONG_MAX / PS_SCORE_WIN_POINTS) {
        return 0;
    }
    return entry->points ==
        entry->wins * PS_SCORE_WIN_POINTS;
}
static int valid_scores(const PsScores *scores)
{
    size_t i;
    if (!scores || scores->count > PS_SCORE_MAX_PLAYERS) {
        return 0;
    }
    for (i = 0; i < scores->count; ++i) {
        if (!valid_entry(&scores->entries[i])) {
            return 0;
        }
    }
    for (i = 0; i < scores->count; ++i) {
        if (
            ps_scores_find(
                scores,
                scores->entries[i].name
            ) != &scores->entries[i]
        ) {
            return 0;
        }
    }
    return 1;
}
static int parse_number(
    const char *text,
    unsigned long *value
)
{
    const char *p;
    char *end;
    unsigned long number;
    if (!text || !value || !*text) {
        return 0;
    }
    for (p = text; *p; ++p) {
        if (*p < '0' || *p > '9') {
            return 0;
        }
    }
    errno = 0;
    number = strtoul(text, &end, 10);
    if (errno == ERANGE || *end != '\0') {
        return 0;
    }
    *value = number;
    return 1;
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
PsScoreFileResult ps_scores_save(
    const PsScores *scores,
    const char *path
)
{
    FILE *file;
    char *temporary;
    size_t length;
    size_t i;
    int ok = 1;
    if (!path || !*path || !valid_scores(scores)) {
        return PS_SCOREFILE_INVALID;
    }
    length = strlen(path);
    if (length > 4096) {
        return PS_SCOREFILE_INVALID;
    }
    temporary = malloc(length + 5);
    if (!temporary) {
        return PS_SCOREFILE_IO_ERROR;
    }
    snprintf(temporary, length + 5, "%s.tmp", path);
    file = open_exclusive(temporary);
    if (!file) {
        free(temporary);
        return PS_SCOREFILE_IO_ERROR;
    }
    if (
        fprintf(
            file,
            "%s\n",
            PS_SCOREFILE_SIGNATURE
        ) < 0
    ) {
        ok = 0;
    }
    for (i = 0; ok && i < scores->count; ++i) {
        const PsScoreEntry *entry = &scores->entries[i];
        if (
            fprintf(
                file,
                "%s\t%lu\t%lu\n",
                entry->name,
                entry->points,
                entry->wins
            ) < 0
        ) {
            ok = 0;
        }
    }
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
        ok = replace_file(temporary, path);
    }
    if (!ok) {
        remove(temporary);
    }
    free(temporary);
    return ok
        ? PS_SCOREFILE_OK
        : PS_SCOREFILE_IO_ERROR;
}
PsScoreFileResult ps_scores_load(
    PsScores *scores,
    const char *path
)
{
    FILE *file;
    PsScores *temporary;
    char line[512];
    PsInputResult reading;
    PsScoreFileResult result = PS_SCOREFILE_OK;
    if (!scores || !path || !*path) {
        return PS_SCOREFILE_INVALID;
    }
    errno = 0;
    file = fopen(path, "rb");
    if (!file) {
        return errno == ENOENT
            ? PS_SCOREFILE_NOT_FOUND
            : PS_SCOREFILE_IO_ERROR;
    }
    temporary = malloc(sizeof(*temporary));
    if (!temporary) {
        fclose(file);
        return PS_SCOREFILE_IO_ERROR;
    }
    ps_scores_init(temporary);
    reading = ps_read_line(file, line, sizeof(line));
    if (
        reading != PS_INPUT_OK ||
        strcmp(line, PS_SCOREFILE_SIGNATURE) != 0
    ) {
        result = reading == PS_INPUT_ERROR
            ? PS_SCOREFILE_IO_ERROR
            : PS_SCOREFILE_INVALID;
    }
    while (result == PS_SCOREFILE_OK) {
        char *points_text;
        char *wins_text;
        unsigned long points;
        unsigned long wins;
        PsScoreEntry *entry;
        reading = ps_read_line(file, line, sizeof(line));
        if (reading == PS_INPUT_EOF) {
            break;
        }
        if (reading != PS_INPUT_OK) {
            result = reading == PS_INPUT_ERROR
                ? PS_SCOREFILE_IO_ERROR
                : PS_SCOREFILE_INVALID;
            break;
        }
        points_text = strchr(line, '\t');
        if (!points_text) {
            result = PS_SCOREFILE_INVALID;
            break;
        }
        *points_text++ = '\0';
        wins_text = strchr(points_text, '\t');
        if (!wins_text) {
            result = PS_SCOREFILE_INVALID;
            break;
        }
        *wins_text++ = '\0';
        if (
            !parse_number(points_text, &points) ||
            !parse_number(wins_text, &wins) ||
            wins > ULONG_MAX / PS_SCORE_WIN_POINTS ||
            points != wins * PS_SCORE_WIN_POINTS ||
            ps_scores_find(temporary, line) ||
            !ps_scores_register(temporary, line)
        ) {
            result = PS_SCOREFILE_INVALID;
            break;
        }
        entry = &temporary->entries[temporary->count - 1];
        entry->points = points;
        entry->wins = wins;
    }
    if (fclose(file) != 0) {
        result = PS_SCOREFILE_IO_ERROR;
    }
    if (result == PS_SCOREFILE_OK) {
        *scores = *temporary;
    }
    free(temporary);
    return result;
}