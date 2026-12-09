#include "history.h"
#include "historyfile.h"
#include "historyfilter.h"
#include "historyview.h"
#include "historymenu.h"
#include "unicode.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TEST_PATH "historico_integracao.txt"
#define COPY_PATH "historico_copia.txt"
static unsigned int passed = 0;
static unsigned int failed = 0;
static char buffer[524288];
static void check(int condition, const char *name)
{
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}
static int contains(const char *text)
{
    return strstr(buffer, text) != NULL;
}
static int run_menu(
    const PsHistory *history,
    PsDisplay *display,
    const char *commands
)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    size_t length;
    int result;
    int complete;
    buffer[0] = '\0';
    if (input == NULL || output == NULL) {
        if (input != NULL) {
            fclose(input);
        }
        if (output != NULL) {
            fclose(output);
        }
        return 0;
    }
    if (fputs(commands, input) == EOF ||
        fflush(input) != 0 ||
        fseek(input, 0, SEEK_SET) != 0) {
        fclose(input);
        fclose(output);
        return 0;
    }
    result = ps_historymenu_run(
        input,
        output,
        history,
        display
    );
    if (fflush(output) != 0 ||
        fseek(output, 0, SEEK_SET) != 0) {
        fclose(input);
        fclose(output);
        return 0;
    }
    length = fread(
        buffer,
        1,
        sizeof(buffer) - 1,
        output
    );
    buffer[length] = '\0';
    complete = !ferror(output) && feof(output);
    fclose(input);
    fclose(output);
    return result && complete;
}
static int same_file(
    const char *first,
    const char *second
)
{
    FILE *a = fopen(first, "rb");
    FILE *b = fopen(second, "rb");
    int x;
    int y;
    int equal = 1;
    if (a == NULL || b == NULL) {
        if (a != NULL) {
            fclose(a);
        }
        if (b != NULL) {
            fclose(b);
        }
        return 0;
    }
    do {
        x = fgetc(a);
        y = fgetc(b);
        if (x != y) {
            equal = 0;
            break;
        }
    } while (x != EOF);
    if (ferror(a) || ferror(b)) {
        equal = 0;
    }
    fclose(a);
    fclose(b);
    return equal;
}
static int copy_file(
    const char *source,
    const char *destination
)
{
    FILE *input = fopen(source, "rb");
    FILE *output;
    int character;
    int success = 1;
    if (input == NULL) {
        return 0;
    }
    output = fopen(destination, "wb");
    if (output == NULL) {
        fclose(input);
        return 0;
    }
    while ((character = fgetc(input)) != EOF) {
        if (fputc(character, output) == EOF) {
            success = 0;
            break;
        }
    }
    if (ferror(input)) {
        success = 0;
    }
    if (fclose(input) != 0) {
        success = 0;
    }
    if (fclose(output) != 0) {
        success = 0;
    }
    return success;
}
static PsHistoryEntry example(void)
{
    PsHistoryEntry entry = {0};
    strcpy(
        entry.timestamp,
        "2026-11-28 10:30:00"
    );
    strcpy(entry.player, "João");
    strcpy(entry.winner, "João");
    strcpy(entry.secret, "maçã");
    entry.mode = PS_HISTORY_SOLO;
    entry.category = PS_CATEGORY_FOOD;
    entry.difficulty = PS_UI_EASY;
    entry.result = PS_GAME_WON;
    entry.errors = 1;
    entry.attempts = 2;
    entry.word_attempts = 1;
    entry.hints = 1;
    entry.points = 10;
    return entry;
}
static int same_entry(
    const PsHistoryEntry *a,
    const PsHistoryEntry *b
)
{
    if (a == NULL || b == NULL) {
        return 0;
    }
    return
        strcmp(a->timestamp, b->timestamp) == 0 &&
        strcmp(a->player, b->player) == 0 &&
        strcmp(a->opponent, b->opponent) == 0 &&
        strcmp(a->winner, b->winner) == 0 &&
        strcmp(a->secret, b->secret) == 0 &&
        a->mode == b->mode &&
        a->category == b->category &&
        a->difficulty == b->difficulty &&
        a->result == b->result &&
        a->errors == b->errors &&
        a->attempts == b->attempts &&
        a->word_attempts == b->word_attempts &&
        a->hints == b->hints &&
        a->points == b->points;
}
int main(void)
{
    PsHistory history;
    PsHistory loaded;
    PsHistoryFilter filter;
    PsDisplay display;
    PsHistoryEntry solo;
    PsHistoryEntry duo;
    PsHistoryEntry training;
    PsHistoryEntry abandoned;
    size_t i;
    int growth_ok = 1;
    int entries_equal = 1;
    ps_history_init(&history);
    ps_history_init(&loaded);
    ps_history_filter_init(&filter);
    ps_display_init(&display);
    solo = example();
    check(
        ps_history_validate(&solo),
        "Validar partida individual"
    );
    check(
        ps_history_add(&history, &solo),
        "Adicionar partida individual"
    );
    duo = solo;
    duo.mode = PS_HISTORY_DUO;
    duo.category = PS_CATEGORY_ALL;
    duo.result = PS_GAME_LOST;
    duo.errors = 5;
    duo.attempts = 5;
    duo.word_attempts = 5;
    duo.hints = 0;
    strcpy(duo.player, "Rita");
    strcpy(duo.opponent, "Luís");
    strcpy(duo.winner, "Luís");
    strcpy(duo.secret, "mesa");
    check(
        ps_history_validate(&duo),
        "Validar partida dupla"
    );
    check(
        ps_history_add(&history, &duo),
        "Adicionar partida dupla"
    );
    training = solo;
    training.mode = PS_HISTORY_TRAINING;
    training.points = 0;
    training.errors = 8;
    training.attempts = 9;
    training.word_attempts = 9;
    training.hints = 0;
    strcpy(training.player, "Ana");
    strcpy(training.winner, "Ana");
    check(
        ps_history_validate(&training),
        "Validar partida de treino"
    );
    check(
        ps_history_add(&history, &training),
        "Adicionar partida de treino"
    );
    abandoned = solo;
    abandoned.result = PS_GAME_ABANDONED;
    abandoned.winner[0] = '\0';
    abandoned.errors = 0;
    abandoned.attempts = 0;
    abandoned.word_attempts = 0;
    abandoned.hints = 0;
    abandoned.points = 0;
    strcpy(abandoned.player, "Carlos");
    check(
        ps_history_validate(&abandoned),
        "Validar partida abandonada"
    );
    check(
        ps_history_add(&history, &abandoned),
        "Adicionar partida abandonada"
    );
    for (i = 0; i < 24; ++i) {
        if (!ps_history_add(&history, &solo)) {
            growth_ok = 0;
            break;
        }
    }
    check(
        growth_ok,
        "Preparar historico com varias paginas"
    );
    check(
        ps_history_count(&history) == 28,
        "Historico com 28 partidas"
    );
    check(
        ps_history_save(&history, TEST_PATH) == PS_HISTORYFILE_OK,
        "Gravar historico permanente"
    );
    check(
        copy_file(TEST_PATH, COPY_PATH),
        "Criar copia de controlo"
    );
    check(
        same_file(TEST_PATH, COPY_PATH),
        "Confirmar copia identica"
    );
    check(
        ps_history_load(&loaded, TEST_PATH) == PS_HISTORYFILE_OK,
        "Carregar historico permanente"
    );
    check(
        ps_history_count(&loaded) == 28,
        "Preservar total de partidas"
    );
    for (i = 0; i < ps_history_count(&history); ++i) {
        if (!same_entry(
                ps_history_at(&history, i),
                ps_history_at(&loaded, i)
            )) {
            entries_equal = 0;
            break;
        }
    }
    check(
        entries_equal,
        "Preservar todos os campos de todas as partidas"
    );
    ps_history_free(&history);
    check(
        ps_history_count(&history) == 0,
        "Libertar historico original"
    );
    check(
        ps_history_count(&loaded) == 28,
        "Historico carregado independente do original"
    );
    check(
        ps_history_filter_count(
            &loaded, &filter
        ) == 28,
        "Pesquisar todos os registos carregados"
    );
    check(
        ps_historyview_pages(
            &loaded, &filter
        ) == 3,
        "Calcular tres paginas apos carregamento"
    );
    check(
        ps_history_filter_player(&filter, "JOÃO"),
        "Pesquisar nome Unicode em maiusculas"
    );
    check(
        ps_history_filter_count(
            &loaded, &filter
        ) == 25,
        "Encontrar 25 partidas de Joao"
    );
    check(
        ps_history_filter_player(&filter, "LUÍS"),
        "Pesquisar segundo participante"
    );
    check(
        ps_history_filter_count(
            &loaded, &filter
        ) == 1,
        "Encontrar partida dupla carregada"
    );
    check(
        ps_display_set_mode(
            &display, PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar apresentacao acessivel"
    );
    check(
        run_menu(&loaded, &display, "0\n"),
        "Abrir historico carregado"
    );
    check(
        contains("Foram encontradas 28 partidas."),
        "Anunciar total carregado"
    );
    check(
        contains("Página 1 de 3."),
        "Apresentar primeira pagina"
    );
    check(
        contains("Descrição acessível do histórico."),
        "Apresentar descricao acessivel"
    );
    check(
        run_menu(
            &loaded, &display,
            "10\n10\n10\n11\n0\n"
        ),
        "Navegar no historico carregado"
    );
    check(
        contains("Página 2 de 3."),
        "Apresentar segunda pagina"
    );
    check(
        contains("Página 3 de 3."),
        "Apresentar ultima pagina"
    );
    check(
        contains("Resultados 21 a 28 de 28."),
        "Apresentar oito registos finais"
    );
    check(
        contains("Não existe página seguinte."),
        "Respeitar limite da paginacao"
    );
    check(
        run_menu(
            &loaded, &display,
            "2\nLUÍS\n3\n2\n4\n2\n13\n12\n1\n0\n"
        ),
        "Combinar pesquisa modalidade resultado e detalhe"
    );
    check(
        contains("Foi encontrada 1 partida."),
        "Encontrar partida dupla especifica"
    );
    check(
        contains("Jogador que tentou descobrir: Rita."),
        "Preservar jogador que adivinha"
    );
    check(
        contains("Jogador que escolheu: Luís."),
        "Preservar jogador que escolhe"
    );
    check(
        contains("Resultado: Derrota."),
        "Preservar resultado da partida dupla"
    );
    check(
        contains("Vencedor: Luís."),
        "Preservar vencedor da partida dupla"
    );
    check(
        contains("Jogador que recebeu os pontos: Luís."),
        "Preservar destinatario dos pontos"
    );
    check(
        contains("Pontos atribuídos: 10."),
        "Preservar pontuacao competitiva"
    );
    check(
        ps_utf8_validate(buffer),
        "Preservar UTF-8 na consulta integrada"
    );
    printf("\n===== DEMONSTRACAO DA CONSULTA INTEGRADA =====\n");
    printf("%s\n", buffer);
    check(
        run_menu(
            &loaded, &display,
            "3\n3\n12\n1\n0\n"
        ),
        "Consultar exclusivamente treino"
    );
    check(
        contains("Jogador: Ana."),
        "Identificar jogador do treino"
    );
    check(
        contains("Erros cometidos: 8."),
        "Preservar erros ilimitados"
    );
    check(
        contains("O treino não atribui pontuação competitiva."),
        "Preservar regra do treino"
    );
    check(
        contains("Pontos atribuídos: 0."),
        "Treino sem pontos"
    );
    check(
        run_menu(
            &loaded, &display,
            "4\n3\n12\n1\n0\n"
        ),
        "Consultar partida abandonada"
    );
    check(
        contains("Jogador: Carlos."),
        "Identificar jogador que abandonou"
    );
    check(
        contains("Vencedor: Nenhum."),
        "Abandono sem vencedor"
    );
    check(
        contains("Resultado: Abandono."),
        "Preservar resultado de abandono"
    );
    check(
        run_menu(
            &loaded, &display,
            "2\nInexistente\n12\n7\n0\n"
        ),
        "Pesquisar sem resultados e limpar filtros"
    );
    check(
        contains("Não foram encontradas partidas"),
        "Informar ausencia de resultados"
    );
    check(
        contains("Não existem partidas para consultar."),
        "Impedir detalhe sem resultados"
    );
    check(
        contains("Todos os filtros foram limpos."),
        "Restaurar filtros"
    );
    check(
        run_menu(
            &loaded, &display,
            "9\n1\n0\n"
        ),
        "Consultar em modo visual"
    );
    check(
        display.mode == PS_DISPLAY_VISUAL,
        "Preservar modo visual"
    );
    check(
        contains("HISTÓRICO DAS PARTIDAS"),
        "Apresentar tabela visual"
    );
    check(
        run_menu(
            &loaded, &display,
            "9\n3\n0\n"
        ),
        "Consultar em modo combinado"
    );
    check(
        display.mode == PS_DISPLAY_COMBINED,
        "Preservar modo combinado"
    );
    check(
        contains("HISTÓRICO DAS PARTIDAS") &&
        contains("Descrição acessível do histórico."),
        "Apresentar tabela e descricao"
    );
    check(
        run_menu(
            &loaded, &display,
            "9\n2\n8\n12\n1\n0\n"
        ),
        "Alterar apresentacao ordem e consultar detalhe"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Restaurar modo acessivel"
    );
    check(
        contains("Ordem alterada: Mais antigas primeiro."),
        "Alterar ordem de consulta"
    );
    check(
        contains("Palavra secreta: maçã."),
        "Preservar palavra portuguesa"
    );
    check(
        run_menu(&loaded, &display, ""),
        "Sair em fim de entrada"
    );
    check(
        same_file(TEST_PATH, COPY_PATH),
        "Consultas nao alteram ficheiro permanente"
    );
    check(
        ps_history_count(&loaded) == 28,
        "Consultas preservam contagem"
    );
    check(
        same_entry(
            ps_history_at(&loaded, 0),
            &solo
        ),
        "Consultas preservam partida individual"
    );
    check(
        same_entry(
            ps_history_at(&loaded, 1),
            &duo
        ),
        "Consultas preservam partida dupla"
    );
    check(
        same_entry(
            ps_history_at(&loaded, 2),
            &training
        ),
        "Consultas preservam treino"
    );
    check(
        same_entry(
            ps_history_at(&loaded, 3),
            &abandoned
        ),
        "Consultas preservam abandono"
    );
    ps_history_free(&loaded);
    check(
        ps_history_load(&loaded, TEST_PATH) == PS_HISTORYFILE_OK,
        "Simular nova abertura da aplicacao"
    );
    check(
        ps_history_count(&loaded) == 28,
        "Preservar historico entre sessoes"
    );
    check(
        run_menu(
            &loaded, &display,
            "2\nLuís\n12\n1\n0\n"
        ),
        "Consultar novamente apos reinicio"
    );
    check(
        contains("Vencedor: Luís."),
        "Preservar vencedor entre sessoes"
    );
    check(
        same_file(TEST_PATH, COPY_PATH),
        "Preservar ficheiro apos segunda sessao"
    );
    ps_history_free(&loaded);
    check(
        loaded.entries == NULL &&
        loaded.count == 0 &&
        loaded.capacity == 0,
        "Libertar memoria final"
    );
    check(
        remove(TEST_PATH) == 0,
        "Remover historico temporario"
    );
    check(
        remove(COPY_PATH) == 0,
        "Remover copia temporaria"
    );
    printf("\n===== RESULTADOS HISTORY CONSULTATION =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}