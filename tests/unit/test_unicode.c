#include "unicode.h"
#include <stdio.h>
#include <string.h>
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
int main(void) {
    char output[128];
    char encoded[5];
    CHECK("ASCII valido",
        ps_utf8_validate("casa"));
    CHECK("Acentos validos",
        ps_utf8_validate("coração"));
    CHECK("Cedilha valida",
        ps_utf8_validate("açúcar"));
    CHECK("Texto vazio valido",
        ps_utf8_validate(""));
    CHECK("Ponteiro nulo invalido",
        !ps_utf8_validate(NULL));
    CHECK("UTF-8 truncado",
        !ps_utf8_validate("\xC3"));
    CHECK("UTF-8 invalido",
        !ps_utf8_validate("\xFF"));
    CHECK("Codificacao excessiva",
        !ps_utf8_validate("\xC0\xAF"));
    CHECK("Surrogate invalido",
        !ps_utf8_validate("\xED\xA0\x80"));
    CHECK("Acima do limite Unicode",
        !ps_utf8_validate("\xF4\x90\x80\x80"));
    CHECK("Caractere de quatro bytes",
        ps_utf8_validate("\xF0\x9F\x98\x80"));
    CHECK("Comprimento ASCII",
        ps_utf8_length("casa") == 4);
    CHECK("Comprimento com acentos",
        ps_utf8_length("coração") == 7);
    CHECK("Comprimento com cedilha",
        ps_utf8_length("açúcar") == 6);
    CHECK("Comprimento vazio",
        ps_utf8_length("") == 0);
    CHECK("Comprimento invalido",
        ps_utf8_length("\xFF") == SIZE_MAX);
    CHECK("Palavra portuguesa",
        ps_word_validate("coração"));
    CHECK("Palavra maiuscula",
        ps_word_validate("ÁGUA"));
    CHECK("Palavra com cedilha",
        ps_word_validate("AÇÃO"));
    CHECK("Rejeitar numeros",
        !ps_word_validate("casa123"));
    CHECK("Rejeitar espacos",
        !ps_word_validate("boa tarde"));
    CHECK("Rejeitar simbolos",
        !ps_word_validate("casa!"));
    CHECK("Rejeitar palavra vazia",
        !ps_word_validate(""));
    CHECK("Rejeitar palavra nula",
        !ps_word_validate(NULL));
    CHECK("Rejeitar emoji como palavra",
        !ps_word_validate("\xF0\x9F\x98\x80"));
    CHECK("Minuscula ASCII",
        ps_to_lower('A') == 'a');
    CHECK("Minuscula acentuada",
        ps_to_lower(0xC1) == 0xE1);
    CHECK("Minuscula cedilha",
        ps_to_lower(0xC7) == 0xE7);
    CHECK("Conversao ASCII",
        ps_utf8_lower("CASA", output,
            sizeof(output)) &&
        strcmp(output, "casa") == 0);
    CHECK("Conversao portuguesa",
        ps_utf8_lower("CORAÇÃO", output,
            sizeof(output)) &&
        strcmp(output, "coração") == 0);
    CHECK("Conversao de acentos",
        ps_utf8_lower("ÁÉÍÓÚ", output,
            sizeof(output)) &&
        strcmp(output, "áéíóú") == 0);
    CHECK("Buffer insuficiente",
        !ps_utf8_lower("CASA", output, 4));
    CHECK("Buffer exato",
        ps_utf8_lower("CASA", output, 5) &&
        strcmp(output, "casa") == 0);
    CHECK("Conversao invalida",
        !ps_utf8_lower("\xFF", output,
            sizeof(output)));
    CHECK("Codificar ASCII",
        ps_utf8_encode('a', encoded) == 1 &&
        strcmp(encoded, "a") == 0);
    CHECK("Codificar cedilha",
        ps_utf8_encode(0xE7, encoded) == 2 &&
        strcmp(encoded, "ç") == 0);
    CHECK("Codificar tres bytes",
        ps_utf8_encode(0x20AC, encoded) == 3);
    CHECK("Codificar quatro bytes",
        ps_utf8_encode(0x1F600, encoded) == 4);
    CHECK("Rejeitar surrogate",
        ps_utf8_encode(0xD800, encoded) == 0);
    CHECK("Rejeitar codigo fora do limite",
        ps_utf8_encode(0x110000, encoded) == 0);
    printf("\nTOTAL: %d\n", total);
    printf("PASSARAM: %d\n", passed);
    printf("FALHARAM: %d\n", total - passed);
    return total == passed ? 0 : 1;
}