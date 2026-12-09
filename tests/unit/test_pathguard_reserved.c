#include <stdio.h>
#include <string.h>
#include "pathguard.h"
static unsigned int passed = 0;
static unsigned int failed = 0;
static void check(int condition, const char *label)
{
    printf("%s: %s\n",
        condition ? "PASS" : "FAIL", label);
    if (condition) {
        ++passed;
    } else {
        ++failed;
    }
}
static void reject(const char *path)
{
    char label[512];
    snprintf(label, sizeof(label),
        "Rejeitar caminho reservado: %s", path);
    check(
        ps_pathguard_compare(
            path, "dados_validos.txt"
        ) == PS_PATHGUARD_ERROR,
        label
    );
}
static void accept(const char *path)
{
    char label[512];
    snprintf(label, sizeof(label),
        "Aceitar caminho valido: %s", path);
    check(
        ps_pathguard_compare(
            path, "dados_validos.txt"
        ) == PS_PATHGUARD_DISTINCT,
        label
    );
}
int main(void)
{
    size_t i;
    int n;
    char path[128];
    const char *reserved[] = {
        "CON",
        "PRN",
        "AUX",
        "NUL",
        "CONIN$",
        "CONOUT$",
        "con",
        "prn",
        "aux",
        "nul",
        "CoN",
        "NuL",
        "conin$",
        "conout$",
        "CON.txt",
        "PRN.txt",
        "AUX.txt",
        "NUL.txt",
        "CONIN$.txt",
        "CONOUT$.txt",
        "nul.tar.gz",
        "con .txt",
        "aux .txt",
        "PRN .dat",
        "NUL.",
        "CON ",
        ".\\CON.txt",
        "pasta\\NUL.txt",
        "CON\\dados.txt",
        "pasta\\AUX\\dados.txt",
        "pasta/PRN/dados.txt"
    };
    const char *valid[] = {
        "CONSOLE.txt",
        "CONEXAO.txt",
        "CON1.txt",
        "PRNT.txt",
        "AUXILIAR.txt",
        "NULO.txt",
        "NUL1.txt",
        "COM10.txt",
        "COM11.txt",
        "LPT10.txt",
        "LPT11.txt",
        "COMPUTADOR.txt",
        "COMA.txt",
        "LPTA.txt",
        "CONIN$extra.txt",
        "CONOUT$extra.txt",
        "pontuacoes.txt",
        "historico.txt",
        "partida_pendente.txt",
        "transacao.txt",
        "palavra_secreta.lock",
        "pontuacoes.txt.tmp",
        "historico.txt.tmp"
    };
    puts("\n===== DISPOSITIVOS RESERVADOS =====");
    for (i = 0;
         i < sizeof(reserved) / sizeof(reserved[0]);
         ++i) {
        reject(reserved[i]);
    }
    puts("\n===== PORTAS NUMERADAS =====");
    for (n = 0; n <= 9; ++n) {
        snprintf(path, sizeof(path), "COM%d", n);
        reject(path);
        snprintf(path, sizeof(path), "LPT%d", n);
        reject(path);
        snprintf(path, sizeof(path), "com%d.txt", n);
        reject(path);
        snprintf(path, sizeof(path), "lpt%d.dat", n);
        reject(path);
        snprintf(path, sizeof(path),
            "pasta\\COM%d\\dados.txt", n);
        reject(path);
        snprintf(path, sizeof(path),
            "pasta\\LPT%d\\dados.txt", n);
        reject(path);
    }
    puts("\n===== ALGARISMOS SOBRESCRITOS =====");
    reject("COM\xB9.txt");
    reject("COM\xB2.txt");
    reject("COM\xB3.txt");
    reject("LPT\xB9.txt");
    reject("LPT\xB2.txt");
    reject("LPT\xB3.txt");
    reject("COM\xC2\xB9.txt");
    reject("COM\xC2\xB2.txt");
    reject("COM\xC2\xB3.txt");
    reject("LPT\xC2\xB9.txt");
    reject("LPT\xC2\xB2.txt");
    reject("LPT\xC2\xB3.txt");
    puts("\n===== NOMES VALIDOS =====");
    for (i = 0;
         i < sizeof(valid) / sizeof(valid[0]);
         ++i) {
        accept(valid[i]);
    }
    puts("\n===== PROTECAO DOS PARES =====");
    check(
        !ps_pathguard_pair_safe(
            "CON.txt", "historico.txt"
        ),
        "Rejeitar pontuacoes reservadas"
    );
    check(
        !ps_pathguard_pair_safe(
            "pontuacoes.txt", "NUL.txt"
        ),
        "Rejeitar historico reservado"
    );
    check(
        !ps_pathguard_pair_safe(
            "COM1", "historico.txt"
        ),
        "Rejeitar porta de comunicacao"
    );
    check(
        !ps_pathguard_pair_safe(
            "pontuacoes.txt", "LPT1"
        ),
        "Rejeitar porta de impressao"
    );
    check(
        ps_pathguard_pair_safe(
            "pontuacoes.txt", "historico.txt"
        ),
        "Aceitar ficheiros permanentes normais"
    );
    check(
        ps_pathguard_pair_safe(
            "palavra_secreta.lock",
            "transacao.txt"
        ),
        "Aceitar bloqueio e transacao distintos"
    );
    check(
        !ps_pathguard_pair_safe(
            "pontuacoes.txt",
            "pontuacoes.txt.tmp"
        ),
        "Rejeitar colisao com temporario"
    );
    check(
        !ps_pathguard_pair_safe(
            "historico.txt",
            ".\\historico.txt"
        ),
        "Rejeitar caminhos equivalentes"
    );
    puts("\n===== ARGUMENTOS INVALIDOS =====");
    check(
        ps_pathguard_compare(
            NULL, "historico.txt"
        ) == PS_PATHGUARD_ERROR,
        "Rejeitar caminho nulo"
    );
    check(
        ps_pathguard_compare(
            "", "historico.txt"
        ) == PS_PATHGUARD_ERROR,
        "Rejeitar caminho vazio"
    );
    check(
        !ps_pathguard_pair_safe(
            "pontuacoes.txt", NULL
        ),
        "Rejeitar par com caminho nulo"
    );
    printf("\n===== RESULTADOS NOMES RESERVADOS =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}