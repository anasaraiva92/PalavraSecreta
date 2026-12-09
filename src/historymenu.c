#include "historymenu.h"
#include "input.h"
#include "ui.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
static const char *difficulty_name(int difficulty)
{
    switch (difficulty) {
        case PS_UI_EASY:
            return "Fácil";
        case PS_UI_MEDIUM:
            return "Médio";
        case PS_UI_HARD:
            return "Difícil";
        default:
            return "Todas";
    }
}
void ps_historymenu_options(FILE *output)
{
    if (output == NULL) {
        return;
    }
    fputs(
        "\nMenu de consulta do histórico.\n"
        "1. Apresentar página atual\n"
        "2. Pesquisar por jogador\n"
        "3. Filtrar por modalidade\n"
        "4. Filtrar por resultado\n"
        "5. Filtrar por dificuldade\n"
        "6. Filtrar por categoria\n"
        "7. Limpar todos os filtros\n"
        "8. Alterar ordem de apresentação\n"
        "9. Alterar modo de apresentação\n"
        "10. Página seguinte\n"
        "11. Página anterior\n"
        "12. Consultar detalhes de uma partida\n"
        "13. Consultar filtros ativos\n"
        "0. Regressar ao menu principal\n",
        output
    );
    fflush(output);
}
void ps_historymenu_filters(
    FILE *output,
    const PsHistoryFilter *filter
)
{
    if (output == NULL) {
        return;
    }
    if (!ps_history_filter_valid(filter)) {
        fputs("Filtros inválidos.\n", output);
        return;
    }
    fputs("\nFiltros ativos.\n", output);
    fprintf(
        output,
        "Jogador: %s.\n",
        filter->player[0] != '\0'
            ? filter->player
            : "Todos"
    );
    fprintf(
        output,
        "Modalidade: %s.\n",
        filter->mode == PS_HISTORY_FILTER_ANY
            ? "Todas"
            : ps_history_mode_name(filter->mode)
    );
    fprintf(
        output,
        "Resultado: %s.\n",
        filter->result == PS_HISTORY_FILTER_ANY
            ? "Todos"
            : ps_history_result_name(filter->result)
    );
    fprintf(
        output,
        "Dificuldade: %s.\n",
        difficulty_name(filter->difficulty)
    );
    fprintf(
        output,
        "Categoria: %s.\n",
        filter->category == PS_HISTORY_FILTER_ANY
            ? "Todas"
            : ps_category_name(filter->category)
    );
    fprintf(
        output,
        "Ordem: %s.\n",
        filter->newest_first
            ? "Mais recentes primeiro"
            : "Mais antigas primeiro"
    );
    fflush(output);
}
static int read_player(
    FILE *input,
    FILE *output,
    PsHistoryFilter *filter
)
{
    char name[PS_HISTORY_NAME_CAPACITY];
    PsInputResult result;
    for (;;) {
        fputs(
            "Introduz o nome completo do jogador.\n"
            "Carrega em Enter sem escrever para limpar este filtro.\n",
            output
        );
        fflush(output);
        result = ps_read_line(
            input,
            name,
            sizeof(name)
        );
        if (result == PS_INPUT_EOF ||
            result == PS_INPUT_ERROR) {
            return 0;
        }
        if (result == PS_INPUT_OK &&
            ps_history_filter_player(filter, name)) {
            fputs(
                "Filtro de jogador atualizado.\n",
                output
            );
            return 1;
        }
        fputs(
            "Nome inválido. Tenta novamente.\n",
            output
        );
    }
}
static int read_mode(
    FILE *input,
    FILE *output,
    PsHistoryFilter *filter
)
{
    int option;
    fputs(
        "\nModalidades.\n"
        "0. Todas\n"
        "1. Individual\n"
        "2. Dois jogadores\n"
        "3. Treino\n"
        "4. Cancelar\n",
        output
    );
    if (!ps_ui_read_option(
            input, output, 0, 4, &option
        )) {
        return 0;
    }
    switch (option) {
        case 0:
            filter->mode = PS_HISTORY_FILTER_ANY;
            break;
        case 1:
            filter->mode = PS_HISTORY_SOLO;
            break;
        case 2:
            filter->mode = PS_HISTORY_DUO;
            break;
        case 3:
            filter->mode = PS_HISTORY_TRAINING;
            break;
        default:
            fputs("Filtro mantido.\n", output);
            return 2;
    }
    fputs("Filtro de modalidade atualizado.\n", output);
    return 1;
}
static int read_result(
    FILE *input,
    FILE *output,
    PsHistoryFilter *filter
)
{
    int option;
    fputs(
        "\nResultados.\n"
        "0. Todos\n"
        "1. Vitória\n"
        "2. Derrota\n"
        "3. Abandono\n"
        "4. Cancelar\n",
        output
    );
    if (!ps_ui_read_option(
            input, output, 0, 4, &option
        )) {
        return 0;
    }
    switch (option) {
        case 0:
            filter->result = PS_HISTORY_FILTER_ANY;
            break;
        case 1:
            filter->result = PS_GAME_WON;
            break;
        case 2:
            filter->result = PS_GAME_LOST;
            break;
        case 3:
            filter->result = PS_GAME_ABANDONED;
            break;
        default:
            fputs("Filtro mantido.\n", output);
            return 2;
    }
    fputs("Filtro de resultado atualizado.\n", output);
    return 1;
}
static int read_difficulty(
    FILE *input,
    FILE *output,
    PsHistoryFilter *filter
)
{
    int option;
    fputs(
        "\nDificuldades.\n"
        "0. Todas\n"
        "1. Fácil\n"
        "2. Médio\n"
        "3. Difícil\n"
        "4. Cancelar\n",
        output
    );
    if (!ps_ui_read_option(
            input, output, 0, 4, &option
        )) {
        return 0;
    }
    if (option == 4) {
        fputs("Filtro mantido.\n", output);
        return 2;
    }
    filter->difficulty = option == 0
        ? PS_HISTORY_FILTER_ANY
        : option;
    fputs(
        "Filtro de dificuldade atualizado.\n",
        output
    );
    return 1;
}
static int read_category(
    FILE *input,
    FILE *output,
    PsHistoryFilter *filter
)
{
    int option;
    int category;
    fputs(
        "\nCategorias.\n"
        "0. Todas, sem filtro de categoria\n",
        output
    );
    for (category = 1;
         category < PS_CATEGORY_COUNT;
         ++category) {
        fprintf(
            output,
            "%d. %s\n",
            category,
            ps_category_name((PsCategory)category)
        );
    }
    fprintf(
        output,
        "%d. Partidas sem categoria específica\n",
        PS_CATEGORY_COUNT
    );
    fprintf(
        output,
        "%d. Cancelar\n",
        PS_CATEGORY_COUNT + 1
    );
    if (!ps_ui_read_option(
            input,
            output,
            0,
            PS_CATEGORY_COUNT + 1,
            &option
        )) {
        return 0;
    }
    if (option == PS_CATEGORY_COUNT + 1) {
        fputs("Filtro mantido.\n", output);
        return 2;
    }
    if (option == 0) {
        filter->category = PS_HISTORY_FILTER_ANY;
    } else if (option == PS_CATEGORY_COUNT) {
        filter->category = PS_CATEGORY_ALL;
    } else {
        filter->category = option;
    }
    fputs("Filtro de categoria atualizado.\n", output);
    return 1;
}
static int read_detail(
    FILE *input,
    FILE *output,
    const PsHistory *history,
    const PsHistoryFilter *filter
)
{
    size_t count;
    size_t collected;
    size_t *indices;
    size_t index;
    const PsHistoryEntry *entry;
    int option;
    int maximum;
    count = ps_history_filter_count(history, filter);
    if (count == 0) {
        fputs(
            "Não existem partidas para consultar.\n",
            output
        );
        return 1;
    }
    maximum = count > (size_t)INT_MAX
        ? INT_MAX
        : (int)count;
    fprintf(
        output,
        "Introduz o número do resultado, entre 1 e %d.\n"
        "0. Cancelar\n",
        maximum
    );
    if (!ps_ui_read_option(
            input, output, 0, maximum, &option
        )) {
        return 0;
    }
    if (option == 0) {
        fputs("Consulta cancelada.\n", output);
        return 1;
    }
    if (count > (size_t)-1 / sizeof(*indices)) {
        fputs(
            "Número de resultados demasiado elevado.\n",
            output
        );
        return 1;
    }
    indices = malloc(count * sizeof(*indices));
    if (indices == NULL) {
        fputs(
            "Não foi possível reservar memória para a consulta.\n",
            output
        );
        return 1;
    }
    /*
     * Use the same filtered chronological order
     * as the history listing.
     */
    collected = ps_history_filter_collect(
        history,
        filter,
        indices,
        count
    );
    if (collected != count ||
        (size_t)option > collected) {
        free(indices);
        fputs(
            "Não foi possível preparar os resultados da consulta.\n",
            output
        );
        return 1;
    }
    index = indices[(size_t)option - 1];
    free(indices);
    entry = ps_history_at(history, index);
    if (entry == NULL) {
        fputs("Partida não encontrada.\n", output);
        return 1;
    }
    ps_historyview_detail(
        output,
        entry,
        (size_t)option
    );
    fflush(output);
    return 1;
}
int ps_historymenu_run(
    FILE *input,
    FILE *output,
    const PsHistory *history,
    PsDisplay *display
)
{
    PsHistoryFilter filter;
    size_t page = 1;
    size_t pages;
    int option;
    int changed;
    int running = 1;
    if (input == NULL ||
        output == NULL ||
        history == NULL ||
        display == NULL ||
        (!ps_display_is_visual(display) &&
         !ps_display_is_accessible(display))) {
        return 0;
    }
    ps_history_filter_init(&filter);
    fputs("\nConsulta do histórico.\n", output);
    if (!ps_historyview_page(
            output,
            history,
            &filter,
            display,
            page
        )) {
        return 0;
    }
    while (running) {
        changed = 2;
        ps_historymenu_options(output);
        if (!ps_ui_read_option(
                input, output, 0, 13, &option
            )) {
            break;
        }
        switch (option) {
            case 0:
                running = 0;
                break;
            case 1:
                if (!ps_historyview_page(
                        output, history,
                        &filter, display, page
                    )) {
                    return 0;
                }
                break;
            case 2:
                changed = read_player(
                    input, output, &filter
                );
                break;
            case 3:
                changed = read_mode(
                    input, output, &filter
                );
                break;
            case 4:
                changed = read_result(
                    input, output, &filter
                );
                break;
            case 5:
                changed = read_difficulty(
                    input, output, &filter
                );
                break;
            case 6:
                changed = read_category(
                    input, output, &filter
                );
                break;
            case 7:
                ps_history_filter_init(&filter);
                fputs(
                    "Todos os filtros foram limpos.\n",
                    output
                );
                changed = 1;
                break;
            case 8:
                filter.newest_first =
                    !filter.newest_first;
                fprintf(
                    output,
                    "Ordem alterada: %s.\n",
                    filter.newest_first
                        ? "Mais recentes primeiro"
                        : "Mais antigas primeiro"
                );
                changed = 1;
                break;
            case 9:
                ps_display_configure(input, output, display);
                if (!ps_historyview_page(
                        output, history,
                        &filter, display, page
                    )) {
                    return 0;
                }
                break;
            case 10:
                pages = ps_historyview_pages(
                    history, &filter
                );
                if (page < pages) {
                    page++;
                    if (!ps_historyview_page(
                            output, history,
                            &filter, display, page
                        )) {
                        return 0;
                    }
                } else {
                    fputs(
                        "Não existe página seguinte.\n",
                        output
                    );
                }
                break;
            case 11:
                if (page > 1) {
                    page--;
                    if (!ps_historyview_page(
                            output, history,
                            &filter, display, page
                        )) {
                        return 0;
                    }
                } else {
                    fputs(
                        "Não existe página anterior.\n",
                        output
                    );
                }
                break;
            case 12:
                if (!read_detail(
                        input, output,
                        history, &filter
                    )) {
                    running = 0;
                }
                break;
            case 13:
                ps_historymenu_filters(
                    output, &filter
                );
                break;
        }
        if (changed == 0) {
            running = 0;
        } else if (changed == 1) {
            page = 1;
            if (!ps_historyview_page(
                    output, history,
                    &filter, display, page
                )) {
                return 0;
            }
        }
    }
    fputs(
        "\nConsulta do histórico terminada.\n"
        "Regresso ao menu principal.\n",
        output
    );
    return fflush(output) == 0 &&
           !ferror(output) &&
           !ferror(input);
}