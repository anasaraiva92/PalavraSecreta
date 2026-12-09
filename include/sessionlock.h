#ifndef PS_SESSIONLOCK_H
#define PS_SESSIONLOCK_H
#include <stdio.h>
#define PS_SESSIONLOCK_DEFAULT "runtime/palavra_secreta.lock"
typedef enum {
    PS_SESSIONLOCK_UNSUPPORTED = -4,
    PS_SESSIONLOCK_INVALID = -3,
    PS_SESSIONLOCK_ERROR = -2,
    PS_SESSIONLOCK_BUSY = -1,
    PS_SESSIONLOCK_RELEASED = 0,
    PS_SESSIONLOCK_ACQUIRED = 1
} PsSessionLockResult;
/*
 * Initialize before use.
 * Do not copy an acquired lock.
 */
typedef struct {
    void *handle;
} PsSessionLock;
void ps_sessionlock_init(
    PsSessionLock *lock
);
int ps_sessionlock_is_held(
    const PsSessionLock *lock
);
PsSessionLockResult ps_sessionlock_acquire(
    PsSessionLock *lock,
    const char *path
);
PsSessionLockResult ps_sessionlock_release(
    PsSessionLock *lock
);
void ps_sessionlock_message(
    FILE *output,
    PsSessionLockResult result
);
#endif