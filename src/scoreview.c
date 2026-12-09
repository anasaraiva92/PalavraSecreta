#include "scoreview.h"
#include "ui.h"
#include "unicode.h"

#include <string.h>

#define PS_SCOREVIEW_NAME_WIDTH 24

static const char *points_label(unsigned long points)
{
    return points == 1 ? "ponto" : "pontos";
}

static const char *wins_label(unsigned long wins)
{
    return wins == 1 ? "vitória" : "vitórias";
}

static int valid_scores(const PsScores *scores)
{
    return scores &&
        scores->count <= PS_SCORE_MAX_PLAYERS;
}

static int valid_display(const PsDisplay *display)
{
    return display &&
        (
            ps_display_is_visual(display) ||
            ps_display_is_accessible(display)
        );
}

static void show_count(
    FILE *output,
    size_t count
)
{
    if (count == 1) {
        fprintf(
            output,
            "Existe 1 jogador registado.\n"
        );
    } else {
        fprintf(
            output,
            "Existem %zu jogadores registados.\n",
            count
        );
    }
}

static void show_name(
    FILE *output,
    const char *name
)
{
    const char *cursor = name;
    size_t length = ps_utf8_length(name);
    size_t written = 0;
    size_t limit = PS_SCOREVIEW_NAME_WIDTH;

    if (length > limit) {
        limit -= 3;
    }

    while (*cursor && written < limit) {
        const char *start = cursor;
        uint32_t character;

        if (!ps_utf8_decode(&cursor, &character)) {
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

    if (length > PS_SCOREVIEW_NAME_WIDTH) {
        fputs("...", output);
        written += 3;
    }

    while (written < PS_SCOREVIEW_NAME_WIDTH) {
        fputc(' ', output);
        written++;
    }
}

static void show_visual(
    FILE *output,
    const PsScoreEntry *top,
    size_t count
)
{
    size_t i;

    fprintf(
        output,
        "\n========== CLASSIFICAÇÃO GERAL ==========\n\n"
    );

    fprintf(
        output,
        "%-5s %-24s %12s %12s\n",
        "Pos.",
        "Jogador",
        "Pontos",
        "Vitórias"
    );

    fprintf(
        output,
        "--------------------------------------------------------\n"
    );

    for (i = 0; i < count; ++i) {
        fprintf(output, "%-5zu ", i + 1);

        show_name(output, top[i].name);

        fprintf(
            output,
            " %12lu %12lu\n",
            top[i].points,
            top[i].wins
        );
    }

    fprintf(
        output,
        "--------------------------------------------------------\n"
    );
}

static void show_accessible(
    FILE *output,
    const PsScoreEntry *top,
    size_t count
)
{
    size_t i;

    fprintf(
        output,
        "\nDescrição acessível da classificação.\n"
    );

    for (i = 0; i < count; ++i) {
        fprintf(
            output,
            "\nPosição %zu.\n",
            i + 1
        );

        fprintf(
            output,
            "Jogador: %s.\n",
            top[i].name
        );

        fprintf(
            output,
            "Pontuação: %lu %s.\n",
            top[i].points,
            points_label(top[i].points)
        );

        fprintf(
            output,
            "Vitórias: %lu %s.\n",
            top[i].wins,
            wins_label(top[i].wins)
        );
    }
}

void ps_scoreview_show(
    FILE *output,
    const PsScores *scores,
    const PsDisplay *display
)
{
    PsScoreEntry top[PS_SCORE_TOP_LIMIT];
    size_t count;

    if (!output ||
        !valid_scores(scores) ||
        !valid_display(display)) {
        return;
    }

    fprintf(output, "\nClassificação geral.\n");

    show_count(output, scores->count);

    if (scores->count == 0) {
        fprintf(
            output,
            "Ainda não existem jogadores registados.\n"
        );

        fprintf(
            output,
            "Fim da classificação.\n"
        );

        fflush(output);
        return;
    }

    count = ps_scores_top(
        scores,
        top,
        PS_SCORE_TOP_LIMIT
    );

    if (scores->count > PS_SCORE_TOP_LIMIT) {
        fprintf(
            output,
            "São apresentados os dez melhores jogadores.\n"
        );
    }

    if (ps_display_is_visual(display)) {
        show_visual(output, top, count);
    }

    if (ps_display_is_accessible(display)) {
        show_accessible(output, top, count);
    }

    fprintf(output, "\nFim da classificação.\n");

    fflush(output);
}

int ps_scoreview_player(
    FILE *output,
    const PsScores *scores,
    const char *name
)
{
    const PsScoreEntry *entry;

    if (!output ||
        !valid_scores(scores) ||
        !name) {
        return 0;
    }

    fprintf(
        output,
        "\nConsulta individual de pontuação.\n"
    );

    entry = ps_scores_find(scores, name);

    if (!entry) {
        fprintf(
            output,
            "Jogador não encontrado.\n"
        );

        fflush(output);
        return 0;
    }

    fprintf(
        output,
        "Jogador: %s.\n",
        entry->name
    );

    fprintf(
        output,
        "Pontuação: %lu %s.\n",
        entry->points,
        points_label(entry->points)
    );

    fprintf(
        output,
        "Vitórias: %lu %s.\n",
        entry->wins,
        wins_label(entry->wins)
    );

    fflush(output);

    return 1;
}

int ps_scoreview_menu(
    FILE *input,
    FILE *output,
    const PsScores *scores,
    PsDisplay *display
)
{
    int option;
    char name[PS_SCORE_NAME_CAPACITY];

    if (!input ||
        !output ||
        !valid_scores(scores) ||
        !valid_display(display)) {
        return 0;
    }

    for (;;) {
        fprintf(
            output,
            "\nMenu de pontuações.\n"
        );

        fprintf(
            output,
            "1. Consultar classificação geral\n"
        );

        fprintf(
            output,
            "2. Consultar pontuação individual\n"
        );

        fprintf(
            output,
            "3. Alterar modo de apresentação\n"
        );

        fprintf(
            output,
            "0. Voltar ao menu principal\n"
        );

        if (!ps_ui_read_option(
            input,
            output,
            0,
            3,
            &option
        )) {
            break;
        }

        if (option == 0) {
            break;
        }

        if (option == 1) {
            ps_scoreview_show(
                output,
                scores,
                display
            );
        } else if (option == 2) {
            if (!ps_ui_read_name(
                input,
                output,
                name,
                sizeof(name)
            )) {
                break;
            }

            ps_scoreview_player(
                output,
                scores,
                name
            );
        } else if (option == 3) {
            ps_display_configure(
                input,
                output,
                display
            );
        }
    }

    fprintf(
        output,
        "Regresso ao menu principal.\n"
    );

    fflush(output);

    return 1;
}