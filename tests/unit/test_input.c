#include "input.h"
#include "unicode.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
static int total = 0;
static int passed = 0;
#define CHECK(name, condition) do { \
    total++; \
    if (condition) { \
        passed++; \
        printf("PASS: %s\n", name); \
    } else { \
        printf("FAIL: %s\n", name); \
    } \
} while (0)
static FILE *make_stream(
    const char *text,
    size_t length
) {
    FILE *stream = tmpfile();
    if (!stream) {
        return NULL;
    }
    if (fwrite(text, 1, length, stream) != length) {
        fclose(stream);
        return NULL;
    }
    rewind(stream);
    return stream;
}
int main(void) {
    char buffer[128];
    int value = 0;
    uint32_t letter = 0;
    CHECK("Inteiro valido",
        ps_parse_int("2", 0, 3, &value) &&
        value == 2);
    CHECK("Limite inferior",
        ps_parse_int("0", 0, 3, &value) &&
        value == 0);
    CHECK("Limite superior",
        ps_parse_int("3", 0, 3, &value) &&
        value == 3);
    CHECK("Inteiro com espacos",
        ps_parse_int(" 2 ", 0, 3, &value) &&
        value == 2);
    CHECK("Inteiro negativo permitido",
        ps_parse_int("-2", -3, 3, &value) &&
        value == -2);
    CHECK("Inteiro positivo com sinal",
        ps_parse_int("+2", 0, 3, &value) &&
        value == 2);
    CHECK("Rejeitar negativo fora do limite",
        !ps_parse_int("-1", 0, 3, &value));
    CHECK("Rejeitar acima do limite",
        !ps_parse_int("4", 0, 3, &value));
    CHECK("Rejeitar texto",
        !ps_parse_int("abc", 0, 3, &value));
    CHECK("Rejeitar numero com letras",
        !ps_parse_int("2abc", 0, 3, &value));
    CHECK("Rejeitar decimal",
        !ps_parse_int("2.5", 0, 3, &value));
    CHECK("Rejeitar entrada vazia",
        !ps_parse_int("", 0, 3, &value));
    CHECK("Rejeitar apenas espacos",
        !ps_parse_int("   ", 0, 3, &value));
    CHECK("Rejeitar overflow",
        !ps_parse_int(
            "99999999999999999999999999",
            INT_MIN, INT_MAX, &value));
    CHECK("Rejeitar intervalo invalido",
        !ps_parse_int("2", 3, 1, &value));
    CHECK("Rejeitar resultado nulo",
        !ps_parse_int("2", 0, 3, NULL));
    strcpy(buffer, "  Palavra Secreta  ");
    ps_trim(buffer);
    CHECK("Remover espacos exteriores",
        strcmp(buffer, "Palavra Secreta") == 0);
    strcpy(buffer, "\t \r\n");
    ps_trim(buffer);
    CHECK("Remover todos os espacos",
        strcmp(buffer, "") == 0);
    strcpy(buffer, "coração");
    ps_trim(buffer);
    CHECK("Preservar caracteres UTF-8",
        strcmp(buffer, "coração") == 0);
    CHECK("Nome simples",
        ps_validate_name("Ana"));
    CHECK("Nome completo",
        ps_validate_name("Ana Rita Saraiva"));
    CHECK("Nome com acentos",
        ps_validate_name("João André"));
    CHECK("Nome com hifen",
        ps_validate_name("Ana-Maria"));
    CHECK("Nome com apostrofo",
        ps_validate_name("D'Avila"));
    CHECK("Nome com apostrofo tipografico",
        ps_validate_name("D’Ávila"));
    CHECK("Rejeitar nome vazio",
        !ps_validate_name(""));
    CHECK("Rejeitar nome demasiado curto",
        !ps_validate_name("A"));
    CHECK("Rejeitar nome com numeros",
        !ps_validate_name("Ana123"));
    CHECK("Rejeitar nome com simbolos",
        !ps_validate_name("Ana!"));
    CHECK("Rejeitar espaco inicial",
        !ps_validate_name(" Ana"));
    CHECK("Rejeitar espaco final",
        !ps_validate_name("Ana "));
    CHECK("Rejeitar espacos consecutivos",
        !ps_validate_name("Ana  Maria"));
    CHECK("Rejeitar nome demasiado longo",
        !ps_validate_name(
            "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNO"));
    CHECK("Letra simples",
        ps_parse_letter("a", &letter) &&
        letter == 'a');
    CHECK("Letra maiuscula",
        ps_parse_letter("A", &letter) &&
        letter == 'a');
    CHECK("Letra acentuada",
        ps_parse_letter("Á", &letter) &&
        letter == 0xE1);
    CHECK("Cedilha maiuscula",
        ps_parse_letter("Ç", &letter) &&
        letter == 0xE7);
    CHECK("Letra com espacos",
        ps_parse_letter(" a ", &letter) &&
        letter == 'a');
    CHECK("Rejeitar varias letras",
        !ps_parse_letter("abc", &letter));
    CHECK("Rejeitar numero como letra",
        !ps_parse_letter("1", &letter));
    CHECK("Rejeitar simbolo como letra",
        !ps_parse_letter("!", &letter));
    CHECK("Rejeitar letra vazia",
        !ps_parse_letter("", &letter));
    CHECK("Rejeitar UTF-8 invalido",
        !ps_parse_letter("\xFF", &letter));
    CHECK("Palavra secreta valida",
        ps_validate_secret("coração", 4, 10));
    CHECK("Palavra no limite inferior",
        ps_validate_secret("casa", 4, 10));
    CHECK("Palavra demasiado curta",
        !ps_validate_secret("sol", 4, 10));
    CHECK("Palavra demasiado longa",
        !ps_validate_secret("aprendizagem", 4, 10));
    CHECK("Palavra com numeros",
        !ps_validate_secret("casa1", 4, 10));
    CHECK("Palavra com espacos",
        !ps_validate_secret("boa tarde", 4, 10));
    CHECK("Resposta s",
        ps_parse_yes_no("s", &value) &&
        value == 1);
    CHECK("Resposta SIM",
        ps_parse_yes_no("SIM", &value) &&
        value == 1);
    CHECK("Resposta yes",
        ps_parse_yes_no("yes", &value) &&
        value == 1);
    CHECK("Resposta n",
        ps_parse_yes_no("n", &value) &&
        value == 0);
    CHECK("Resposta nao",
        ps_parse_yes_no("nao", &value) &&
        value == 0);
    CHECK("Resposta NAO com acento",
        ps_parse_yes_no("NÃO", &value) &&
        value == 0);
    CHECK("Resposta no",
        ps_parse_yes_no("no", &value) &&
        value == 0);
    CHECK("Resposta com espacos",
        ps_parse_yes_no(" sim ", &value) &&
        value == 1);
    CHECK("Resposta invalida",
        !ps_parse_yes_no("talvez", &value));
    CHECK("Resposta vazia",
        !ps_parse_yes_no("", &value));
    FILE *stream = make_stream("casa\n", 5);
    CHECK("Criar fluxo de teste",
        stream != NULL);
    if (stream) {
        CHECK("Leitura de linha normal",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_OK &&
            strcmp(buffer, "casa") == 0);
        CHECK("Detetar fim da entrada",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_EOF);
        fclose(stream);
    }
    stream = make_stream("abc", 3);
    CHECK("Criar fluxo sem quebra final",
        stream != NULL);
    if (stream) {
        CHECK("Leitura sem quebra final",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_OK &&
            strcmp(buffer, "abc") == 0);
        CHECK("EOF apos ultima linha",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_EOF);
        fclose(stream);
    }
    stream = make_stream("abcdefgh\nok\n", 12);
    CHECK("Criar fluxo longo",
        stream != NULL);
    if (stream) {
        CHECK("Rejeitar linha demasiado longa",
            ps_read_line(stream, buffer, 5)
                == PS_INPUT_TOO_LONG);
        CHECK("Recuperar apos linha longa",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_OK &&
            strcmp(buffer, "ok") == 0);
        fclose(stream);
    }
    stream = make_stream("\n", 1);
    CHECK("Criar fluxo vazio",
        stream != NULL);
    if (stream) {
        CHECK("Aceitar linha vazia",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_OK &&
            buffer[0] == '\0');
        fclose(stream);
    }
    stream = make_stream("abc\r\n", 5);
    CHECK("Criar fluxo CRLF",
        stream != NULL);
    if (stream) {
        CHECK("Leitura CRLF",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_OK &&
            strcmp(buffer, "abc") == 0);
        fclose(stream);
    }
    stream = make_stream("\xFF\n", 2);
    CHECK("Criar fluxo UTF-8 invalido",
        stream != NULL);
    if (stream) {
        CHECK("Rejeitar linha UTF-8 invalida",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_INVALID);
        fclose(stream);
    }
    stream = make_stream("a\0b\n", 4);
    CHECK("Criar fluxo com byte nulo",
        stream != NULL);
    if (stream) {
        CHECK("Rejeitar byte nulo interno",
            ps_read_line(stream, buffer,
                sizeof(buffer)) == PS_INPUT_INVALID);
        fclose(stream);
    }
    CHECK("Rejeitar fluxo nulo",
        ps_read_line(NULL, buffer,
            sizeof(buffer)) == PS_INPUT_ERROR);
    printf("\nTOTAL: %d\n", total);
    printf("PASSARAM: %d\n", passed);
    printf("FALHARAM: %d\n", total - passed);
    return total == passed ? 0 : 1;
}