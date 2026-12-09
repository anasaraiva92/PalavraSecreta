#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sessionlock.h"
#ifdef _WIN32
#include <windows.h>
#endif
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
#ifdef _WIN32
    return GetFileAttributesA(path) !=
        INVALID_FILE_ATTRIBUTES;
#else
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    fclose(file);
    return 1;
#endif
}
static int create_content(const char *path)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (!file) return 0;
    ok = fputs("CONTEUDO ORIGINAL\n", file) >= 0;
    if (fclose(file) != 0) ok = 0;
    return ok;
}
static int verify_content(const char *path)
{
    FILE *file = fopen(path, "rb");
    char buffer[128];
    int ok;
    if (!file) return 0;
    ok = fgets(buffer, sizeof(buffer), file) != NULL &&
         strcmp(buffer, "CONTEUDO ORIGINAL\n") == 0 &&
         fgetc(file) == EOF &&
         !ferror(file);
    fclose(file);
    return ok;
}
static int message_contains(
    PsSessionLockResult result,
    const char *expected)
{
    FILE *file = tmpfile();
    char buffer[1024];
    size_t count;
    int ok;
    if (!file) return 0;
    ps_sessionlock_message(file, result);
    rewind(file);
    count = fread(
        buffer, 1, sizeof(buffer) - 1, file
    );
    buffer[count] = '\0';
    ok = strstr(buffer, expected) != NULL;
    fclose(file);
    return ok;
}
int main(void)
{
    PsSessionLock first;
    PsSessionLock second;
    PsSessionLock third;
    const char *path = "session.lock";
    const char *other = "independent.lock";
    const char *existing = "existing.lock";
    char long_path[4098];
    memset(long_path, 'a', sizeof(long_path) - 1);
    long_path[sizeof(long_path) - 1] = '\0';
    ps_sessionlock_init(&first);
    ps_sessionlock_init(&second);
    ps_sessionlock_init(&third);
    puts("\n===== INICIALIZACAO =====");
    check(!ps_sessionlock_is_held(&first),
        "Primeiro bloqueio inicialmente livre");
    check(!ps_sessionlock_is_held(&second),
        "Segundo bloqueio inicialmente livre");
    check(!ps_sessionlock_is_held(&third),
        "Terceiro bloqueio inicialmente livre");
    check(!ps_sessionlock_is_held(NULL),
        "Consultar bloqueio nulo");
    ps_sessionlock_init(NULL);
    check(ps_sessionlock_release(&first) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar bloqueio inicialmente livre");
    check(ps_sessionlock_release(NULL) ==
        PS_SESSIONLOCK_INVALID,
        "Rejeitar libertacao nula");
    puts("\n===== ARGUMENTOS INVALIDOS =====");
    check(ps_sessionlock_acquire(NULL, path) ==
        PS_SESSIONLOCK_INVALID,
        "Rejeitar estrutura nula");
    check(ps_sessionlock_acquire(&first, NULL) ==
        PS_SESSIONLOCK_INVALID,
        "Rejeitar caminho nulo");
    check(ps_sessionlock_acquire(&first, "") ==
        PS_SESSIONLOCK_INVALID,
        "Rejeitar caminho vazio");
    check(ps_sessionlock_acquire(&first, long_path) ==
        PS_SESSIONLOCK_INVALID,
        "Rejeitar caminho demasiado longo");
    check(!ps_sessionlock_is_held(&first),
        "Argumentos invalidos nao adquirem bloqueio");
    check(!exists(path),
        "Argumentos invalidos nao criam ficheiro");
    puts("\n===== AQUISICAO EXCLUSIVA =====");
    check(ps_sessionlock_acquire(&first, path) ==
        PS_SESSIONLOCK_ACQUIRED,
        "Adquirir primeiro bloqueio");
    check(ps_sessionlock_is_held(&first),
        "Confirmar primeiro bloqueio ativo");
    check(exists(path),
        "Confirmar ficheiro de bloqueio");
    check(ps_sessionlock_acquire(&first, path) ==
        PS_SESSIONLOCK_INVALID,
        "Rejeitar aquisicao repetida na mesma estrutura");
    check(ps_sessionlock_is_held(&first),
        "Preservar bloqueio original");
    check(ps_sessionlock_acquire(&second, path) ==
        PS_SESSIONLOCK_BUSY,
        "Bloquear segunda tentativa");
    check(!ps_sessionlock_is_held(&second),
        "Segunda estrutura permanece livre");
    check(ps_sessionlock_is_held(&first),
        "Primeira estrutura permanece ativa");
    check(ps_sessionlock_acquire(
        &second, ".\\session.lock") ==
        PS_SESSIONLOCK_BUSY,
        "Bloquear caminho relativo equivalente");
    check(ps_sessionlock_acquire(
        &second, "SESSION.LOCK") ==
        PS_SESSIONLOCK_BUSY,
        "Bloquear nome equivalente em maiusculas");
    check(ps_sessionlock_release(&second) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar estrutura sem bloqueio");
    check(ps_sessionlock_is_held(&first),
        "Libertacao alheia nao afeta primeiro bloqueio");
    puts("\n===== PROTECAO DO FICHEIRO =====");
#ifdef _WIN32
    check(!DeleteFileA(path),
        "Impedir eliminacao durante bloqueio");
    check(!MoveFileA(path, "renamed.lock"),
        "Impedir mudanca de nome durante bloqueio");
    check(!exists("renamed.lock"),
        "Nao criar nome alternativo");
#endif
    check(exists(path),
        "Preservar ficheiro bloqueado");
    puts("\n===== BLOQUEIOS INDEPENDENTES =====");
    check(ps_sessionlock_acquire(&third, other) ==
        PS_SESSIONLOCK_ACQUIRED,
        "Adquirir bloqueio independente");
    check(ps_sessionlock_is_held(&third),
        "Confirmar bloqueio independente");
    check(ps_sessionlock_is_held(&first),
        "Preservar primeiro bloqueio");
    check(ps_sessionlock_acquire(&second, other) ==
        PS_SESSIONLOCK_BUSY,
        "Bloquear acesso ao segundo ficheiro");
    check(ps_sessionlock_release(&third) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar bloqueio independente");
    check(!ps_sessionlock_is_held(&third),
        "Confirmar libertacao independente");
    check(ps_sessionlock_is_held(&first),
        "Primeiro bloqueio continua ativo");
    check(exists(other),
        "Preservar ficheiro independente");
    puts("\n===== LIBERTACAO E REUTILIZACAO =====");
    check(ps_sessionlock_release(&first) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar primeiro bloqueio");
    check(!ps_sessionlock_is_held(&first),
        "Confirmar libertacao");
    check(exists(path),
        "Ficheiro permanece apos libertacao");
    check(ps_sessionlock_release(&first) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertacao repetida segura");
    check(ps_sessionlock_acquire(&second, path) ==
        PS_SESSIONLOCK_ACQUIRED,
        "Segunda estrutura adquire apos libertacao");
    check(ps_sessionlock_is_held(&second),
        "Confirmar novo proprietario");
    check(ps_sessionlock_acquire(&first, path) ==
        PS_SESSIONLOCK_BUSY,
        "Antigo proprietario fica bloqueado");
    check(ps_sessionlock_release(&second) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar novo proprietario");
    check(ps_sessionlock_acquire(&first, path) ==
        PS_SESSIONLOCK_ACQUIRED,
        "Reutilizar primeira estrutura");
    check(ps_sessionlock_release(&first) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar bloqueio reutilizado");
    puts("\n===== PRESERVACAO DE CONTEUDO =====");
    check(create_content(existing),
        "Criar ficheiro com conteudo");
    check(ps_sessionlock_acquire(&first, existing) ==
        PS_SESSIONLOCK_ACQUIRED,
        "Adquirir ficheiro existente");
    check(ps_sessionlock_release(&first) ==
        PS_SESSIONLOCK_RELEASED,
        "Libertar ficheiro existente");
    check(verify_content(existing),
        "Preservar conteudo original");
    puts("\n===== CAMINHOS INACESSIVEIS =====");
    check(ps_sessionlock_acquire(
        &first, "missing_folder\\session.lock") ==
        PS_SESSIONLOCK_ERROR,
        "Rejeitar pasta inexistente");
    check(!ps_sessionlock_is_held(&first),
        "Falha de caminho nao adquire bloqueio");
    check(!exists("missing_folder"),
        "Nao criar pasta automaticamente");
    check(ps_sessionlock_acquire(&first, ".") ==
        PS_SESSIONLOCK_ERROR,
        "Rejeitar diretorio como ficheiro");
    check(!ps_sessionlock_is_held(&first),
        "Diretorio nao adquire bloqueio");
    puts("\n===== MENSAGENS TEXTUAIS =====");
    check(message_contains(
        PS_SESSIONLOCK_ACQUIRED,
        "Acesso exclusivo obtido."),
        "Mensagem de aquisicao");
    check(message_contains(
        PS_SESSIONLOCK_RELEASED,
        "Acesso exclusivo libertado."),
        "Mensagem de libertacao");
    check(message_contains(
        PS_SESSIONLOCK_BUSY,
        "outra instância"),
        "Mensagem de bloqueio ocupado");
    check(message_contains(
        PS_SESSIONLOCK_INVALID,
        "inválida"),
        "Mensagem de configuracao invalida");
    check(message_contains(
        PS_SESSIONLOCK_ERROR,
        "Não foi possível"),
        "Mensagem de erro");
    check(message_contains(
        PS_SESSIONLOCK_UNSUPPORTED,
        "indisponível"),
        "Mensagem de sistema nao suportado");
    ps_sessionlock_message(
        NULL, PS_SESSIONLOCK_ACQUIRED
    );
    puts("\n===== DEMONSTRACAO DAS MENSAGENS =====");
    ps_sessionlock_message(
        stdout, PS_SESSIONLOCK_ACQUIRED
    );
    ps_sessionlock_message(
        stdout, PS_SESSIONLOCK_BUSY
    );
    ps_sessionlock_message(
        stdout, PS_SESSIONLOCK_RELEASED
    );
    puts("\n===== ESTADO FINAL =====");
    check(!ps_sessionlock_is_held(&first),
        "Primeiro bloqueio livre");
    check(!ps_sessionlock_is_held(&second),
        "Segundo bloqueio livre");
    check(!ps_sessionlock_is_held(&third),
        "Terceiro bloqueio livre");
    check(remove(path) == 0,
        "Eliminar ficheiro de teste libertado");
    check(remove(other) == 0,
        "Eliminar ficheiro independente");
    check(remove(existing) == 0,
        "Eliminar ficheiro com conteudo");
    check(!exists(path) &&
          !exists(other) &&
          !exists(existing),
        "Confirmar limpeza dos ficheiros de teste");
    printf("\n===== RESULTADOS SESSIONLOCK =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}