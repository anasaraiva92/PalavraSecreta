#include <stdio.h>
#include <windows.h>
#include "pathguard.h"
static unsigned int passed, failed;
static void check(int ok, const char *label)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", label);
    if (ok) ++passed;
    else ++failed;
}
static void reject_path(const char *path)
{
    check(ps_pathguard_compare(path, "outro.txt")
        == PS_PATHGUARD_ERROR, path);
}
static void accept_path(const char *path)
{
    check(ps_pathguard_compare(path, "outro.txt")
        == PS_PATHGUARD_DISTINCT, path);
}
int main(void)
{
    DWORD attr;
    FILE *file;
    puts("===== PREPARACAO =====");
    attr = GetFileAttributesA("normal");
    check(attr != INVALID_FILE_ATTRIBUTES &&
          (attr & FILE_ATTRIBUTE_DIRECTORY) &&
          !(attr & FILE_ATTRIBUTE_REPARSE_POINT),
          "Diretorio normal existente");
    attr = GetFileAttributesA("junction");
    check(attr != INVALID_FILE_ATTRIBUTES &&
          (attr & FILE_ATTRIBUTE_DIRECTORY) &&
          (attr & FILE_ATTRIBUTE_REPARSE_POINT),
          "Juncao existente e confirmada");
    puts("===== CAMINHOS NORMAIS =====");
    accept_path("normal/dados.txt");
    accept_path("normal/novo.txt");
    accept_path("normal/subpasta/novo.txt");
    accept_path("inexistente/novo.txt");
    check(ps_pathguard_compare(
        "normal/dados.txt", ".\\normal\\dados.txt")
        == PS_PATHGUARD_SAME,
        "Reconhecer caminhos equivalentes");
    puts("===== CAMINHOS COM JUNCOES =====");
    reject_path("junction");
    reject_path("junction/dados.txt");
    reject_path("junction/novo.txt");
    reject_path("junction/subpasta/dados.txt");
    reject_path("junction/subpasta/novo.txt");
    reject_path(".\\junction\\dados.txt");
    reject_path("JUNCTION\\dados.txt");
    check(ps_pathguard_compare(
        "outro.txt", "junction/dados.txt")
        == PS_PATHGUARD_ERROR,
        "Rejeitar juncao no segundo argumento");
    puts("===== PROTECAO DOS PARES =====");
    check(!ps_pathguard_pair_safe(
        "junction/dados.txt", "historico.txt"),
        "Rejeitar pontuacoes atraves de juncao");
    check(!ps_pathguard_pair_safe(
        "pontuacoes.txt", "junction/dados.txt"),
        "Rejeitar historico atraves de juncao");
    check(!ps_pathguard_pair_safe(
        "junction/novo.txt", "historico.txt"),
        "Rejeitar destino inexistente atraves de juncao");
    check(ps_pathguard_pair_safe(
        "normal/dados.txt", "historico.txt"),
        "Aceitar par de caminhos normais");
    puts("===== PRESERVACAO DO DESTINO =====");
    file = fopen("normal/dados.txt", "rb");
    check(file != NULL, "Ficheiro original preservado");
    if (file) {
        check(fgetc(file) == 'A',
              "Conteudo original preservado");
        check(fgetc(file) == EOF && !ferror(file),
              "Sem dados adicionais");
        fclose(file);
    }
    puts("===== RESULTADOS JUNCOES =====");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}