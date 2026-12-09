#include "style.h"
#include "applicationguard.h"
#include "pathguard.h"
#include <string.h>
static int valid_paths(
    const char *lock_path,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path)
{
    const char *paths[5] = {
        lock_path,
        score_path,
        history_path,
        pending_path,
        transaction_path
    };
    size_t i;
    size_t j;
    for (i = 0; i < 5; ++i) {
        if (!paths[i] ||
            !paths[i][0] ||
            strlen(paths[i]) >
                PS_PATHGUARD_LIMIT - 4) {
            return 0;
        }
    }
    for (i = 0; i < 5; ++i) {
        for (j = i + 1; j < 5; ++j) {
            if (!ps_pathguard_pair_safe(
                    paths[i], paths[j])) {
                return 0;
            }
        }
    }
    return 1;
}
void ps_applicationguard_init(
    PsApplicationGuard *guard)
{
    if (guard) {
        ps_sessionlock_init(&guard->lock);
        guard->ready = 0;
    }
}
int ps_applicationguard_is_ready(
    const PsApplicationGuard *guard)
{
    return guard &&
           guard->ready &&
           ps_sessionlock_is_held(
               &guard->lock
           );
}
PsApplicationGuardResult ps_applicationguard_close(
    PsApplicationGuard *guard)
{
    PsSessionLockResult result;
    if (!guard) {
        return PS_APPLICATIONGUARD_INVALID;
    }
    guard->ready = 0;
    result = ps_sessionlock_release(
        &guard->lock
    );
    if (result != PS_SESSIONLOCK_RELEASED) {
        return PS_APPLICATIONGUARD_ERROR;
    }
    return PS_APPLICATIONGUARD_CLOSED;
}
PsApplicationGuardResult ps_applicationguard_open(
    PsApplicationGuard *guard,
    FILE *output,
    PsScores *scores,
    PsHistory *history,
    const char *lock_path,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path,
    PsStartupRecoveryReport *report)
{
    PsSessionLockResult locked;
    PsStartupRecoveryResult recovered;
    PsStartupRecoveryReport empty = {0};
    if (report) {
        *report = empty;
    }
    if (!guard ||
        !output ||
        !scores ||
        !history ||
        guard->ready ||
        ps_sessionlock_is_held(&guard->lock)) {
        return PS_APPLICATIONGUARD_INVALID;
    }
    if (!valid_paths(
            lock_path,
            score_path,
            history_path,
            pending_path,
            transaction_path)) {
        ps_style_write(output, PS_STYLE_ERROR, "Os caminhos dos ficheiros "
            "são inválidos ou incompatíveis.\n");
        fflush(output);
        return PS_APPLICATIONGUARD_INVALID;
    }
    locked = ps_sessionlock_acquire(
        &guard->lock,
        lock_path
    );
    ps_sessionlock_message(
        output, locked
    );
    if (locked == PS_SESSIONLOCK_BUSY) {
        return PS_APPLICATIONGUARD_BUSY;
    }
    if (locked == PS_SESSIONLOCK_INVALID) {
        return PS_APPLICATIONGUARD_INVALID;
    }
    if (locked != PS_SESSIONLOCK_ACQUIRED) {
        return PS_APPLICATIONGUARD_ERROR;
    }
    /*
     * Recovery must run while exclusive
     * access is held.
     */
    recovered = ps_startuprecovery_run(
        output,
        scores,
        history,
        score_path,
        history_path,
        pending_path,
        transaction_path,
        report
    );
    if (recovered == PS_STARTUPRECOVERY_READY ||
        recovered == PS_STARTUPRECOVERY_RECOVERED) {
        guard->ready = 1;
        if (recovered ==
                PS_STARTUPRECOVERY_RECOVERED) {
            return PS_APPLICATIONGUARD_RECOVERED;
        }
        return PS_APPLICATIONGUARD_READY;
    }
    /*
     * A failed recovery must not allow
     * the application to start new games.
     */
    if (ps_applicationguard_close(guard) !=
        PS_APPLICATIONGUARD_CLOSED) {
        ps_style_write(output, PS_STYLE_ERROR, "Não foi possível libertar "
            "o acesso exclusivo.\n");
        fflush(output);
        return PS_APPLICATIONGUARD_ERROR;
    }
    ps_style_write(output, PS_STYLE_ERROR, "A aplicação não pode iniciar.\n"
        "O acesso exclusivo foi libertado.\n");
    fflush(output);
    if (recovered == PS_STARTUPRECOVERY_INVALID) {
        return PS_APPLICATIONGUARD_INVALID;
    }
    if (recovered == PS_STARTUPRECOVERY_BLOCKED) {
        return PS_APPLICATIONGUARD_BLOCKED;
    }
    return PS_APPLICATIONGUARD_ERROR;
}