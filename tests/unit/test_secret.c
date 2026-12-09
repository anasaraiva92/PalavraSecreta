#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "secret.h"
static int passed = 0;
static int failed = 0;
static void check(
    int condition,
    const char *name
)
{
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}
static FILE *new_stream(void)
{
    FILE *stream = tmpfile();
    if (!stream) exit(EXIT_FAILURE);
    return stream;
}
static int simulate(
    const char *commands,
    char *secret,
    size_t capacity,
    size_t minimum,
    size_t maximum,
    char *buffer,
    size_t buffer_capacity
)
{
    FILE *input = new_stream();
    FILE *output = new_stream();
    fputs(commands, input);
    rewind(input);
    int result = ps_secret_read(
        input,
        output,
        secret,
        capacity,
        minimum,
        maximum
    );
    fflush(output);
    rewind(output);
    size_t n = fread(
        buffer,
        1,
        buffer_capacity - 1,
        output
    );
    buffer[n] = '\0';
    fclose(input);
    fclose(output);
    return result;
}
int main(void)
{
    char secret[PS_SECRET_CAPACITY];
    char buffer[16384];
    check(
        ps_secret_validate("casa", 4, 6),
        "Validar palavra simples"
    );
    check(
        ps_secret_validate("coração", 7, 9),
        "Validar palavra com til e cedilha"
    );
    check(
        ps_secret_validate("música", 4, 6),
        "Validar palavra acentuada"
    );
    check(
        ps_secret_validate("CORAÇÃO", 7, 9),
        "Aceitar letras maiusculas"
    );
    check(
        ps_secret_validate("computador", 10, 64),
        "Validar dificuldade dificil"
    );
    check(
        !ps_secret_validate("1234", 4, 6),
        "Rejeitar numeros"
    );
    check(
        !ps_secret_validate("ca1a", 4, 6),
        "Rejeitar numeros entre letras"
    );
    check(
        !ps_secret_validate("ca$a", 4, 6),
        "Rejeitar simbolos"
    );
    check(
        !ps_secret_validate("ca sa", 4, 6),
        "Rejeitar espacos internos"
    );
    check(
        !ps_secret_validate("sol", 4, 6),
        "Rejeitar palavra demasiado curta"
    );
    check(
        !ps_secret_validate("coração", 4, 6),
        "Rejeitar palavra demasiado longa"
    );
    check(
        !ps_secret_validate("", 4, 6),
        "Rejeitar palavra vazia"
    );
    check(
        !ps_secret_validate(NULL, 4, 6),
        "Rejeitar palavra nula"
    );
    check(
        !ps_secret_validate("casa", 0, 6),
        "Rejeitar minimo invalido"
    );
    check(
        !ps_secret_validate("casa", 6, 4),
        "Rejeitar intervalo invertido"
    );
    check(
        !ps_secret_validate("casa", 4, 65),
        "Rejeitar limite superior a 64"
    );
    char long_word[65];
    memset(long_word, 'a', 64);
    long_word[64] = '\0';
    check(
        ps_secret_validate(long_word, 10, 64),
        "Aceitar palavra de 64 letras"
    );
    check(
        simulate(
            "casa\n",
            secret, sizeof(secret),
            4, 6,
            buffer, sizeof(buffer)
        ),
        "Ler palavra secreta"
    );
    check(
        strcmp(secret, "casa") == 0,
        "Guardar palavra corretamente"
    );
    check(
        strstr(buffer, "casa") == NULL,
        "Nao apresentar palavra secreta"
    );
    check(
        strstr(
            buffer,
            "Palavra secreta aceite."
        ) != NULL,
        "Confirmar sem revelar segredo"
    );
    check(
        simulate(
            "CORAÇÃO\n",
            secret, sizeof(secret),
            7, 9,
            buffer, sizeof(buffer)
        ),
        "Ler palavra portuguesa maiuscula"
    );
    check(
        strcmp(secret, "coração") == 0,
        "Normalizar maiusculas Unicode"
    );
    check(
        strstr(buffer, "CORAÇÃO") == NULL &&
        strstr(buffer, "coração") == NULL,
        "Nao revelar segredo com acentos"
    );
    check(
        simulate(
            "  música  \n",
            secret, sizeof(secret),
            4, 6,
            buffer, sizeof(buffer)
        ),
        "Aceitar espacos exteriores"
    );
    check(
        strcmp(secret, "música") == 0,
        "Remover espacos exteriores"
    );
    check(
        simulate(
            "1234\nsol\ncoração\ncasa\n",
            secret, sizeof(secret),
            4, 6,
            buffer, sizeof(buffer)
        ),
        "Recuperar de entradas invalidas"
    );
    check(
        strcmp(secret, "casa") == 0,
        "Guardar apenas palavra valida"
    );
    check(
        strstr(buffer, "Palavra inválida.") != NULL,
        "Apresentar mensagem de validacao"
    );
    check(
        strstr(buffer, "1234") == NULL &&
        strstr(buffer, "sol") == NULL &&
        strstr(buffer, "coração") == NULL &&
        strstr(buffer, "casa") == NULL,
        "Nao revelar entradas validas ou invalidas"
    );
    check(
        !simulate(
            "",
            secret, sizeof(secret),
            4, 6,
            buffer, sizeof(buffer)
        ),
        "Tratar fim de entrada"
    );
    check(
        secret[0] == '\0',
        "Limpar segredo apos cancelamento"
    );
    check(
        !simulate(
            "1234\n",
            secret, sizeof(secret),
            4, 6,
            buffer, sizeof(buffer)
        ),
        "Cancelar apos entrada invalida e EOF"
    );
    check(
        secret[0] == '\0',
        "Nao conservar entrada invalida"
    );
    char small[3];
    check(
        !simulate(
            "casa\n",
            small, sizeof(small),
            4, 6,
            buffer, sizeof(buffer)
        ),
        "Rejeitar capacidade insuficiente"
    );
    check(
        small[0] == '\0',
        "Limpar destino insuficiente"
    );
    char oversized[350];
    memset(oversized, 'a', 300);
    strcpy(oversized + 300, "\ncasa\n");
    check(
        simulate(
            oversized,
            secret, sizeof(secret),
            4, 6,
            buffer, sizeof(buffer)
        ),
        "Recuperar de entrada excessivamente longa"
    );
    check(
        strcmp(secret, "casa") == 0,
        "Entrada longa nao interfere na seguinte"
    );
    check(
        !ps_secret_read(
            NULL, stdout,
            secret, sizeof(secret), 4, 6
        ),
        "Rejeitar entrada nula"
    );
    check(
        !ps_secret_read(
            stdin, NULL,
            secret, sizeof(secret), 4, 6
        ),
        "Rejeitar saida nula"
    );
    check(
        !ps_secret_read(
            stdin, stdout,
            NULL, 0, 4, 6
        ),
        "Rejeitar destino nulo"
    );
    check(
        !ps_secret_read(
            stdin, stdout,
            secret, sizeof(secret), 6, 4
        ),
        "Rejeitar limites invalidos na leitura"
    );
    check(
        simulate(
            "coração\n",
            secret, sizeof(secret),
            7, 9,
            buffer, sizeof(buffer)
        ),
        "Preparar demonstracao privada"
    );
    check(
        strchr(buffer, 27) == NULL,
        "Interface sem codigos ANSI"
    );
    printf(
        "\n===== DEMONSTRACAO PRIVADA =====\n"
    );
    printf("%s", buffer);
    printf(
        "A palavra introduzida nao sera "
        "incluida neste relatorio.\n"
    );
    printf(
        "\n===== RESULTADOS SECRET =====\n"
    );
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}