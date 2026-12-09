#include "pathguard.h"
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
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
int main(void)
{
    char long_path[PS_PATHGUARD_LIMIT + 2];
    memset(long_path, 'a', sizeof(long_path));
    long_path[sizeof(long_path) - 1] = '\0';
    check(
        ps_pathguard_compare(NULL, "a.txt") ==
        PS_PATHGUARD_ERROR,
        "Rejeitar primeiro caminho nulo"
    );
    check(
        ps_pathguard_compare("a.txt", NULL) ==
        PS_PATHGUARD_ERROR,
        "Rejeitar segundo caminho nulo"
    );
    check(
        ps_pathguard_compare("", "a.txt") ==
        PS_PATHGUARD_ERROR,
        "Rejeitar primeiro caminho vazio"
    );
    check(
        ps_pathguard_compare("a.txt", "") ==
        PS_PATHGUARD_ERROR,
        "Rejeitar segundo caminho vazio"
    );
    check(
        ps_pathguard_compare(long_path, "a.txt") ==
        PS_PATHGUARD_ERROR,
        "Rejeitar caminho demasiado longo"
    );
#ifdef _WIN32
    check(
        ps_pathguard_compare("a.txt", "a.txt") ==
        PS_PATHGUARD_SAME,
        "Identificar caminhos identicos"
    );
    check(
        ps_pathguard_compare("a.txt", "A.TXT") ==
        PS_PATHGUARD_SAME,
        "Ignorar maiusculas e minusculas"
    );
    check(
        ps_pathguard_compare("a.txt", ".\\a.txt") ==
        PS_PATHGUARD_SAME,
        "Normalizar diretorio atual"
    );
    check(
        ps_pathguard_compare(
            "data/a.txt",
            "data\\a.txt"
        ) == PS_PATHGUARD_SAME,
        "Normalizar barras"
    );
    check(
        ps_pathguard_compare(
            "data\\..\\a.txt",
            "a.txt"
        ) == PS_PATHGUARD_SAME,
        "Normalizar diretorio anterior"
    );
    check(
        ps_pathguard_compare(
            "data\\.\\a.txt",
            "data\\a.txt"
        ) == PS_PATHGUARD_SAME,
        "Normalizar ponto intermédio"
    );
    check(
        ps_pathguard_compare("a.txt", "b.txt") ==
        PS_PATHGUARD_DISTINCT,
        "Distinguir nomes diferentes"
    );
    check(
        ps_pathguard_compare(
            "data\\a.txt",
            "runtime\\a.txt"
        ) == PS_PATHGUARD_DISTINCT,
        "Distinguir diretorios diferentes"
    );
    check(
        ps_pathguard_compare(
            "a.txt",
            "a.txt:extra"
        ) == PS_PATHGUARD_ERROR,
        "Rejeitar fluxo alternativo"
    );
    check(
        ps_pathguard_compare(
            "a.txt",
            "b?.txt"
        ) == PS_PATHGUARD_ERROR,
        "Rejeitar caracteres especiais"
    );
    check(
        ps_pathguard_pair_safe(
            "runtime/pontuacoes.txt",
            "runtime/historico.txt"
        ),
        "Aceitar caminhos normais da aplicacao"
    );
    check(
        !ps_pathguard_pair_safe(
            "a.txt",
            "a.txt"
        ),
        "Rejeitar destinos identicos"
    );
    check(
        !ps_pathguard_pair_safe(
            "a.txt",
            "A.TXT"
        ),
        "Rejeitar destinos equivalentes"
    );
    check(
        !ps_pathguard_pair_safe(
            "a.txt",
            ".\\a.txt"
        ),
        "Rejeitar alias relativo"
    );
    check(
        !ps_pathguard_pair_safe(
            "a.txt",
            "a.txt.tmp"
        ),
        "Rejeitar colisao com temporario de pontos"
    );
    check(
        !ps_pathguard_pair_safe(
            "a.txt.tmp",
            "a.txt"
        ),
        "Rejeitar colisao com temporario do historico"
    );
    check(
        !ps_pathguard_pair_safe(
            "a.txt",
            ".\\A.TXT.TMP"
        ),
        "Rejeitar colisao temporaria equivalente"
    );
    check(
        ps_pathguard_pair_safe(
            "a.txt",
            "b.txt"
        ),
        "Aceitar quatro caminhos distintos"
    );
    {
        char absolute[PS_PATHGUARD_LIMIT + 1];
        DWORD length = GetFullPathNameA(
            "a.txt",
            sizeof(absolute),
            absolute,
            NULL
        );
        check(
            length > 0 &&
            length < sizeof(absolute),
            "Obter caminho absoluto"
        );
        if (length > 0 &&
            length < sizeof(absolute)) {
            check(
                ps_pathguard_compare(
                    "a.txt",
                    absolute
                ) == PS_PATHGUARD_SAME,
                "Comparar caminho absoluto e relativo"
            );
            check(
                !ps_pathguard_pair_safe(
                    "a.txt",
                    absolute
                ),
                "Rejeitar destinos absoluto e relativo"
            );
        }
    }
    {
        const char *original = "original.txt";
        const char *alias = "alias.txt";
        FILE *file = fopen(original, "wb");
        check(
            file != NULL,
            "Criar ficheiro isolado"
        );
        if (file) {
            int written = fputs("teste", file) >= 0;
            int closed = fclose(file) == 0;
            check(
                written && closed,
                "Guardar conteudo isolado"
            );
            if (CreateHardLinkA(
                    alias,
                    original,
                    NULL
                )) {
                check(
                    ps_pathguard_compare(
                        original,
                        alias
                    ) == PS_PATHGUARD_SAME,
                    "Identificar mesmo ficheiro fisico"
                );
                check(
                    !ps_pathguard_pair_safe(
                        original,
                        alias
                    ),
                    "Rejeitar alias fisico"
                );
                check(
                    DeleteFileA(alias) != 0,
                    "Remover alias isolado"
                );
            } else {
                check(
                    0,
                    "Criar hard link de teste"
                );
            }
            check(
                DeleteFileA(original) != 0,
                "Remover ficheiro isolado"
            );
        }
    }
#endif
    check(
        !ps_pathguard_pair_safe(NULL, "a.txt"),
        "Rejeitar caminho de pontos nulo"
    );
    check(
        !ps_pathguard_pair_safe("a.txt", NULL),
        "Rejeitar caminho de historico nulo"
    );
    check(
        !ps_pathguard_pair_safe("", "a.txt"),
        "Rejeitar caminho de pontos vazio"
    );
    check(
        !ps_pathguard_pair_safe("a.txt", ""),
        "Rejeitar caminho de historico vazio"
    );
    check(
        !ps_pathguard_pair_safe(long_path, "a.txt"),
        "Rejeitar caminho excessivo"
    );
    printf("\n===== RESULTADOS PATHGUARD =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0 ? 0 : 1;
}