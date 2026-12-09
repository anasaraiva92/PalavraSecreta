#include "scoreview.h"
#include "unicode.h"

#include <stdio.h>
#include <string.h>

static unsigned int passed = 0;
static unsigned int failed = 0;

static PsScores scores;
static PsScores backup;
static PsDisplay display;

static char buffer[32768];

static void check(
    int condition,
    const char *description
)
{
    if (condition) {
        passed++;
        printf("PASS: %s\n", description);
    } else {
        failed++;
        printf("FAIL: %s\n", description);
    }
}

static int contains(const char *text)
{
    return strstr(buffer, text) != NULL;
}

static int capture(FILE *file)
{
    size_t count;
    int ok;

    buffer[0] = '\0';

    if (!file) {
        return 0;
    }

    if (fflush(file) != 0) {
        fclose(file);
        return 0;
    }

    rewind(file);

    count = fread(
        buffer,
        1,
        sizeof(buffer) - 1,
        file
    );

    buffer[count] = '\0';

    ok = !ferror(file) && feof(file);

    if (fclose(file) != 0) {
        ok = 0;
    }

    return ok;
}

static int render(
    const PsScores *table,
    const PsDisplay *mode
)
{
    FILE *file = tmpfile();

    buffer[0] = '\0';

    if (!file) {
        return 0;
    }

    ps_scoreview_show(file, table, mode);

    return capture(file);
}

static int player(
    const char *name,
    int *result
)
{
    FILE *file = tmpfile();

    buffer[0] = '\0';

    if (!file) {
        return 0;
    }

    *result = ps_scoreview_player(
        file,
        &scores,
        name
    );

    return capture(file);
}

static int run_menu(
    const char *commands,
    int *result
)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();

    buffer[0] = '\0';

    if (!input || !output) {
        if (input) {
            fclose(input);
        }

        if (output) {
            fclose(output);
        }

        return 0;
    }

    if (fputs(commands, input) < 0 ||
        fflush(input) != 0) {
        fclose(input);
        fclose(output);
        return 0;
    }

    rewind(input);

    *result = ps_scoreview_menu(
        input,
        output,
        &scores,
        &display
    );

    fclose(input);

    return capture(output);
}

