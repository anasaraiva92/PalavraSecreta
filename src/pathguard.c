#include "pathguard.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
static int valid_path(const char *path)
{
    return path &&
           path[0] != '\0' &&
           strlen(path) <= PS_PATHGUARD_LIMIT;
}
#ifdef _WIN32
static int normalize(
    const char *path,
    char *output,
    DWORD capacity
)
{
    DWORD length;
    DWORD i;
    if (!valid_path(path)) {
        return 0;
    }
    length = GetFullPathNameA(
        path,
        capacity,
        output,
        NULL
    );
    if (length == 0 || length >= capacity) {
        return 0;
    }
    for (i = 0; i < length; ++i) {
        if (output[i] == '/') {
            output[i] = '\\';
        }
    }
    return 1;
}
static int reserved_component(
    const char *start,
    size_t length
)
{
    char name[8];
    size_t i = 0;
    size_t j;
    while (i < length && start[i] != '.') {
        ++i;
    }
    while (i > 0 && start[i - 1] == ' ') {
        --i;
    }
    if (i == 0 || i >= sizeof(name)) {
        return 0;
    }
    for (j = 0; j < i; ++j) {
        unsigned char c = (unsigned char)start[j];
        if (c >= 'a' && c <= 'z') {
            c = (unsigned char)(c - 'a' + 'A');
        }
        name[j] = (char)c;
    }
    name[i] = '\0';
    if (strcmp(name, "CON") == 0 ||
        strcmp(name, "PRN") == 0 ||
        strcmp(name, "AUX") == 0 ||
        strcmp(name, "NUL") == 0 ||
        strcmp(name, "CONIN$") == 0 ||
        strcmp(name, "CONOUT$") == 0) {
        return 1;
    }
    if (i == 4 &&
        (memcmp(name, "COM", 3) == 0 ||
         memcmp(name, "LPT", 3) == 0)) {
        if ((name[3] >= '0' && name[3] <= '9') ||
            (unsigned char)name[3] == 0xB9 ||
            (unsigned char)name[3] == 0xB2 ||
            (unsigned char)name[3] == 0xB3) {
            return 1;
        }
    }
    if (i == 5 &&
        (memcmp(name, "COM", 3) == 0 ||
         memcmp(name, "LPT", 3) == 0) &&
        (unsigned char)name[3] == 0xC2 &&
        ((unsigned char)name[4] == 0xB9 ||
         (unsigned char)name[4] == 0xB2 ||
         (unsigned char)name[4] == 0xB3)) {
        return 1;
    }
    return 0;
}
static int safe_components(const char *path)
{
    const char *start;
    const char *cursor;
    if (!path || !path[0]) {
        return 0;
    }
    /* Accept ordinary drive-based Windows paths only. */
    if (!((path[0] >= 'A' && path[0] <= 'Z') ||
          (path[0] >= 'a' && path[0] <= 'z')) ||
        path[1] != ':' ||
        path[2] != '\\') {
        return 0;
    }
    start = path + 3;
    if (!*start) {
        return 0;
    }
    for (cursor = start; ; ++cursor) {
        unsigned char c = (unsigned char)*cursor;
        if (c == '\\' || c == '\0') {
            size_t length = (size_t)(cursor - start);
            if (length == 0 ||
                reserved_component(start, length) ||
                start[length - 1] == '.' ||
                start[length - 1] == ' ') {
                return 0;
            }
            if (c == '\0') {
                break;
            }
            start = cursor + 1;
        } else if (
            c < 32 ||
            strchr(":*?\"<>|", c) != NULL
        ) {
            return 0;
        }
    }
    return 1;
}
static int safe_reparse_path(const char *path)
{
    char copy[PS_PATHGUARD_LIMIT + 1];
    size_t length;
    size_t i;
    if (!valid_path(path)) {
        return 0;
    }
    length = strlen(path);
    if (length < 4) {
        return 0;
    }
    memcpy(copy, path, length + 1);
    for (i = 3; i <= length; ++i) {
        if (copy[i] == '\\' || copy[i] == '\0') {
            char saved = copy[i];
            DWORD attributes;
            DWORD error;
            copy[i] = '\0';
            attributes = GetFileAttributesA(copy);
            if (attributes == INVALID_FILE_ATTRIBUTES) {
                error = GetLastError();
                copy[i] = saved;
                if (error == ERROR_FILE_NOT_FOUND ||
                    error == ERROR_PATH_NOT_FOUND) {
                    return 1;
                }
                return 0;
            }
            copy[i] = saved;
            if (attributes & FILE_ATTRIBUTE_REPARSE_POINT) {
                return 0;
            }
            if (i < length &&
                !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
                return 0;
            }
        }
    }
    return 1;
}
static int inspect_existing(
    const char *path,
    BY_HANDLE_FILE_INFORMATION *info
)
{
    HANDLE handle;
    DWORD error;
    handle = CreateFileA(
        path,
        0,
        FILE_SHARE_READ |
        FILE_SHARE_WRITE |
        FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,
        NULL
    );
    if (handle == INVALID_HANDLE_VALUE) {
        error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND ||
            error == ERROR_PATH_NOT_FOUND) {
            return 0;
        }
        return -1;
    }
    if (!GetFileInformationByHandle(handle, info)) {
        CloseHandle(handle);
        return -1;
    }
    CloseHandle(handle);
    return 1;
}
static int same_identity(
    const BY_HANDLE_FILE_INFORMATION *a,
    const BY_HANDLE_FILE_INFORMATION *b
)
{
    return a->dwVolumeSerialNumber ==
               b->dwVolumeSerialNumber &&
           a->nFileIndexHigh ==
               b->nFileIndexHigh &&
           a->nFileIndexLow ==
               b->nFileIndexLow;
}
#endif
PsPathGuardResult ps_pathguard_compare(
    const char *first,
    const char *second
)
{
    if (!valid_path(first) ||
        !valid_path(second)) {
        return PS_PATHGUARD_ERROR;
    }
#ifdef _WIN32
    char a[PS_PATHGUARD_LIMIT + 1];
    char b[PS_PATHGUARD_LIMIT + 1];
    BY_HANDLE_FILE_INFORMATION info_a;
    BY_HANDLE_FILE_INFORMATION info_b;
    int exists_a;
    int exists_b;
    int comparison;
    if (!normalize(first, a, sizeof(a)) ||
        !normalize(second, b, sizeof(b))) {
        return PS_PATHGUARD_ERROR;
    }
    if (!safe_components(a) ||
        !safe_components(b)) {
        return PS_PATHGUARD_ERROR;
    }
    if (!safe_reparse_path(a) ||
        !safe_reparse_path(b)) {
        return PS_PATHGUARD_ERROR;
    }
    comparison = CompareStringA(
        LOCALE_INVARIANT,
        NORM_IGNORECASE,
        a,
        -1,
        b,
        -1
    );
    if (comparison == 0) {
        return PS_PATHGUARD_ERROR;
    }
    if (comparison == CSTR_EQUAL) {
        return PS_PATHGUARD_SAME;
    }
    exists_a = inspect_existing(a, &info_a);
    exists_b = inspect_existing(b, &info_b);
    if (exists_a < 0 || exists_b < 0) {
        return PS_PATHGUARD_ERROR;
    }
    if (exists_a == 1 &&
        exists_b == 1 &&
        same_identity(&info_a, &info_b)) {
        return PS_PATHGUARD_SAME;
    }
    /*
     * Resolve existing parent directories as well,
     * including aliases of a directory containing
     * files which do not yet exist.
     */
    {
        char *leaf_a = strrchr(a, '\\');
        char *leaf_b = strrchr(b, '\\');
        if (leaf_a && leaf_b) {
            comparison = CompareStringA(
                LOCALE_INVARIANT,
                NORM_IGNORECASE,
                leaf_a + 1,
                -1,
                leaf_b + 1,
                -1
            );
            if (comparison == 0) {
                return PS_PATHGUARD_ERROR;
            }
            if (comparison == CSTR_EQUAL) {
                if (leaf_a == a + 2) {
                    leaf_a[1] = '\0';
                } else {
                    *leaf_a = '\0';
                }
                if (leaf_b == b + 2) {
                    leaf_b[1] = '\0';
                } else {
                    *leaf_b = '\0';
                }
                exists_a = inspect_existing(
                    a,
                    &info_a
                );
                exists_b = inspect_existing(
                    b,
                    &info_b
                );
                if (exists_a < 0 ||
                    exists_b < 0) {
                    return PS_PATHGUARD_ERROR;
                }
                if (exists_a == 1 &&
                    exists_b == 1 &&
                    same_identity(
                        &info_a,
                        &info_b
                    )) {
                    return PS_PATHGUARD_SAME;
                }
            }
        }
    }
    return PS_PATHGUARD_DISTINCT;
#else
    /* Fail safely on unvalidated platforms. */
    return PS_PATHGUARD_ERROR;
#endif
}
static char *temporary_path(const char *path)
{
    size_t length;
    char *result;
    if (!valid_path(path)) {
        return NULL;
    }
    length = strlen(path);
    if (length > PS_PATHGUARD_LIMIT - 4) {
        return NULL;
    }
    result = malloc(length + 5);
    if (!result) {
        return NULL;
    }
    memcpy(result, path, length);
    memcpy(result + length, ".tmp", 5);
    return result;
}
int ps_pathguard_pair_safe(
    const char *score_path,
    const char *history_path
)
{
    char *score_temp;
    char *history_temp;
    const char *paths[4];
    size_t i;
    size_t j;
    int safe = 1;
    score_temp = temporary_path(score_path);
    history_temp = temporary_path(history_path);
    if (!score_temp || !history_temp) {
        free(score_temp);
        free(history_temp);
        return 0;
    }
    paths[0] = score_path;
    paths[1] = history_path;
    paths[2] = score_temp;
    paths[3] = history_temp;
    for (i = 0; safe && i < 4; ++i) {
        for (j = i + 1; j < 4; ++j) {
            if (ps_pathguard_compare(
                    paths[i],
                    paths[j]
                ) != PS_PATHGUARD_DISTINCT) {
                safe = 0;
                break;
            }
        }
    }
    free(score_temp);
    free(history_temp);
    return safe;
}