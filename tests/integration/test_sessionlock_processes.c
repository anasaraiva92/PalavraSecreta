#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "sessionlock.h"
#define TEST_TIMEOUT 10000
static unsigned int passed = 0;
static unsigned int failed = 0;
static void check(int condition, const char *label)
{
    printf("%s: %s\n",
        condition ? "PASS" : "FAIL", label);
    if (condition) passed++;
    else failed++;
}
static int exists(const char *path)
{
    return GetFileAttributesA(path) !=
        INVALID_FILE_ATTRIBUTES;
}
static int child_probe(const char *path)
{
    PsSessionLock lock;
    PsSessionLockResult result;
    ps_sessionlock_init(&lock);
    result = ps_sessionlock_acquire(&lock, path);
    if (result == PS_SESSIONLOCK_BUSY) {
        return 20;
    }
    if (result != PS_SESSIONLOCK_ACQUIRED) {
        return 21;
    }
    if (ps_sessionlock_release(&lock) !=
        PS_SESSIONLOCK_RELEASED) {
        return 22;
    }
    return 0;
}
static int child_hold(
    const char *path,
    const char *ready_name,
    const char *stop_name)
{
    PsSessionLock lock;
    HANDLE ready;
    HANDLE stop;
    DWORD waiting;
    int result = 0;
    ready = OpenEventA(
        EVENT_MODIFY_STATE,
        FALSE,
        ready_name
    );
    stop = OpenEventA(
        SYNCHRONIZE,
        FALSE,
        stop_name
    );
    if (!ready || !stop) {
        if (ready) CloseHandle(ready);
        if (stop) CloseHandle(stop);
        return 30;
    }
    ps_sessionlock_init(&lock);
    if (ps_sessionlock_acquire(&lock, path) !=
        PS_SESSIONLOCK_ACQUIRED) {
        CloseHandle(ready);
        CloseHandle(stop);
        return 31;
    }
    if (!SetEvent(ready)) {
        result = 32;
    } else {
        waiting = WaitForSingleObject(
            stop, 30000
        );
        if (waiting != WAIT_OBJECT_0) {
            result = 33;
        }
    }
    if (ps_sessionlock_release(&lock) !=
        PS_SESSIONLOCK_RELEASED) {
        result = 34;
    }
    CloseHandle(ready);
    CloseHandle(stop);
    return result;
}
static int start_child(
    const char *arguments,
    PROCESS_INFORMATION *process)
{
    char executable[4096];
    char command[8192];
    STARTUPINFOA startup;
    DWORD length;
    int written;
    memset(&startup, 0, sizeof(startup));
    memset(process, 0, sizeof(*process));
    startup.cb = sizeof(startup);
    length = GetModuleFileNameA(
        NULL, executable, sizeof(executable)
    );
    if (length == 0 ||
        length >= sizeof(executable)) {
        return 0;
    }
    written = snprintf(
        command, sizeof(command),
        "\"%s\" %s",
        executable, arguments
    );
    if (written < 0 ||
        (size_t)written >= sizeof(command)) {
        return 0;
    }
    return CreateProcessA(
        executable,
        command,
        NULL,
        NULL,
        FALSE,
        0,
        NULL,
        NULL,
        &startup,
        process
    ) != 0;
}
static int wait_child(
    PROCESS_INFORMATION *process,
    DWORD *exit_code)
{
    if (!process->hProcess) {
        return 0;
    }
    if (WaitForSingleObject(
            process->hProcess,
            TEST_TIMEOUT) != WAIT_OBJECT_0) {
        return 0;
    }
    return GetExitCodeProcess(
        process->hProcess, exit_code
    ) != 0;
}
static void cleanup_child(
    PROCESS_INFORMATION *process)
{
    if (process->hProcess) {
        if (WaitForSingleObject(
                process->hProcess, 0) ==
                WAIT_TIMEOUT) {
            TerminateProcess(
                process->hProcess, 99
            );
            WaitForSingleObject(
                process->hProcess,
                TEST_TIMEOUT
            );
        }
        CloseHandle(process->hProcess);
    }
    if (process->hThread) {
        CloseHandle(process->hThread);
    }
    memset(process, 0, sizeof(*process));
}
static int probe(
    const char *path,
    DWORD expected)
{
    PROCESS_INFORMATION process;
    char arguments[512];
    DWORD code = 999;
    int ok;
    int written;
    written = snprintf(
        arguments, sizeof(arguments),
        "--probe \"%s\"", path
    );
    if (written < 0 ||
        (size_t)written >= sizeof(arguments)) {
        return 0;
    }
    if (!start_child(arguments, &process)) {
        return 0;
    }
    ok = wait_child(&process, &code) &&
         code == expected;
    cleanup_child(&process);
    return ok;
}
static int wait_ready(
    HANDLE ready,
    PROCESS_INFORMATION *process)
{
    HANDLE handles[2];
    if (!ready || !process->hProcess) {
        return 0;
    }
    handles[0] = ready;
    handles[1] = process->hProcess;
    return WaitForMultipleObjects(
        2, handles, FALSE, TEST_TIMEOUT
    ) == WAIT_OBJECT_0;
}
int main(int argc, char **argv)
{
    PsSessionLock parent;
    PROCESS_INFORMATION child = {0};
    HANDLE ready = NULL;
    HANDLE stop = NULL;
    char ready_name[128];
    char stop_name[128];
    char arguments[512];
    DWORD code = 999;
    const char *path = "process.lock";
    const char *other = "other.lock";
    if (argc == 3 &&
        strcmp(argv[1], "--probe") == 0) {
        return child_probe(argv[2]);
    }
    if (argc == 5 &&
        strcmp(argv[1], "--hold") == 0) {
        return child_hold(
            argv[2], argv[3], argv[4]
        );
    }
    if (argc != 1) {
        return 1;
    }
    ps_sessionlock_init(&parent);
    snprintf(
        ready_name, sizeof(ready_name),
        "Local\\PS_Ready_%lu_%llu",
        (unsigned long)GetCurrentProcessId(),
        (unsigned long long)GetTickCount64()
    );
    snprintf(
        stop_name, sizeof(stop_name),
        "Local\\PS_Stop_%lu_%llu",
        (unsigned long)GetCurrentProcessId(),
        (unsigned long long)GetTickCount64()
    );
    puts("\n===== PROCESSO PRINCIPAL =====");
    check(ps_sessionlock_acquire(
        &parent, path) ==
        PS_SESSIONLOCK_ACQUIRED,
        "Processo principal adquire bloqueio");
    check(ps_sessionlock_is_held(&parent),
        "Confirmar bloqueio principal");
    check(probe(path, 20),
        "Bloquear processo independente");
    check(probe(".\\process.lock", 20),
        "Bloquear caminho relativo equivalente");
    check(probe("PROCESS.LOCK", 20),
        "Bloquear nome equivalente");
    check(probe(other, 0),
        "Permitir ficheiro independente");
    check(ps_sessionlock_is_held(&parent),
        "Preservar bloqueio principal");
    check(!DeleteFileA(path),
        "Impedir eliminacao durante bloqueio");
    check(ps_sessionlock_release(&parent) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar bloqueio principal");
    check(probe(path, 0),
        "Processo independente adquire apos libertacao");
    check(exists(path),
        "Preservar ficheiro de bloqueio");
    puts("\n===== SINCRONIZACAO =====");
    ready = CreateEventA(
        NULL, TRUE, FALSE, ready_name
    );
    stop = CreateEventA(
        NULL, TRUE, FALSE, stop_name
    );
    check(ready != NULL,
        "Criar evento de disponibilidade");
    check(stop != NULL,
        "Criar evento de encerramento");
    if (!ready || !stop) {
        goto cleanup;
    }
    snprintf(
        arguments, sizeof(arguments),
        "--hold \"%s\" \"%s\" \"%s\"",
        path, ready_name, stop_name
    );
    puts("\n===== PROCESSO FILHO PROPRIETARIO =====");
    if (!start_child(arguments, &child)) {
        check(0, "Iniciar processo filho");
        goto cleanup;
    }
    check(1, "Iniciar processo filho");
    if (!wait_ready(ready, &child)) {
        check(0, "Confirmar aquisicao pelo filho");
        goto cleanup;
    }
    check(1, "Confirmar aquisicao pelo filho");
    check(child.dwProcessId !=
        GetCurrentProcessId(),
        "Confirmar processos independentes");
    check(ps_sessionlock_acquire(
        &parent, path) ==
        PS_SESSIONLOCK_BUSY,
        "Bloquear processo principal");
    check(!ps_sessionlock_is_held(&parent),
        "Processo principal permanece sem bloqueio");
    check(probe(path, 20),
        "Bloquear terceiro processo");
    check(probe(other, 0),
        "Permitir terceiro processo independente");
    check(!DeleteFileA(path),
        "Preservar ficheiro utilizado pelo filho");
    puts("\n===== ENCERRAMENTO NORMAL =====");
    check(SetEvent(stop) != 0,
        "Solicitar encerramento normal");
    if (!wait_child(&child, &code)) {
        check(0, "Aguardar encerramento normal");
        goto cleanup;
    }
    check(1, "Aguardar encerramento normal");
    check(code == 0,
        "Confirmar encerramento sem erros");
    cleanup_child(&child);
    check(probe(path, 0),
        "Adquirir apos encerramento normal");
    check(exists(path),
        "Preservar ficheiro apos encerramento");
    puts("\n===== ENCERRAMENTO INESPERADO =====");
    check(ResetEvent(ready) != 0,
        "Reiniciar evento de disponibilidade");
    check(ResetEvent(stop) != 0,
        "Reiniciar evento de encerramento");
    if (!start_child(arguments, &child)) {
        check(0, "Iniciar segundo processo filho");
        goto cleanup;
    }
    check(1, "Iniciar segundo processo filho");
    if (!wait_ready(ready, &child)) {
        check(0, "Confirmar segundo bloqueio");
        goto cleanup;
    }
    check(1, "Confirmar segundo bloqueio");
    check(probe(path, 20),
        "Bloquear acesso antes da interrupcao");
    check(TerminateProcess(
        child.hProcess, 77) != 0,
        "Simular encerramento inesperado");
    if (!wait_child(&child, &code)) {
        check(0, "Aguardar processo interrompido");
        goto cleanup;
    }
    check(1, "Aguardar processo interrompido");
    check(code == 77,
        "Confirmar encerramento forcado");
    cleanup_child(&child);
    check(exists(path),
        "Ficheiro permanece apos interrupcao");
    check(probe(path, 0),
        "Recuperar acesso apos interrupcao");
    check(ps_sessionlock_acquire(
        &parent, path) ==
        PS_SESSIONLOCK_ACQUIRED,
        "Processo principal recupera bloqueio");
    check(probe(path, 20),
        "Protecao continua funcional");
    check(ps_sessionlock_release(&parent) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar bloqueio recuperado");
    puts("\n===== LIGACOES FISICAS =====");
    if (CreateHardLinkA(
            "alias.lock", path, NULL)) {
        check(1, "Criar ligacao fisica de teste");
        check(ps_sessionlock_acquire(
            &parent, path) ==
            PS_SESSIONLOCK_INVALID,
            "Rejeitar ficheiro com multiplas ligacoes");
        check(!ps_sessionlock_is_held(&parent),
            "Ligacao fisica nao adquire bloqueio");
        check(ps_sessionlock_acquire(
            &parent, "alias.lock") ==
            PS_SESSIONLOCK_INVALID,
            "Rejeitar caminho alternativo");
        check(DeleteFileA("alias.lock") != 0,
            "Eliminar ligacao fisica de teste");
        check(probe(path, 0),
            "Reutilizar ficheiro sem ligacao");
    } else {
        printf(
            "SKIP: Ligacoes fisicas indisponiveis. "
            "Erro Windows: %lu\n",
            (unsigned long)GetLastError()
        );
    }
cleanup:
    puts("\n===== LIMPEZA FINAL =====");
    if (stop) SetEvent(stop);
    cleanup_child(&child);
    check(ps_sessionlock_release(&parent) ==
        PS_SESSIONLOCK_RELEASED,
        "Garantir libertacao do processo principal");
    if (ready) CloseHandle(ready);
    if (stop) CloseHandle(stop);
    if (exists("alias.lock")) {
        check(DeleteFileA("alias.lock") != 0,
            "Remover ligacao restante");
    }
    if (exists(path)) {
        check(DeleteFileA(path) != 0,
            "Remover ficheiro principal de teste");
    }
    if (exists(other)) {
        check(DeleteFileA(other) != 0,
            "Remover ficheiro independente");
    }
    check(!exists(path) &&
          !exists(other) &&
          !exists("alias.lock"),
        "Confirmar limpeza final");
    printf("\n===== RESULTADOS ENTRE PROCESSOS =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}