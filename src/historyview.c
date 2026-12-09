#include "historyview.h"
#include "unicode.h"
#include <stdlib.h>
#include <string.h>
static int valid_display(
    const PsDisplay *display
)
{
    return display != NULL &&
           (ps_display_is_visual(display) ||
            ps_display_is_accessible(display));
}
static const char *difficulty_name(
    PsUiDifficulty difficulty
)
{
    switch (difficulty) {
        case PS_UI_EASY:
            return "Fácil";
        case PS_UI_MEDIUM:
            return "Médio";
        case PS_UI_HARD:
            return "Difícil";
        default:
            return "Desconhecida";
    }
}
static const char *category_name(
    const PsHistoryEntry *entry
)
{
    if (entry->mode == PS_HISTORY_DUO) {
        return "Não aplicável";
    }
    return ps_category_name(entry->category);
}
static void visual_field(
    FILE *output,
    const char *value,
    size_t width
)
{
    const char *cursor;
    const char *start;
    uint32_t character;
    size_t length;
    size_t limit;
    size_t written = 0;
    int abbreviated;
    length = ps_utf8_length(value);
    abbreviated = length > width && width >= 3;
    limit = abbreviated
        ? width - 3
        : width;
    cursor = value;
    while (*cursor && written < limit) {
        start = cursor;
        if (!ps_utf8_decode(
                &cursor,
                &character
            )) {
            break;
        }
        fwrite(
            start,
            1,
            (size_t)(cursor - start),
            output
        );
        written++;
    }
    if (abbreviated) {
        fputs("...", output);
        written += 3;
    }
    while (written < width) {
        fputc(' ', output);
        written++;
    }
}
static void visual_header(FILE *output)
{
    fprintf(
        output,
        "\n"
        "================ HISTÓRICO DAS PARTIDAS ================\n\n"
    );
    visual_field(output, "N.º", 7);
    fputs(" | ", output);
    visual_field(output, "Jogador", 24);
    fputs(" | ", output);
    visual_field(output, "Modalidade", 19);
    fputs(" | ", output);
    visual_field(output, "Resultado", 12);
    fputs(" | ", output);
    fprintf(output, "%12s\n", "Pontos");
    fprintf(
        output,
        "--------------------------------------------------------------------------------------\n"
    );
}
static void visual_row(
    FILE *output,
    const PsHistoryEntry *entry,
    size_t number
)
{
    fprintf(output, "%-7zu", number);
    fputs(" | ", output);
    visual_field(
        output,
        entry->player,
        24
    );
    fputs(" | ", output);
    visual_field(
        output,
        ps_history_mode_name(entry->mode),
        19
    );
    fputs(" | ", output);
    visual_field(
        output,
        ps_history_result_name(entry->result),
        12
    );
    fputs(" | ", output);
    fprintf(
        output,
        "%12lu\n",
        entry->points
    );
}
size_t ps_historyview_pages(
    const PsHistory *history,
    const PsHistoryFilter *filter
)
{
    size_t count;
    if (history == NULL ||
        !ps_history_filter_valid(filter)) {
        return 0;
    }
    count = ps_history_filter_count(
        history,
        filter
    );
    return count / PS_HISTORYVIEW_PAGE_SIZE +
           (count % PS_HISTORYVIEW_PAGE_SIZE != 0);
}
void ps_historyview_detail(
    FILE *output,
    const PsHistoryEntry *entry,
    size_t number
)
{
    if (output == NULL) {
        return;
    }
    if (!ps_history_validate(entry) ||
        number == 0) {
        fprintf(
            output,
            "Registo de histórico inválido.\n"
        );
        return;
    }
    fprintf(
        output,
        "\nPartida %zu.\n",
        number
    );
    fprintf(
        output,
        "Data: %s.\n",
        entry->timestamp
    );
    fprintf(
        output,
        "Modalidade: %s.\n",
        ps_history_mode_name(entry->mode)
    );
    if (entry->mode == PS_HISTORY_DUO) {
        fprintf(
            output,
            "Jogador que tentou descobrir: %s.\n",
            entry->player
        );
        fprintf(
            output,
            "Jogador que escolheu: %s.\n",
            entry->opponent
        );
    } else {
        fprintf(
            output,
            "Jogador: %s.\n",
            entry->player
        );
    }
    fprintf(
        output,
        "Categoria: %s.\n",
        category_name(entry)
    );
    fprintf(
        output,
        "Dificuldade: %s.\n",
        difficulty_name(entry->difficulty)
    );
    fprintf(
        output,
        "Palavra secreta: %s.\n",
        entry->secret
    );
    fprintf(
        output,
        "Resultado: %s.\n",
        ps_history_result_name(entry->result)
    );
    if (entry->mode == PS_HISTORY_DUO) {
        fprintf(
            output,
            "O resultado refere-se ao jogador que tentou descobrir a palavra.\n"
        );
    }
    fprintf(
        output,
        "Vencedor: %s.\n",
        entry->winner[0] != '\0'
            ? entry->winner
            : "Nenhum"
    );
    fprintf(
        output,
        "Erros cometidos: %u.\n",
        entry->errors
    );
    fprintf(
        output,
        "Tentativas realizadas: %u.\n",
        entry->attempts
    );
    fprintf(
        output,
        "Tentativas de palavra completa: %u.\n",
        entry->word_attempts
    );
    fprintf(
        output,
        "Pistas utilizadas: %u.\n",
        entry->hints
    );
    fprintf(
        output,
        "Pontos atribuídos: %lu.\n",
        entry->points
    );
    if (entry->mode == PS_HISTORY_TRAINING) {
        fprintf(
            output,
            "O treino não atribui pontuação competitiva.\n"
        );
    }
    if (entry->points > 0 &&
        entry->winner[0] != '\0') {
        fprintf(
            output,
            "Jogador que recebeu os pontos: %s.\n",
            entry->winner
        );
    }
    fprintf(
        output,
        "Fim da partida %zu.\n",
        number
    );
}
int ps_historyview_page(
    FILE *output,
    const PsHistory *history,
    const PsHistoryFilter *filter,
    const PsDisplay *display,
    size_t page
)
{
    size_t count;
    size_t pages;
    size_t first;
    size_t last;
    size_t i;
    size_t *indices;
    if (output == NULL) {
        return 0;
    }
    if (history == NULL ||
        !ps_history_filter_valid(filter) ||
        !valid_display(display) ||
        page == 0) {
        fprintf(
            output,
            "Consulta de histórico inválida.\n"
        );
        return 0;
    }
    count = ps_history_filter_count(
        history,
        filter
    );
    if (count == 0) {
        fprintf(
            output,
            "\nHistórico das partidas.\n"
        );
        if (ps_history_count(history) == 0) {
            fprintf(
                output,
                "Ainda não existem partidas registadas.\n"
            );
        } else {
            fprintf(
                output,
                "Não foram encontradas partidas para os filtros selecionados.\n"
            );
        }
        fprintf(
            output,
            "Fim da consulta.\n"
        );
        return page == 1;
    }
    pages = count / PS_HISTORYVIEW_PAGE_SIZE +
            (count % PS_HISTORYVIEW_PAGE_SIZE != 0);
    if (page > pages) {
        fprintf(
            output,
            "Página inexistente.\n"
        );
        return 0;
    }
    if (count > (size_t)-1 / sizeof(*indices)) {
        fprintf(
            output,
            "Número de resultados demasiado elevado.\n"
        );
        return 0;
    }
    indices = malloc(
        count * sizeof(*indices)
    );
    if (indices == NULL) {
        fprintf(
            output,
            "Não foi possível preparar a consulta do histórico.\n"
        );
        return 0;
    }
    if (ps_history_filter_collect(
            history,
            filter,
            indices,
            count
        ) != count) {
        free(indices);
        fprintf(
            output,
            "Não foi possível recolher os resultados.\n"
        );
        return 0;
    }
    first = (page - 1) *
            PS_HISTORYVIEW_PAGE_SIZE;
    last = first + PS_HISTORYVIEW_PAGE_SIZE;
    if (last > count) {
        last = count;
    }
    fprintf(
        output,
        "\nHistórico das partidas.\n"
    );
    if (count == 1) {
        fprintf(
            output,
            "Foi encontrada 1 partida.\n"
        );
    } else {
        fprintf(
            output,
            "Foram encontradas %zu partidas.\n",
            count
        );
    }
    fprintf(
        output,
        "Página %zu de %zu.\n",
        page,
        pages
    );
    fprintf(
        output,
        "Resultados %zu a %zu de %zu.\n",
        first + 1,
        last,
        count
    );
    if (ps_display_is_visual(display)) {
        visual_header(output);
        for (i = first; i < last; ++i) {
            visual_row(
                output,
                ps_history_at(
                    history,
                    indices[i]
                ),
                i + 1
            );
        }
        fprintf(
            output,
            "--------------------------------------------------------------------------------------\n"
        );
        fprintf(
            output,
            "Na modalidade dupla, o resultado refere-se ao jogador que tentou descobrir.\n"
        );
        fprintf(
            output,
            "Os pontos apresentados correspondem ao vencedor da partida.\n"
        );
    }
    if (ps_display_is_accessible(display)) {
        fprintf(
            output,
            "\nDescrição acessível do histórico.\n"
        );
        for (i = first; i < last; ++i) {
            ps_historyview_detail(
                output,
                ps_history_at(
                    history,
                    indices[i]
                ),
                i + 1
            );
        }
    }
    if (page > 1) {
        fprintf(
            output,
            "Existe uma página anterior.\n"
        );
    }
    if (page < pages) {
        fprintf(
            output,
            "Existe uma página seguinte.\n"
        );
    }
    fprintf(
        output,
        "Fim da página %zu.\n",
        page
    );
    free(indices);
    return fflush(output) == 0 &&
           !ferror(output);
}