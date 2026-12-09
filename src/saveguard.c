#include "style.h"
#include "saveguard.h"
#include "pathguard.h"
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
static int absent(const char *path)
{
#ifdef _WIN32
    DWORD a = GetFileAttributesA(path);
    return a == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND;
#else
    (void)path;
    return 0;
#endif
}
int ps_saveguard_check(FILE *output, const PsHistory *history,
    const char *score_path, const char *history_path,
    const char *pending_path, const char *transaction_path)
{
    const char *paths[] = {score_path, history_path, pending_path, transaction_path};
    char tmp[PS_PATHGUARD_LIMIT + 1];
    size_t i, j;
    if (!output) return 0;
    if (!history || history->count > history->capacity ||
        history->capacity > PS_HISTORY_MAX_RECORDS ||
        history->count >= PS_HISTORY_MAX_RECORDS ||
        ((history->capacity == 0) != (history->entries == NULL))) goto blocked;
    for (i = 0; i < 4; ++i) {
        if (!paths[i] || !paths[i][0] || strlen(paths[i]) > PS_PATHGUARD_LIMIT - 4) goto blocked;
    }
    for (i = 0; i < 4; ++i) {
        for (j = i + 1; j < 4; ++j) {
            if (!ps_pathguard_pair_safe(paths[i], paths[j])) goto blocked;
        }
        strcpy(tmp, paths[i]);
        strcat(tmp, ".tmp");
        if (!absent(tmp)) goto blocked;
    }
    if (!absent(pending_path) || !absent(transaction_path)) goto blocked;
#ifdef _WIN32
    for (i = 0; i < 2; ++i) {
        DWORD a = GetFileAttributesA(paths[i]);
        if (a == INVALID_FILE_ATTRIBUTES) {
            if (GetLastError() != ERROR_FILE_NOT_FOUND) goto blocked;
        } else if (a & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_REPARSE_POINT)) goto blocked;
    }
#endif
    return 1;
blocked:
    ps_style_write(output, PS_STYLE_ERROR, "Não foi possível confirmar as condições de gravação.\n"
          "Resolva o problema antes de iniciar uma partida.\n");
    fflush(output);
    return 0;
}