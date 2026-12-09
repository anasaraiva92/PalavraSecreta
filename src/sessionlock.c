#include "style.h"
#include "sessionlock.h"
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
void ps_sessionlock_init(PsSessionLock *lock)
{
    if (lock) {
        lock->handle = NULL;
    }
}
int ps_sessionlock_is_held(
    const PsSessionLock *lock
)
{
    return lock && lock->handle != NULL;
}
PsSessionLockResult ps_sessionlock_acquire(
    PsSessionLock *lock,
    const char *path
)
{
    if (!lock ||
        lock->handle ||
        !path ||
        !path[0] ||
        strlen(path) > 4096) {
        return PS_SESSIONLOCK_INVALID;
    }
#ifdef _WIN32
    {
        HANDLE handle;
        DWORD error;
        BY_HANDLE_FILE_INFORMATION info;
        handle = CreateFileA(
            path,
            GENERIC_READ | GENERIC_WRITE,
            0,
            NULL,
            OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL |
                FILE_FLAG_OPEN_REPARSE_POINT,
            NULL
        );
        if (handle == INVALID_HANDLE_VALUE) {
            error = GetLastError();
            if (error == ERROR_SHARING_VIOLATION ||
                error == ERROR_LOCK_VIOLATION) {
                return PS_SESSIONLOCK_BUSY;
            }
            return PS_SESSIONLOCK_ERROR;
        }
        if (GetFileType(handle) != FILE_TYPE_DISK ||
            !GetFileInformationByHandle(
                handle, &info) ||
            (info.dwFileAttributes &
                FILE_ATTRIBUTE_DIRECTORY) ||
            (info.dwFileAttributes &
                FILE_ATTRIBUTE_REPARSE_POINT) ||
            info.nNumberOfLinks != 1) {
            CloseHandle(handle);
            return PS_SESSIONLOCK_INVALID;
        }
        lock->handle = handle;
        return PS_SESSIONLOCK_ACQUIRED;
    }
#else
    return PS_SESSIONLOCK_UNSUPPORTED;
#endif
}
PsSessionLockResult ps_sessionlock_release(
    PsSessionLock *lock
)
{
    if (!lock) {
        return PS_SESSIONLOCK_INVALID;
    }
    if (!lock->handle) {
        return PS_SESSIONLOCK_RELEASED;
    }
#ifdef _WIN32
    if (!CloseHandle((HANDLE)lock->handle)) {
        return PS_SESSIONLOCK_ERROR;
    }
    lock->handle = NULL;
    return PS_SESSIONLOCK_RELEASED;
#else
    return PS_SESSIONLOCK_UNSUPPORTED;
#endif
}
void ps_sessionlock_message(
    FILE *output,
    PsSessionLockResult result
)
{
    if (!output) {
        return;
    }
    switch (result) {
        case PS_SESSIONLOCK_ACQUIRED:
            ps_style_write(output, PS_STYLE_SUCCESS, "Acesso exclusivo obtido.\n");
            break;
        case PS_SESSIONLOCK_RELEASED:
            ps_style_write(output, PS_STYLE_SUCCESS, "Acesso exclusivo libertado.\n");
            break;
        case PS_SESSIONLOCK_BUSY:
            ps_style_write(output, PS_STYLE_WARNING, "Os dados estão a ser utilizados "
                "por outra instância ou processo.\n"
                "Feche a outra instância antes "
                "de continuar.\n");
            break;
        case PS_SESSIONLOCK_INVALID:
            ps_style_write(output, PS_STYLE_ERROR, "Configuração de bloqueio inválida.\n");
            break;
        case PS_SESSIONLOCK_UNSUPPORTED:
            ps_style_write(output, PS_STYLE_WARNING, "Proteção concorrente indisponível "
                "neste sistema operativo.\n");
            break;
        default:
            ps_style_write(output, PS_STYLE_ERROR, "Não foi possível obter ou libertar "
                "o acesso exclusivo.\n");
            break;
    }
    fflush(output);
}