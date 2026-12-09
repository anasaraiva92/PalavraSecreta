#include "dictionary.h"
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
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
static FILE *make_stream(const char *text) {
    FILE *stream = tmpfile();
    if (!stream) {
        return NULL;
    }
    size_t length = strlen(text);
    if (fwrite(text, 1, length, stream) != length) {
        fclose(stream);
        return NULL;
    }
    rewind(stream);
    return stream;
}
int main(int argc, char **argv) {
    PsDictionary dict;
    PsCategory category;
    PsDictionaryReport report;
    const PsDictionaryEntry *entry;
    ps_dictionary_init(&dict);
    CHECK("Dicionario inicialmente vazio",
        dict.count == 0);
    CHECK("Memoria inicialmente vazia",
        dict.entries == NULL);
    CHECK("Nome da categoria animais",
        strcmp(
            ps_category_name(PS_CATEGORY_ANIMALS),
            "Animais"
        ) == 0);
    CHECK("Nome da categoria musica",
        strcmp(
            ps_category_name(PS_CATEGORY_MUSIC),
            "Música"
        ) == 0);
    CHECK("Chave da categoria tecnologia",
        strcmp(
            ps_category_key(PS_CATEGORY_TECHNOLOGY),
            "technology"
        ) == 0);
    CHECK("Rejeitar categoria invalida",
        ps_category_name(PS_CATEGORY_COUNT)
            == NULL);
    CHECK("Rejeitar chave invalida",
        ps_category_key(PS_CATEGORY_COUNT)
            == NULL);
    CHECK("Interpretar categoria inglesa",
        ps_category_parse("animals", &category) &&
        category == PS_CATEGORY_ANIMALS);
    CHECK("Interpretar categoria portuguesa",
        ps_category_parse("Música", &category) &&
        category == PS_CATEGORY_MUSIC);
    CHECK("Interpretar maiusculas e espacos",
        ps_category_parse(" MUSIC ", &category) &&
        category == PS_CATEGORY_MUSIC);
    CHECK("Rejeitar categoria desconhecida",
        !ps_category_parse("unknown", &category));
    CHECK("Adicionar palavra",
        ps_dictionary_add(
            &dict, "casa", PS_CATEGORY_OBJECTS
        ) == PS_DICT_ADDED);
    CHECK("Adicionar palavra acentuada",
        ps_dictionary_add(
            &dict, "coração", PS_CATEGORY_GENERAL
        ) == PS_DICT_ADDED);
    CHECK("Adicionar palavra maiuscula",
        ps_dictionary_add(
            &dict, "GUITARRA", PS_CATEGORY_MUSIC
        ) == PS_DICT_ADDED);
    CHECK("Adicionar animal",
        ps_dictionary_add(
            &dict, "elefante", PS_CATEGORY_ANIMALS
        ) == PS_DICT_ADDED);
    CHECK("Adicionar alimento",
        ps_dictionary_add(
            &dict, "maçã", PS_CATEGORY_FOOD
        ) == PS_DICT_ADDED);
    CHECK("Contagem de cinco palavras",
        dict.count == 5);
    CHECK("Pesquisar palavra existente",
        ps_dictionary_contains(&dict, "casa"));
    CHECK("Pesquisar palavra maiuscula",
        ps_dictionary_contains(&dict, "CASA"));
    CHECK("Pesquisar palavra acentuada",
        ps_dictionary_contains(&dict, "CORAÇÃO"));
    CHECK("Palavra inexistente",
        !ps_dictionary_contains(&dict, "porto"));
    CHECK("Detetar duplicado",
        ps_dictionary_add(
            &dict, "casa", PS_CATEGORY_OBJECTS
        ) == PS_DICT_DUPLICATE);
    CHECK("Detetar duplicado noutra categoria",
        ps_dictionary_add(
            &dict, "CASA", PS_CATEGORY_GENERAL
        ) == PS_DICT_DUPLICATE);
    CHECK("Duplicados nao alteram contagem",
        dict.count == 5);
    CHECK("Rejeitar numeros",
        ps_dictionary_add(
            &dict, "casa1", PS_CATEGORY_GENERAL
        ) == PS_DICT_INVALID);
    CHECK("Rejeitar simbolos",
        ps_dictionary_add(
            &dict, "casa!", PS_CATEGORY_GENERAL
        ) == PS_DICT_INVALID);
    CHECK("Rejeitar espacos",
        ps_dictionary_add(
            &dict, "boa tarde", PS_CATEGORY_GENERAL
        ) == PS_DICT_INVALID);
    CHECK("Rejeitar palavra vazia",
        ps_dictionary_add(
            &dict, "", PS_CATEGORY_GENERAL
        ) == PS_DICT_INVALID);
    CHECK("Rejeitar palavra de uma letra",
        ps_dictionary_add(
            &dict, "a", PS_CATEGORY_GENERAL
        ) == PS_DICT_INVALID);
    CHECK("Rejeitar categoria todas como entrada",
        ps_dictionary_add(
            &dict, "porto", PS_CATEGORY_ALL
        ) == PS_DICT_INVALID);
    CHECK("Rejeitar dicionario nulo",
        ps_dictionary_add(
            NULL, "porto", PS_CATEGORY_GENERAL
        ) == PS_DICT_INVALID);
    CHECK("Contar todas as categorias",
        ps_dictionary_count(
            &dict, PS_CATEGORY_ALL, 2, 64
        ) == 5);
    CHECK("Contar categoria musica",
        ps_dictionary_count(
            &dict, PS_CATEGORY_MUSIC, 2, 64
        ) == 1);
    CHECK("Filtrar palavras de quatro letras",
        ps_dictionary_count(
            &dict, PS_CATEGORY_ALL, 4, 4
        ) == 2);
    CHECK("Filtrar palavras longas",
        ps_dictionary_count(
            &dict, PS_CATEGORY_ALL, 7, 64
        ) == 3);
    CHECK("Categoria vazia",
        ps_dictionary_count(
            &dict, PS_CATEGORY_SPORTS, 2, 64
        ) == 0);
    CHECK("Intervalo invalido",
        ps_dictionary_count(
            &dict, PS_CATEGORY_ALL, 10, 2
        ) == 0);
    entry = ps_dictionary_at(
        &dict, PS_CATEGORY_MUSIC, 2, 64, 0
    );
    CHECK("Obter palavra de musica",
        entry &&
        strcmp(entry->word, "guitarra") == 0);
    CHECK("Comprimento da palavra",
        entry && entry->length == 8);
    CHECK("Categoria da palavra",
        entry &&
        entry->category == PS_CATEGORY_MUSIC);
    CHECK("Indice inexistente",
        ps_dictionary_at(
            &dict, PS_CATEGORY_MUSIC, 2, 64, 1
        ) == NULL);
    CHECK("Selecao em categoria vazia",
        ps_dictionary_random(
            &dict, PS_CATEGORY_SPORTS, 2, 64
        ) == NULL);
    srand(12345);
    entry = ps_dictionary_random(
        &dict, PS_CATEGORY_ANIMALS, 2, 64
    );
    CHECK("Selecao aleatoria por categoria",
        entry &&
        strcmp(entry->word, "elefante") == 0);
    int selections_valid = 1;
    for (int i = 0; i < 200; i++) {
        entry = ps_dictionary_random(
            &dict, PS_CATEGORY_ALL, 4, 4
        );
        if (!entry || entry->length != 4) {
            selections_valid = 0;
        }
    }
    CHECK("Duzentas selecoes respeitam filtro",
        selections_valid);
    entry = ps_dictionary_random(
        &dict, PS_CATEGORY_MUSIC, 2, 64
    );
    PsGame game = {0};
    CHECK("Integracao com motor do jogo",
        entry &&
        ps_game_init(
            &game, entry->word, 5, 2, 0
        ));
    CHECK("Vitoria com palavra do dicionario",
        ps_game_guess_word(
            &game, "GUITARRA"
        ) == PS_MOVE_WON);
    FILE *stream = make_stream(
        "\xEF\xBB\xBF# Dicionario de teste\n"
        "\n"
        "animals|golfinho\n"
        "music|piano\n"
        "food|laranja\n"
        "general|CORAÇÃO\n"
        "invalid|teste\n"
        "animals|123\n"
        "all|teste\n"
        "computador\n"
    );
    CHECK("Criar fluxo de dicionario",
        stream != NULL);
    if (stream) {
        CHECK("Carregar fluxo UTF-8",
            ps_dictionary_load_stream(
                &dict,
                stream,
                PS_CATEGORY_TECHNOLOGY,
                &report
            ));
        CHECK("Contar dez linhas",
            report.lines == 10);
        CHECK("Quatro palavras adicionadas",
            report.added == 4);
        CHECK("Um duplicado encontrado",
            report.duplicates == 1);
        CHECK("Tres entradas invalidas",
            report.invalid == 3);
        CHECK("Duas linhas ignoradas",
            report.ignored == 2);
        CHECK("Contagem apos carregamento",
            dict.count == 9);
        CHECK("Categoria predefinida",
            ps_dictionary_count(
                &dict,
                PS_CATEGORY_TECHNOLOGY,
                2, 64
            ) == 1);
        CHECK("Palavra carregada corretamente",
            ps_dictionary_contains(
                &dict, "golfinho"
            ));
        fclose(stream);
    }
    stream = make_stream(
        "  nature | floresta  \r\n"
        "music|violino"
    );
    CHECK("Criar fluxo com CRLF",
        stream != NULL);
    if (stream) {
        CHECK("Carregar CRLF e ultima linha",
            ps_dictionary_load_stream(
                &dict,
                stream,
                PS_CATEGORY_GENERAL,
                &report
            ));
        CHECK("Adicionar duas palavras",
            report.added == 2);
        CHECK("Remover espacos exteriores",
            ps_dictionary_contains(
                &dict, "floresta"
            ));
        CHECK("Aceitar linha sem quebra final",
            ps_dictionary_contains(
                &dict, "violino"
            ));
        fclose(stream);
    }
    char long_word[66];
    memset(long_word, 'a', 65);
    long_word[65] = '\0';
    CHECK("Rejeitar palavra de 65 letras",
        ps_dictionary_add(
            &dict,
            long_word,
            PS_CATEGORY_GENERAL
        ) == PS_DICT_INVALID);
    long_word[64] = '\0';
    CHECK("Aceitar palavra de 64 letras",
        ps_dictionary_add(
            &dict,
            long_word,
            PS_CATEGORY_GENERAL
        ) == PS_DICT_ADDED);
    CHECK("Filtrar palavra de 64 letras",
        ps_dictionary_count(
            &dict, PS_CATEGORY_ALL, 64, 64
        ) == 1);
    CHECK("Rejeitar fluxo nulo",
        !ps_dictionary_load_stream(
            &dict,
            NULL,
            PS_CATEGORY_GENERAL,
            &report
        ));
    CHECK("Rejeitar caminho nulo",
        !ps_dictionary_load_file(
            &dict,
            NULL,
            PS_CATEGORY_GENERAL,
            &report
        ));
    CHECK("Rejeitar ficheiro inexistente",
        !ps_dictionary_load_file(
            &dict,
            "build/__ps_missing_dictionary_92731__.txt",
            PS_CATEGORY_GENERAL,
            &report
        ));
    ps_dictionary_free(&dict);
    CHECK("Libertar memoria",
        dict.entries == NULL);
    CHECK("Limpar contagem",
        dict.count == 0);
    CHECK("Limpar capacidade",
        dict.capacity == 0);
    ps_dictionary_free(&dict);
    CHECK("Libertacao repetida segura",
        dict.entries == NULL);
    CHECK("Reutilizar dicionario",
        ps_dictionary_add(
            &dict, "porto", PS_CATEGORY_GEOGRAPHY
        ) == PS_DICT_ADDED);
    ps_dictionary_free(&dict);
    int growth_valid = 1;
    for (int i = 0; i < 100; i++) {
        char word[5] = {
            'a',
            (char)('a' + i / 26),
            (char)('a' + i % 26),
            'b',
            '\0'
        };
        if (ps_dictionary_add(
            &dict,
            word,
            PS_CATEGORY_GENERAL
        ) != PS_DICT_ADDED) {
            growth_valid = 0;
        }
    }
    CHECK("Crescimento dinamico da memoria",
        growth_valid && dict.count == 100);
    CHECK("Capacidade suficiente",
        dict.capacity >= dict.count);
    ps_dictionary_free(&dict);
    CHECK("Receber caminho do dicionario original",
        argc == 2);
    if (argc == 2) {
        CHECK("Carregar dicionario original",
            ps_dictionary_load_file(
                &dict,
                argv[1],
                PS_CATEGORY_GENERAL,
                &report
            ));
        CHECK("Dicionario original nao vazio",
            dict.count > 0);
        CHECK("Contagem consistente",
            dict.count == report.added);
        CHECK("Relatorio consistente",
            report.lines ==
                report.added +
                report.duplicates +
                report.invalid +
                report.ignored);
        CHECK("Encontrar palavras elegiveis",
            ps_dictionary_count(
                &dict, PS_CATEGORY_ALL, 4, 64
            ) > 0);
        printf("\n===== DICIONARIO ORIGINAL =====\n");
        printf("Linhas: %zu\n", report.lines);
        printf("Palavras unicas: %zu\n", report.added);
        printf("Duplicados: %zu\n", report.duplicates);
        printf("Invalidas: %zu\n", report.invalid);
        printf("Ignoradas: %zu\n", report.ignored);
        printf("Palavras de 4 a 6 letras: %zu\n",
            ps_dictionary_count(
                &dict, PS_CATEGORY_ALL, 4, 6
            ));
        printf("Palavras de 7 a 9 letras: %zu\n",
            ps_dictionary_count(
                &dict, PS_CATEGORY_ALL, 7, 9
            ));
        printf("Palavras de 10 a 64 letras: %zu\n",
            ps_dictionary_count(
                &dict, PS_CATEGORY_ALL, 10, 64
            ));
    }
    ps_dictionary_free(&dict);
    printf("\nTOTAL: %d\n", total);
    printf("PASSARAM: %d\n", passed);
    printf("FALHARAM: %d\n", total - passed);
    return total == passed ? 0 : 1;
}