int main(void)
{
    int result = 0;
    size_t i;

    ps_scores_init(&scores);
    ps_display_init(&display);

    check(
        display.mode == PS_DISPLAY_COMBINED,
        "Modo combinado por defeito"
    );

    check(
        render(&scores, &display),
        "Apresentar classificacao vazia"
    );

    check(
        contains("Existem 0 jogadores registados."),
        "Contagem de zero jogadores"
    );

    check(
        contains("Ainda não existem jogadores registados."),
        "Mensagem acessivel de tabela vazia"
    );

    check(
        contains("Fim da classificação."),
        "Identificar fim da classificacao vazia"
    );

    check(
        !contains("Posição 1."),
        "Nao apresentar jogadores inexistentes"
    );

    check(
        ps_scores_record_win(&scores, "Ana"),
        "Preparar primeiro jogador"
    );

    check(
        render(&scores, &display),
        "Apresentar um jogador"
    );

    check(
        contains("Existe 1 jogador registado."),
        "Concordancia singular de jogador"
    );

    check(
        contains("Vitórias: 1 vitória."),
        "Concordancia singular de vitoria"
    );

    check(
        ps_scores_record_win(&scores, "Ana") &&
        ps_scores_record_win(&scores, "Ana") &&
        ps_scores_record_win(&scores, "João") &&
        ps_scores_record_win(&scores, "João") &&
        ps_scores_record_win(&scores, "Rita"),
        "Preparar classificacao de tres jogadores"
    );

    backup = scores;

    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ),
        "Selecionar modo visual"
    );

    check(
        render(&scores, &display),
        "Apresentar modo visual"
    );

    check(
        contains("CLASSIFICAÇÃO GERAL"),
        "Titulo da tabela visual"
    );

    check(
        contains("Pos.") &&
        contains("Jogador") &&
        contains("Pontos") &&
        contains("Vitórias"),
        "Cabecalhos da tabela visual"
    );

    check(
        contains("Ana") &&
        contains("João") &&
        contains("Rita"),
        "Apresentar nomes no modo visual"
    );

    check(
        !contains("Descrição acessível"),
        "Nao duplicar descricao no modo visual"
    );

    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel"
    );

    check(
        render(&scores, &display),
        "Apresentar modo acessivel"
    );

    check(
        contains("Existem 3 jogadores registados."),
        "Concordancia plural de jogadores"
    );

    check(
        contains("Descrição acessível da classificação."),
        "Titulo da descricao acessivel"
    );

    check(
        contains("Posição 1.\nJogador: Ana."),
        "Identificar primeiro classificado"
    );

    check(
        contains("Posição 2.\nJogador: João."),
        "Identificar segundo classificado"
    );

    check(
        contains("Posição 3.\nJogador: Rita."),
        "Identificar terceiro classificado"
    );

    check(
        contains("Pontuação: 30 pontos."),
        "Apresentar pontuacao do vencedor"
    );

    check(
        contains("Vitórias: 3 vitórias."),
        "Concordancia plural de vitorias"
    );

    check(
        contains("Vitórias: 1 vitória."),
        "Concordancia singular preservada"
    );

    check(
        !contains("-----"),
        "Modo acessivel sem separadores graficos"
    );

    check(
        !contains("CLASSIFICAÇÃO GERAL"),
        "Modo acessivel sem tabela visual"
    );

    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_COMBINED
        ),
        "Selecionar modo combinado"
    );

    check(
        render(&scores, &display),
        "Apresentar modo combinado"
    );

    check(
        contains("CLASSIFICAÇÃO GERAL") &&
        contains("Descrição acessível"),
        "Apresentar tabela e descricao"
    );

    check(
        memcmp(
            &scores,
            &backup,
            sizeof(scores)
        ) == 0,
        "Apresentacao nao altera pontuacoes"
    );

    check(
        player("ANA", &result) &&
        result == 1,
        "Consultar jogador em maiusculas"
    );

    check(
        contains("Jogador: Ana."),
        "Preservar grafia original na consulta"
    );

    check(
        contains("Pontuação: 30 pontos."),
        "Consultar pontuacao individual"
    );

    check(
        player("JOÃO", &result) &&
        result == 1,
        "Consultar nome Unicode"
    );

    check(
        contains("Jogador: João."),
        "Apresentar nome Unicode"
    );

    check(
        player("Inexistente", &result) &&
        result == 0,
        "Consultar jogador inexistente"
    );

    check(
        contains("Jogador não encontrado."),
        "Mensagem de jogador inexistente"
    );

    check(
        player("", &result) &&
        result == 0,
        "Consultar nome vazio"
    );

    check(
        player(NULL, &result) &&
        result == 0,
        "Consultar nome nulo"
    );

    check(
        ps_scores_register(&scores, "Carlos"),
        "Registar jogador sem vitorias"
    );

    check(
        player("Carlos", &result) &&
        result == 1,
        "Consultar jogador sem vitorias"
    );

    check(
        contains("Pontuação: 0 pontos.") &&
        contains("Vitórias: 0 vitórias."),
        "Apresentar valores a zero"
    );

    check(
        render(NULL, &display) &&
        buffer[0] == '\0',
        "Tratar classificacao nula"
    );

    check(
        render(&scores, NULL) &&
        buffer[0] == '\0',
        "Tratar apresentacao nula"
    );

    {
        PsDisplay invalid;

        invalid.mode = (PsDisplayMode)99;

        check(
            render(&scores, &invalid) &&
            buffer[0] == '\0',
            "Tratar modo de apresentacao invalido"
        );
    }

    ps_scoreview_show(
        NULL,
        &scores,
        &display
    );

    check(
        ps_scoreview_player(
            NULL,
            &scores,
            "Ana"
        ) == 0,
        "Tratar destino nulo"
    );

    check(
        run_menu("0\n", &result) &&
        result == 1,
        "Sair do menu de pontuacoes"
    );

    check(
        contains("Regresso ao menu principal."),
        "Mensagem de regresso"
    );

    check(
        contains("1. Consultar classificação geral") &&
        contains("2. Consultar pontuação individual") &&
        contains("3. Alterar modo de apresentação"),
        "Opcoes do menu de pontuacoes"
    );

    check(
        run_menu("1\n0\n", &result) &&
        result == 1,
        "Consultar classificacao pelo menu"
    );

    check(
        contains("Classificação geral."),
        "Apresentar classificacao pelo menu"
    );

    check(
        run_menu("2\nAna\n0\n", &result) &&
        result == 1,
        "Consultar jogador pelo menu"
    );

    check(
        contains("Jogador: Ana.") &&
        contains("Pontuação: 30 pontos."),
        "Resultado da consulta pelo menu"
    );

    check(
        run_menu("3\n2\n1\n0\n", &result) &&
        result == 1,
        "Alterar modo dentro do menu"
    );

    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Preservar novo modo selecionado"
    );

    check(
        contains("Descrição acessível") &&
        !contains("CLASSIFICAÇÃO GERAL"),
        "Aplicar novo modo imediatamente"
    );

    check(
        run_menu("9\n0\n", &result) &&
        result == 1,
        "Recuperar de opcao invalida"
    );

    check(
        run_menu("", &result) &&
        result == 1,
        "Tratar fim de entrada"
    );

    check(
        run_menu("2\n", &result) &&
        result == 1,
        "Tratar fim de entrada na consulta"
    );

    check(
        ps_scoreview_menu(
            NULL,
            stdout,
            &scores,
            &display
        ) == 0,
        "Rejeitar entrada nula no menu"
    );

    check(
        ps_scoreview_menu(
            stdin,
            NULL,
            &scores,
            &display
        ) == 0,
        "Rejeitar destino nulo no menu"
    );

    ps_scores_init(&scores);

    {
        int ok = 1;
        char name[PS_SCORE_NAME_CAPACITY];

        for (i = 0; i < 12; ++i) {
            snprintf(
                name,
                sizeof(name),
                "Jogador %c",
                (int)('A' + i)
            );

            if (!ps_scores_record_win(
                &scores,
                name
            )) {
                ok = 0;
                break;
            }
        }

        check(
            ok && scores.count == 12,
            "Preparar doze jogadores"
        );
    }

    check(
        render(&scores, &display),
        "Apresentar classificacao extensa"
    );

    check(
        contains("Existem 12 jogadores registados."),
        "Apresentar total real de jogadores"
    );

    check(
        contains("São apresentados os dez melhores jogadores."),
        "Informar limite de dez jogadores"
    );

    check(
        contains("Posição 10."),
        "Apresentar decima posicao"
    );

    check(
        !contains("Posição 11.") &&
        !contains("Posição 12."),
        "Respeitar limite do top dez"
    );

    check(
        player("Jogador L", &result) &&
        result == 1,
        "Consultar jogador fora do top dez"
    );

    ps_scores_init(&scores);

    check(
        ps_scores_record_win(
            &scores,
            "Alexandre Manuel João Silva"
        ),
        "Registar nome longo"
    );

    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_VISUAL
        ) &&
        render(&scores, &display),
        "Apresentar nome longo na tabela"
    );

    check(
        contains("..."),
        "Abreviar nome longo apenas na tabela"
    );

    check(
        ps_utf8_validate(buffer),
        "Preservar UTF-8 na abreviacao"
    );

    check(
        ps_display_set_mode(
            &display,
            PS_DISPLAY_ACCESSIBLE
        ) &&
        render(&scores, &display),
        "Apresentar nome longo no modo acessivel"
    );

    check(
        contains(
            "Jogador: Alexandre Manuel João Silva."
        ),
        "Preservar nome completo na descricao"
    );

    check(
        player(
            "Alexandre Manuel João Silva",
            &result
        ) &&
        result == 1 &&
        contains(
            "Jogador: Alexandre Manuel João Silva."
        ),
        "Preservar nome completo na consulta"
    );

    ps_scores_init(&scores);

    ps_scores_record_win(&scores, "Ana");
    ps_scores_record_win(&scores, "Ana");
    ps_scores_record_win(&scores, "Ana");
    ps_scores_record_win(&scores, "João");
    ps_scores_record_win(&scores, "João");
    ps_scores_record_win(&scores, "Rita");

    printf(
        "\n===== DEMONSTRACAO VISUAL =====\n"
    );

    ps_display_set_mode(
        &display,
        PS_DISPLAY_VISUAL
    );

    ps_scoreview_show(
        stdout,
        &scores,
        &display
    );

    printf(
        "\n===== DEMONSTRACAO ACESSIVEL =====\n"
    );

    ps_display_set_mode(
        &display,
        PS_DISPLAY_ACCESSIBLE
    );

    ps_scoreview_show(
        stdout,
        &scores,
        &display
    );

    printf(
        "\n===== DEMONSTRACAO COMBINADA =====\n"
    );

    ps_display_set_mode(
        &display,
        PS_DISPLAY_COMBINED
    );

    ps_scoreview_show(
        stdout,
        &scores,
        &display
    );

    printf(
        "\n===== DEMONSTRACAO INDIVIDUAL =====\n"
    );

    ps_scoreview_player(
        stdout,
        &scores,
        "Rita"
    );

    printf(
        "\n===== RESULTADOS SCOREVIEW =====\n"
    );

    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);

    return failed == 0 ? 0 : 1;
}