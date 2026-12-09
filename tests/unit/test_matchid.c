#include "matchid.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#define SAMPLE_COUNT 10000
static int passed = 0;
static int failed = 0;
static void check(int condition, const char *name)
{
    if (condition) {
        ++passed;
        printf("PASS: %s\n", name);
    } else {
        ++failed;
        printf("FAIL: %s\n", name);
    }
}
static int compare_ids(
    const void *first,
    const void *second
)
{
    return strcmp(
        (const char *)first,
        (const char *)second
    );
}
int main(void)
{
    char first[PS_MATCHID_CAPACITY] = {0};
    char second[PS_MATCHID_CAPACITY] = {0};
    char upper[PS_MATCHID_CAPACITY] = {0};
    char small[8] = "teste";
    char (*samples)[PS_MATCHID_CAPACITY];
    size_t i;
    int generated = 1;
    int valid = 1;
    int unique = 1;
    int lowercase = 1;
    check(
        PS_MATCHID_LENGTH == 36,
        "Comprimento definido"
    );
    check(
        PS_MATCHID_CAPACITY == 37,
        "Capacidade definida"
    );
    check(
        !ps_matchid_generate(NULL, 37),
        "Rejeitar destino nulo"
    );
    check(
        !ps_matchid_generate(small, sizeof(small)),
        "Rejeitar destino demasiado pequeno"
    );
    check(
        strcmp(small, "teste") == 0,
        "Preservar destino demasiado pequeno"
    );
    check(
        !ps_matchid_generate(first, 0),
        "Rejeitar capacidade zero"
    );
    check(
        !ps_matchid_validate(NULL),
        "Rejeitar identificador nulo"
    );
    check(
        !ps_matchid_validate(""),
        "Rejeitar identificador vazio"
    );
    check(
        !ps_matchid_validate("123"),
        "Rejeitar identificador curto"
    );
    check(
        ps_matchid_validate(
            "12345678-1234-4234-8234-123456789abc"
        ),
        "Aceitar UUID valido"
    );
    check(
        ps_matchid_validate(
            "12345678-1234-4234-A234-123456789ABC"
        ),
        "Aceitar caracteres hexadecimais maiusculos"
    );
    check(
        !ps_matchid_validate(
            "12345678-1234-1234-8234-123456789abc"
        ),
        "Rejeitar versao incorreta"
    );
    check(
        !ps_matchid_validate(
            "12345678-1234-4234-7234-123456789abc"
        ),
        "Rejeitar variante incorreta"
    );
    check(
        !ps_matchid_validate(
            "12345678-1234-4234-c234-123456789abc"
        ),
        "Rejeitar variante superior"
    );
    check(
        !ps_matchid_validate(
            "12345678-1234-4234-8234-123456789abz"
        ),
        "Rejeitar caracter nao hexadecimal"
    );
    check(
        !ps_matchid_validate(
            "12345678_1234-4234-8234-123456789abc"
        ),
        "Rejeitar separador incorreto"
    );
    check(
        !ps_matchid_validate(
            "00000000-0000-0000-0000-000000000000"
        ),
        "Rejeitar identificador zero"
    );
    check(
        !ps_matchid_validate(
            "12345678-1234-4234-8234-123456789abcd"
        ),
        "Rejeitar identificador demasiado longo"
    );
    check(
        ps_matchid_generate(
            first,
            sizeof(first)
        ),
        "Gerar primeiro identificador"
    );
    check(
        ps_matchid_validate(first),
        "Validar primeiro identificador"
    );
    check(
        strlen(first) == 36,
        "Confirmar comprimento gerado"
    );
    check(
        first[36] == '\0',
        "Confirmar terminacao da cadeia"
    );
    check(
        first[14] == '4',
        "Confirmar UUID versao quatro"
    );
    check(
        first[19] == '8' ||
        first[19] == '9' ||
        first[19] == 'a' ||
        first[19] == 'b',
        "Confirmar variante UUID"
    );
    check(
        ps_matchid_generate(
            second,
            sizeof(second)
        ),
        "Gerar segundo identificador"
    );
    check(
        ps_matchid_validate(second),
        "Validar segundo identificador"
    );
    check(
        !ps_matchid_equal(first, second),
        "Distinguir identificadores gerados"
    );
    check(
        ps_matchid_equal(first, first),
        "Comparar identificador consigo proprio"
    );
    for (i = 0; i < sizeof(upper); ++i) {
        upper[i] = (char)toupper(
            (unsigned char)first[i]
        );
    }
    check(
        ps_matchid_validate(upper),
        "Validar identificador em maiusculas"
    );
    check(
        ps_matchid_equal(first, upper),
        "Comparacao independente de maiusculas"
    );
    check(
        !ps_matchid_equal(NULL, first),
        "Rejeitar primeira comparacao nula"
    );
    check(
        !ps_matchid_equal(first, NULL),
        "Rejeitar segunda comparacao nula"
    );
    check(
        !ps_matchid_equal("invalido", "invalido"),
        "Nao considerar identificadores invalidos iguais"
    );
    printf("\n===== AMOSTRA DE IDENTIFICADORES =====\n");
    printf("Primeiro: %s\n", first);
    printf("Segundo: %s\n", second);
    samples = malloc(
        SAMPLE_COUNT * sizeof(*samples)
    );
    check(
        samples != NULL,
        "Reservar memoria para dez mil identificadores"
    );
    if (samples) {
        for (i = 0; i < SAMPLE_COUNT; ++i) {
            size_t j;
            if (!ps_matchid_generate(
                    samples[i],
                    sizeof(samples[i])
                )) {
                generated = 0;
                break;
            }
            if (!ps_matchid_validate(samples[i])) {
                valid = 0;
            }
            for (j = 0;
                 j < PS_MATCHID_LENGTH;
                 ++j) {
                if (samples[i][j] >= 'A' &&
                    samples[i][j] <= 'F') {
                    lowercase = 0;
                }
            }
        }
        check(
            generated && i == SAMPLE_COUNT,
            "Gerar dez mil identificadores"
        );
        check(
            generated && valid,
            "Validar toda a amostra"
        );
        check(
            generated && lowercase,
            "Formato canonico em minusculas"
        );
        if (generated) {
            qsort(
                samples,
                SAMPLE_COUNT,
                sizeof(*samples),
                compare_ids
            );
            for (i = 1; i < SAMPLE_COUNT; ++i) {
                if (strcmp(
                        samples[i - 1],
                        samples[i]
                    ) == 0) {
                    unique = 0;
                    break;
                }
            }
            check(
                unique,
                "Ausencia de duplicados na amostra"
            );
            printf(
                "Identificadores analisados: %d\n",
                SAMPLE_COUNT
            );
        } else {
            check(
                0,
                "Amostra completa para verificar duplicados"
            );
        }
        free(samples);
    }
    printf("\n===== RESULTADOS MATCHID =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0 ? 0 : 1;
}