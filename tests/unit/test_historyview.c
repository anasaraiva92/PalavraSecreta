#include "historyview.h"
#include "unicode.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed = 0;
static unsigned int failed = 0;
static char buffer[65536];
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
static int contains(const char *text)
{
    return strstr(buffer, text) != NULL;
}
static size_t occurrences(
    const char *text
)
{
    const char *cursor = buffer;
    size_t count = 0;
    size_t length = strlen(text);
    if (length == 0) {
        return 0;
    }
    while ((cursor = strstr(
                cursor,
                text
            )) != NULL) {
        count++;
        cursor += length;
    }
    return count;
}
static int capture(FILE *file)
{
    size_t length;
    if (fflush(file) != 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    length = fread(
        buffer,
        1,
        sizeof(buffer) - 1,
        file
    );
    buffer[length] = '\0';
    if (ferror(file) || !feof(file)) {
        fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}
static int render_page(
    const PsHistory *history,
    const PsHistoryFilter *filter,
    const PsDisplay *display,
    size_t page,
    int expected
)
{
    FILE *file;
    int result;
    buffer[0] = '\0';
    file = tmpfile();
    if (file == NULL) {
        return 0;
    }
    result = ps_historyview_page(
        file,
        history,
        filter,
        display,
        page
    );
    return capture(file) &&
           result == expected;
}
static int render_detail(
    const PsHistoryEntry *entry,
    size_t number
)
{
    FILE *file;
    buffer[0] = '\0';
    file = tmpfile();
    if (file == NULL) {
        return 0;
    }
    ps_historyview_detail(
        file,
        entry,
        number
    );
    return capture(file);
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
int main(void)
{
    PsHistory history;
    PsHistory empty;
    PsHistoryFilter filter;
    PsDisplay display;
    PsDisplay invalid_display;
    PsHistoryEntry original;
    PsHistoryEntry duo;
    PsHistoryEntry training;
    PsHistoryEntry abandoned;
    PsHistoryEntry long_entry;
    PsHistoryEntry altered;
    size_t i;
    int growth_ok = 1;
    ps_history_init(&history);
    ps_history_init(&empty);
    ps_history_filter_init(&filter);
    ps_display_init(&display);
    check(
        ps_historyview_pages(
            &empty, &filter
        ) == 0,
        "Historico vazio sem paginas"
    );
    check(
        ps_historyview_pages(
            NULL, &filter
        ) == 0,
        "Historico nulo sem paginas"
    );
    check(
        ps_historyview_pages(
            &history, NULL
        ) == 0,
        "Filtro nulo sem paginas"
    );
    check(
        render_page(
            &empty, &filter,
            &display, 1, 1
        ),
        "Apresentar historico vazio"
    );
    check(
        contains(
            "Ainda não existem partidas registadas."
        ),
        "Mensagem de historico vazio"
    );
    check(
        contains("Fim da consulta."),
        "Fim da consulta vazia"
    );
    original = example();
    check(
        ps_history_add(
            &history, &original
        ),
        "Adicionar partida individual"
    );
    duo = original;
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
        ps_history_add(&history, &duo),
        "Adicionar partida dupla"
    );
    training = original;
    training.mode = PS_HISTORY_TRAINING;
    training.points = 0;
    training.errors = 8;
    training.attempts = 9;
    training.word_attempts = 9;
    training.hints = 0;
    strcpy(training.player, "Ana");
    strcpy(training.winner, "Ana");
    check(
        ps_history_add(
            &history, &training
        ),
        "Adicionar treino"
    );
    abandoned = original;
    abandoned.result = PS_GAME_ABANDONED;
    abandoned.winner[0] = '\0';
    abandoned.errors = 0;
    abandoned.attempts = 0;
    abandoned.word_attempts = 0;
    abandoned.hints = 0;
    abandoned.points = 0;
    check(
        ps_history_add(
            &history, &abandoned
        ),
        "Adicionar abandono"
    );
    check(
        ps_historyview_pages(
            &history, &filter
        ) == 1,
        "Quatro partidas numa pagina"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );
    check(
        render_page(
            &history, &filter,
            &display, 1, 1
        ),
        "Apresentar tabela visual"
    );
    check(
        contains(
            "HISTÓRICO DAS PARTIDAS"
        ),
        "Titulo visual"
    );
    check(
        contains("Jogador") &&
        contains("Modalidade") &&
        contains("Resultado") &&
        contains("Pontos"),
        "Colunas da tabela"
    );
    check(
        contains("João") &&
        contains("Rita") &&
        contains("Ana"),
        "Nomes na tabela"
    );
    check(
        contains("Vitória") &&
        contains("Derrota") &&
        contains("Abandono"),
        "Resultados na tabela"
    );
    check(
        !contains(
            "Descrição acessível do histórico."
        ),
        "Modo visual sem descricao extensa"
    );
    check(
        contains("Página 1 de 1."),
        "Numeracao da pagina visual"
    );
    check(
        contains(
            "Os pontos apresentados correspondem ao vencedor"
        ),
        "Explicar pontos da modalidade dupla"
    );
    check(
        ps_utf8_validate(buffer),
        "Tabela com UTF-8 valido"
    );
    printf("\n===== DEMONSTRACAO VISUAL =====\n");
    printf("%s\n", buffer);
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel"
    );
    check(
        render_page(
            &history, &filter,
            &display, 1, 1
        ),
        "Apresentar descricao acessivel"
    );
    check(
        contains(
            "Descrição acessível do histórico."
        ),
        "Titulo acessivel"
    );
    check(
        !contains(
            "================ HISTÓRICO"
        ),
        "Modo acessivel sem tabela"
    );
    check(
        contains(
            "Foram encontradas 4 partidas."
        ),
        "Quantidade de resultados anunciada"
    );
    check(
        contains(
            "Data: 2026-11-28 10:30:00."
        ),
        "Data anunciada"
    );
    check(
        contains("Modalidade: Individual."),
        "Modalidade individual anunciada"
    );
    check(
        contains("Jogador: João."),
        "Nome individual anunciado"
    );
    check(
        contains("Palavra secreta: maçã."),
        "Palavra acentuada anunciada"
    );
    check(
        contains("Dificuldade: Fácil."),
        "Dificuldade anunciada"
    );
    check(
        contains("Erros cometidos: 1."),
        "Erros anunciados"
    );
    check(
        contains("Tentativas realizadas: 2."),
        "Tentativas anunciadas"
    );
    check(
        contains(
            "Tentativas de palavra completa: 1."
        ),
        "Tentativas completas anunciadas"
    );
    check(
        contains("Pistas utilizadas: 1."),
        "Pistas anunciadas"
    );
    check(
        contains("Pontos atribuídos: 10."),
        "Pontos anunciados"
    );
    check(
        contains(
            "Jogador que tentou descobrir: Rita."
        ),
        "Identificar jogador que adivinha"
    );
    check(
        contains(
            "Jogador que escolheu: Luís."
        ),
        "Identificar jogador que escolhe"
    );
    check(
        contains("Vencedor: Luís."),
        "Identificar vencedor duplo"
    );
    check(
        contains(
            "Jogador que recebeu os pontos: Luís."
        ),
        "Identificar destinatario dos pontos"
    );
    check(
        contains("Categoria: Não aplicável."),
        "Categoria dupla nao aplicavel"
    );
    check(
        contains(
            "O resultado refere-se ao jogador que tentou descobrir"
        ),
        "Explicar resultado duplo"
    );
    check(
        contains("Vencedor: Nenhum."),
        "Abandono sem vencedor"
    );
    check(
        contains(
            "O treino não atribui pontuação competitiva."
        ),
        "Explicar treino sem pontos"
    );
    check(
        contains("Erros cometidos: 8."),
        "Preservar erros ilimitados do treino"
    );
    check(
        occurrences("Fim da partida ") == 4,
        "Separar quatro partidas"
    );
    check(
        ps_utf8_validate(buffer),
        "Descricao com UTF-8 valido"
    );
    printf("\n===== DEMONSTRACAO ACESSIVEL =====\n");
    printf("%s\n", buffer);
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );
    check(
        render_page(
            &history, &filter,
            &display, 1, 1
        ),
        "Apresentar modo combinado"
    );
    check(
        contains(
            "================ HISTÓRICO"
        ) &&
        contains(
            "Descrição acessível do histórico."
        ),
        "Tabela e descricao combinadas"
    );
    check(
        ps_history_filter_player(
            &filter, "LUÍS"
        ),
        "Pesquisar participante em maiusculas"
    );
    check(
        render_page(
            &history, &filter,
            &display, 1, 1
        ),
        "Apresentar resultado filtrado"
    );
    check(
        contains(
            "Foi encontrada 1 partida."
        ),
        "Mensagem singular"
    );
    check(
        contains("Vencedor: Luís."),
        "Preservar vencedor filtrado"
    );
    check(
        !contains("Jogador: Ana."),
        "Excluir partidas sem correspondencia"
    );
    check(
        ps_history_filter_player(
            &filter, "Carlos"
        ),
        "Preparar pesquisa sem resultados"
    );
    check(
        render_page(
            &history, &filter,
            &display, 1, 1
        ),
        "Apresentar pesquisa sem resultados"
    );
    check(
        contains(
            "Não foram encontradas partidas"
        ),
        "Mensagem de pesquisa vazia"
    );
    ps_history_filter_init(&filter);
    long_entry = original;
    strcpy(
        long_entry.player,
        "João António Manuel Rodrigues da Silva"
    );
    strcpy(
        long_entry.winner,
        long_entry.player
    );
    check(
        ps_history_add(
            &history, &long_entry
        ),
        "Adicionar nome longo"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Regressar ao modo visual"
    );
    check(
        render_page(
            &history, &filter,
            &display, 1, 1
        ),
        "Apresentar nome longo visualmente"
    );
    check(
        contains("..."),
        "Abreviar nome longo na tabela"
    );
    check(
        ps_utf8_validate(buffer),
        "Abreviacao preserva UTF-8"
    );
    check(
        !contains(long_entry.player),
        "Nome completo reservado ao detalhe"
    );
    check(
        render_detail(
            &long_entry, 1
        ),
        "Consultar detalhe de nome longo"
    );
    check(
        contains(long_entry.player),
        "Preservar nome completo no detalhe"
    );
    check(
        render_detail(&duo, 2),
        "Consultar detalhe duplo"
    );
    check(
        contains("Partida 2.") &&
        contains("Vencedor: Luís."),
        "Detalhe duplo correto"
    );
    check(
        render_detail(NULL, 1),
        "Tratar detalhe nulo"
    );
    check(
        contains(
            "Registo de histórico inválido."
        ),
        "Mensagem de registo nulo"
    );
    altered = original;
    altered.points = 999;
    check(
        render_detail(&altered, 1),
        "Tratar registo invalido"
    );
    check(
        contains(
            "Registo de histórico inválido."
        ),
        "Rejeitar detalhe invalido"
    );
    check(
        render_detail(&original, 0),
        "Tratar numero de partida zero"
    );
    check(
        contains(
            "Registo de histórico inválido."
        ),
        "Rejeitar numero de partida zero"
    );
    for (i = 0; i < 18; ++i) {
        if (!ps_history_add(
                &history, &original
            )) {
            growth_ok = 0;
            break;
        }
    }
    check(
        growth_ok,
        "Preparar historico paginado"
    );
    check(
        ps_history_count(&history) == 23,
        "Historico com 23 partidas"
    );
    check(
        ps_historyview_pages(
            &history, &filter
        ) == 3,
        "Calcular tres paginas"
    );
    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar paginacao acessivel"
    );
    check(
        render_page(
            &history, &filter,
            &display, 1, 1
        ),
        "Apresentar primeira pagina"
    );
    check(
        contains("Página 1 de 3."),
        "Numeracao da primeira pagina"
    );
    check(
        contains(
            "Resultados 1 a 10 de 23."
        ),
        "Intervalo da primeira pagina"
    );
    check(
        occurrences("Fim da partida ") == 10,
        "Limitar primeira pagina a dez partidas"
    );
    check(
        contains(
            "Existe uma página seguinte."
        ),
        "Anunciar pagina seguinte"
    );
    check(
        !contains(
            "Existe uma página anterior."
        ),
        "Primeira pagina sem anterior"
    );
    check(
        render_page(
            &history, &filter,
            &display, 2, 1
        ),
        "Apresentar segunda pagina"
    );
    check(
        contains(
            "Resultados 11 a 20 de 23."
        ),
        "Intervalo da segunda pagina"
    );
    check(
        occurrences("Fim da partida ") == 10,
        "Segunda pagina com dez partidas"
    );
    check(
        contains(
            "Existe uma página anterior."
        ) &&
        contains(
            "Existe uma página seguinte."
        ),
        "Segunda pagina com anterior e seguinte"
    );
    check(
        render_page(
            &history, &filter,
            &display, 3, 1
        ),
        "Apresentar ultima pagina"
    );
    check(
        contains(
            "Resultados 21 a 23 de 23."
        ),
        "Intervalo da ultima pagina"
    );
    check(
        occurrences("Fim da partida ") == 3,
        "Ultima pagina com tres partidas"
    );
    check(
        !contains(
            "Existe uma página seguinte."
        ),
        "Ultima pagina sem seguinte"
    );
    check(
        contains("Fim da página 3."),
        "Fim da ultima pagina"
    );
    printf("\n===== DEMONSTRACAO DA PAGINACAO =====\n");
    printf("%s\n", buffer);
    check(
        render_page(
            &history, &filter,
            &display, 4, 0
        ),
        "Rejeitar pagina inexistente"
    );
    check(
        contains("Página inexistente."),
        "Mensagem de pagina inexistente"
    );
    check(
        render_page(
            &history, &filter,
            &display, 0, 0
        ),
        "Rejeitar pagina zero"
    );
    check(
        render_page(
            NULL, &filter,
            &display, 1, 0
        ),
        "Rejeitar historico nulo"
    );
    check(
        render_page(
            &history, NULL,
            &display, 1, 0
        ),
        "Rejeitar filtro nulo"
    );
    check(
        render_page(
            &history, &filter,
            NULL, 1, 0
        ),
        "Rejeitar apresentacao nula"
    );
    invalid_display.mode = (PsDisplayMode)99;
    check(
        render_page(
            &history, &filter,
            &invalid_display, 1, 0
        ),
        "Rejeitar modo de apresentacao invalido"
    );
    check(
        ps_historyview_page(
            NULL, &history,
            &filter, &display, 1
        ) == 0,
        "Rejeitar destino nulo"
    );
    filter.newest_first = 0;
    check(
        render_page(
            &history, &filter,
            &display, 1, 1
        ),
        "Apresentar ordem de insercao"
    );
    check(
        contains("Partida 1.\n") &&
        contains("Jogador: João."),
        "Preservar numeracao dos resultados"
    );
    check(
        ps_history_count(&history) == 23,
        "Consulta preserva contagem original"
    );
    check(
        strcmp(
            history.entries[0].player,
            "João"
        ) == 0,
        "Consulta preserva primeiro jogador"
    );
    check(
        strcmp(
            history.entries[4].player,
            long_entry.player
        ) == 0,
        "Consulta preserva nome longo original"
    );
    ps_history_free(&history);
    ps_history_free(&empty);
    check(
        history.entries == NULL &&
        empty.entries == NULL,
        "Libertar memoria"
    );
    printf(
        "\n===== RESULTADOS HISTORYVIEW =====\n"
    );
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}