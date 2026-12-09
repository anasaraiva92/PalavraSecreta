#include "dictionary.h"
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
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
int main(int argc, char **argv) {
    if (argc != 3) {
        return 2;
    }
    PsDictionary original;
    PsDictionary expanded;
    PsDictionaryReport original_report = {0};
    PsDictionaryReport expanded_report = {0};
    ps_dictionary_init(&original);
    ps_dictionary_init(&expanded);
    CHECK("Carregar dicionario original",
        ps_dictionary_load_file(
            &original, argv[1],
            PS_CATEGORY_GENERAL,
            &original_report
        ));
    CHECK("Preservar 232 palavras originais",
        original.count == 232);
    CHECK("Carregar dicionario ampliado",
        ps_dictionary_load_file(
            &expanded, argv[2],
            PS_CATEGORY_GENERAL,
            &expanded_report
        ));
    CHECK("Sem palavras invalidas",
        expanded_report.invalid == 0);
    CHECK("Sem palavras duplicadas",
        expanded_report.duplicates == 0);
    CHECK("Contagem consistente",
        expanded.count == expanded_report.added);
    CHECK("Dicionario ampliado",
        expanded.count > original.count);
    int preserved = 1;
    for (size_t i = 0; i < original.count; i++) {
        if (!ps_dictionary_contains(
            &expanded,
            original.entries[i].word
        )) {
            preserved = 0;
        }
    }
    CHECK("Todas as palavras originais preservadas",
        preserved);
    CHECK("Palavra portuguesa com cedilha",
        ps_dictionary_contains(
            &expanded, "coração"
        ));
    CHECK("Palavra portuguesa com acento",
        ps_dictionary_contains(
            &expanded, "música"
        ) ||
        ps_dictionary_contains(
            &expanded, "médico"
        ));
    srand(2026);
    printf("\n===== CATEGORIAS =====\n");
    for (int i = 1; i < PS_CATEGORY_COUNT; i++) {
        PsCategory category = (PsCategory)i;
        const char *key = ps_category_key(category);
        size_t count = ps_dictionary_count(
            &expanded, category, 2, 64
        );
        printf("%s: %zu palavras\n", key, count);
        CHECK(key, count >= 30);
        size_t easy = ps_dictionary_count(
            &expanded, category, 4, 6
        );
        size_t medium = ps_dictionary_count(
            &expanded, category, 7, 9
        );
        size_t hard = ps_dictionary_count(
            &expanded, category, 10, 64
        );
        printf(
            "Facil: %zu | Medio: %zu | Dificil: %zu\n",
            easy, medium, hard
        );
        CHECK("Categoria com palavras faceis",
            easy > 0);
        CHECK("Categoria com palavras medias",
            medium > 0);
        CHECK("Categoria com palavras dificeis",
            hard > 0);
        int valid_selections = 1;
        for (int j = 0; j < 50; j++) {
            const PsDictionaryEntry *entry =
                ps_dictionary_random(
                    &expanded, category, 4, 64
                );
            PsGame game = {0};
            if (!entry ||
                entry->category != category ||
                !ps_game_init(
                    &game, entry->word, 5, 2, 0
                )) {
                valid_selections = 0;
                break;
            }
        }
        CHECK("Selecao e integracao com motor",
            valid_selections);
    }
    int all_playable = 1;
    for (size_t i = 0; i < expanded.count; i++) {
        PsGame game = {0};
        if (!ps_game_init(
            &game,
            expanded.entries[i].word,
            5, 2, 0
        )) {
            all_playable = 0;
            break;
        }
    }
    CHECK("Todas as palavras aceites pelo motor",
        all_playable);
    printf("\n===== RESUMO DO DICIONARIO =====\n");
    printf("Palavras unicas: %zu\n",
        expanded.count);
    printf("Facil: %zu\n",
        ps_dictionary_count(
            &expanded, PS_CATEGORY_ALL, 4, 6
        ));
    printf("Medio: %zu\n",
        ps_dictionary_count(
            &expanded, PS_CATEGORY_ALL, 7, 9
        ));
    printf("Dificil: %zu\n",
        ps_dictionary_count(
            &expanded, PS_CATEGORY_ALL, 10, 64
        ));
    printf("Palavras curtas: %zu\n",
        ps_dictionary_count(
            &expanded, PS_CATEGORY_ALL, 2, 3
        ));
    printf("Meta de 1200 palavras: %s\n",
        expanded.count >= 1200
            ? "ATINGIDA"
            : "POR COMPLETAR");
    ps_dictionary_free(&original);
    ps_dictionary_free(&expanded);
    printf("\nTOTAL: %d\n", total);
    printf("PASSARAM: %d\n", passed);
    printf("FALHARAM: %d\n", total - passed);
    return total == passed ? 0 : 1;
}