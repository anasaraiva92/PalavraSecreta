#include "style.h"
#include <stdlib.h>
#include <string.h>
static unsigned int passed, failed;
static void check(int ok, const char *label) { printf("%s: %s\n", ok ? "PASS" : "FAIL", label); if (ok) ++passed; else ++failed; }
static void verify_text(PsStyle style, int enabled) {
    FILE *f = tmpfile();
    char buffer[256] = {0};
    const char *literal = "100% concluído: %s %d";
    const char *formatted = "Olá Rita: 42";
    char expected[256];
    size_t n;
    check(f != NULL, "Criar fluxo temporario");
    if (!f) return;
    ps_style_set_enabled(enabled != 0);
    check(!ps_style_can_colour(f), "Fluxo temporario sem cores");
    check(ps_style_write(f, style, literal) == (int)strlen(literal), "Comprimento do texto literal");
    check(ps_style_printf(f, style, "%s: %d", "Olá Rita", 42) == (int)strlen(formatted), "Comprimento do texto formatado");
    check(ps_style_write(f, style, "") == 0, "Aceitar texto vazio");
    check(fflush(f) == 0, "Confirmar escrita");
    rewind(f);
    n = fread(buffer, 1, sizeof(buffer)-1, f);
    snprintf(expected, sizeof(expected), "%s%s", literal, formatted);
    check(n == strlen(expected), "Quantidade exata de bytes");
    check(strcmp(buffer, expected) == 0, "Texto integral preservado");
    check(memchr(buffer, 27, n) == NULL, "Sem sequencias ANSI");
    check(!ferror(f), "Leitura sem erros");
    check(fclose(f) == 0, "Fechar fluxo temporario");
}
int main(int argc, char **argv) {
    int i;
    FILE *f;
    const char *no_color = getenv("NO_COLOR");
    int blocked = no_color && no_color[0] != 0;
    if (argc != 2) return 2;
    check(blocked == (strcmp(argv[1], "blocked") == 0), "Ambiente NO_COLOR esperado");
    check(ps_style_is_enabled() == !blocked, "Preferencia inicial efetiva");
    ps_style_set_enabled(false);
    check(!ps_style_is_enabled(), "Desativar cores");
    ps_style_set_enabled(true);
    check(ps_style_is_enabled() == !blocked, "Ativar cores respeitando NO_COLOR");
    check(!ps_style_can_colour(NULL), "Rejeitar fluxo nulo");
    check(!ps_style_can_colour(stdout), "Stdout redirecionado sem cores");
    check(!ps_style_can_colour(stderr), "Stderr redirecionado sem cores");
    for (i = 0; i <= 4; ++i) check(ps_style_is_valid((PsStyle)i), "Estilo valido");
    check(!ps_style_is_valid((PsStyle)-1), "Rejeitar estilo negativo");
    check(!ps_style_is_valid((PsStyle)5), "Rejeitar estilo fora do intervalo");
    check(!ps_style_is_valid((PsStyle)999), "Rejeitar estilo desconhecido");
    check(ps_style_write(NULL, PS_STYLE_NORMAL, "teste") < 0, "Escrita com fluxo nulo");
    check(ps_style_printf(NULL, PS_STYLE_NORMAL, "%d", 1) < 0, "Formatacao com fluxo nulo");
    f = tmpfile();
    check(f != NULL, "Criar fluxo para parametros invalidos");
    if (f) {
        check(ps_style_write(f, PS_STYLE_NORMAL, NULL) < 0, "Rejeitar texto nulo");
        check(ps_style_printf(f, PS_STYLE_NORMAL, NULL) < 0, "Rejeitar formato nulo");
        check(ps_style_write(f, (PsStyle)999, "teste") < 0, "Rejeitar estilo invalido na escrita");
        check(ps_style_printf(f, (PsStyle)-1, "%d", 1) < 0, "Rejeitar estilo invalido na formatacao");
        check(ftell(f) == 0, "Parametros invalidos nao escrevem dados");
        fclose(f);
    }
    for (i = 0; i <= 4; ++i) {
        printf("===== ESTILO %d COM CORES PEDIDAS =====\n", i);
        verify_text((PsStyle)i, 1);
        printf("===== ESTILO %d SEM CORES =====\n", i);
        verify_text((PsStyle)i, 0);
    }
    ps_style_set_enabled(true);
    check(ps_style_is_enabled() == !blocked, "Preferencia final correta");
    check(ps_style_write(stdout, PS_STYLE_TITLE, "STDOUT_LITERAL_100%\n") == 20, "Escrever stdout redirecionado");
    check(ps_style_printf(stderr, PS_STYLE_ERROR, "STDERR_FORMAT_%d\n", 42) == 17, "Escrever stderr redirecionado");
    printf("Aprovados: %u\nReprovados: %u\n", passed, failed);
    return failed ? 1 : 0;
}
