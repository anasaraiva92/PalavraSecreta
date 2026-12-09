#include <stdio.h>
#include <windows.h>
#include "pathguard.h"
static unsigned int passed, failed, skipped;
static void check(int ok, const char *label)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", label);
    if (ok) ++passed;
    else ++failed;
}
static void reject(const char *path)
{
    check(ps_pathguard_compare(path, "outro.txt")
        == PS_PATHGUARD_ERROR, path);
}
static void check_accepted_path(const char *path)
{
    check(ps_pathguard_compare(path, "outro.txt")
        == PS_PATHGUARD_DISTINCT, path);
}
static int symbolic(const char *link,
                    const char *target, DWORD flags)
{
    if (CreateSymbolicLinkA(link, target, flags | 2))
        return 1;
    if (CreateSymbolicLinkA(link, target, flags))
        return 1;
    printf("SKIP: Criar %s. Erro Windows: %lu\n",
           link, (unsigned long)GetLastError());
    ++skipped;
    return 0;
}
int main(void)
{
    FILE *file;
    int c;
    puts("===== CAMINHOS NORMAIS =====");
    if (!CreateDirectoryA("normal", NULL)) {
        check(0, "Criar diretorio normal");
        return 1;
    }
    check(1, "Criar diretorio normal");
    file = fopen("normal/dados.txt", "wb");
    if (!file) {
        check(0, "Criar ficheiro normal");
        RemoveDirectoryA("normal");
        return 1;
    }
    c = fputc('A', file);
    check(fclose(file) == 0 && c != EOF,
          "Guardar ficheiro normal");
    check_accepted_path("normal/dados.txt");
    check_accepted_path("normal/novo.txt");
    check_accepted_path("inexistente/novo.txt");
    check(ps_pathguard_compare(
        "normal/dados.txt", ".\\normal\\dados.txt")
        == PS_PATHGUARD_SAME,
        "Reconhecer caminhos equivalentes");
    puts("===== LIGACAO PARA FICHEIRO =====");
    if (symbolic("ficheiro.link", "normal\\dados.txt", 0)) {
        reject("ficheiro.link");
        check(!ps_pathguard_pair_safe(
            "ficheiro.link", "historico.txt"),
            "Rejeitar par com ligacao");
        check(DeleteFileA("ficheiro.link") != 0,
              "Remover apenas ligacao");
    }
    puts("===== LIGACAO PARA DIRETORIO =====");
    if (symbolic("pasta.link", "normal", 1)) {
        reject("pasta.link");
        reject("pasta.link/dados.txt");
        reject("pasta.link/novo.txt");
        reject("pasta.link/subpasta/novo.txt");
        check(!ps_pathguard_pair_safe(
            "pasta.link/dados.txt", "historico.txt"),
            "Rejeitar diretorio simbolico");
        check(RemoveDirectoryA("pasta.link") != 0,
              "Remover ligacao de diretorio");
    }
    puts("===== DESTINO INEXISTENTE =====");
    if (symbolic("quebrada.link", "ausente.txt", 0)) {
        reject("quebrada.link");
        check(DeleteFileA("quebrada.link") != 0,
              "Remover ligacao sem destino");
    }
    puts("===== TEMPORARIOS =====");
    if (symbolic("scores.txt.tmp", "normal\\dados.txt", 0)) {
        check(!ps_pathguard_pair_safe(
            "scores.txt", "historico.txt"),
            "Rejeitar temporario simbolico");
        check(DeleteFileA("scores.txt.tmp") != 0,
              "Remover temporario simbolico");
    }
    puts("===== PRESERVACAO DO DESTINO =====");
    file = fopen("normal/dados.txt", "rb");
    check(file != NULL, "Destino original preservado");
    if (file) {
        check(fgetc(file) == 'A',
              "Conteudo original preservado");
        check(fgetc(file) == EOF && !ferror(file),
              "Destino sem dados adicionais");
        fclose(file);
    }
    check(DeleteFileA("normal\\dados.txt") != 0,
          "Remover ficheiro de teste");
    check(RemoveDirectoryA("normal") != 0,
          "Remover diretorio de teste");
    puts("===== RESULTADOS =====");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    printf("Ignorados: %u\n", skipped);
    return failed ? 1 : (skipped ? 2 : 0);
}