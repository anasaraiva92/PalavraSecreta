#include "historymenu.h"
#include "unicode.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed = 0;
static unsigned int failed = 0;
static char buffer[262144];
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
    const char *commands,
    int expected
)
{
    FILE *input = tmpfile();
    FILE *output = tmpfile();
    int result;
    int complete;
    size_t length;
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
        input, output, history, display
    );
    if (fflush(output) != 0 ||
        fseek(output, 0, SEEK_SET) != 0) {
        fclose(input);
        fclose(output);
        return 0;
    }
    length = fread(
        buffer, 1,
        sizeof(buffer) - 1,
        output
    );
    buffer[length] = '\0';
    complete = !ferror(output) && feof(output);
    fclose(input);
    fclose(output);
    return complete && result == expected;
}
static PsHistoryEntry example(void)
{
    PsHistoryEntry entry = {0};
    strcpy(entry.timestamp, "2026-11-28 10:30:00");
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
    PsDisplay display;
    PsDisplay invalid_display;
    PsHistoryEntry original;
    PsHistoryEntry duo;
    PsHistoryEntry training;
    size_t i;
    int growth_ok = 1;
    ps_history_init(&history);
    ps_history_init(&empty);
    ps_display_init(&display);
    check(
        ps_display_set_mode(
            &display, PS_DISPLAY_ACCESSIBLE
        ),
        "Selecionar modo acessivel inicial"
    );
    check(
        run_menu(&empty, &display, "0\n", 1),
        "Abrir e fechar historico vazio"
    );
    check(
        contains("Ainda não existem partidas registadas."),
        "Informar historico vazio"
    );
    check(
        contains("Regresso ao menu principal."),
        "Regressar ao menu principal"
    );
    check(
        run_menu(
            &empty, &display,
            "10\n11\n12\n0\n", 1
        ),
        "Navegar em historico vazio"
    );
    check(
        contains("Não existe página seguinte."),
        "Impedir avancar em historico vazio"
    );
    check(
        contains("Não existe página anterior."),
        "Impedir recuar em historico vazio"
    );
    check(
        contains("Não existem partidas para consultar."),
        "Impedir detalhe em historico vazio"
    );
    original = example();
    check(
        ps_history_add(&history, &original),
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
    strcpy(training.player, "Ana");
    strcpy(training.winner, "Ana");
    check(
        ps_history_add(&history, &training),
        "Adicionar treino"
    );
    for (i = 0; i < 20; ++i) {
        if (!ps_history_add(&history, &original)) {
            growth_ok = 0;
            break;
        }
    }
    check(growth_ok, "Preparar historico extenso");
    check(
        ps_history_count(&history) == 23,
        "Historico com 23 partidas"
    );
    check(
        run_menu(&history, &display, "0\n", 1),
        "Abrir historico preenchido"
    );
    check(
        contains("Página 1 de 3."),
        "Apresentar primeira pagina automaticamente"
    );
    check(
        contains("Menu de consulta do histórico."),
        "Apresentar menu de consulta"
    );
    check(
        contains("13. Consultar filtros ativos"),
        "Disponibilizar consulta de filtros"
    );
    check(
        run_menu(
            &history, &display,
            "10\n10\n10\n11\n11\n11\n0\n", 1
        ),
        "Navegar entre todas as paginas"
    );
    check(
        contains("Página 2 de 3."),
        "Apresentar segunda pagina"
    );
    check(
        contains("Página 3 de 3."),
        "Apresentar terceira pagina"
    );
    check(
        contains("Resultados 21 a 23 de 23."),
        "Apresentar ultimo intervalo"
    );
    check(
        contains("Não existe página seguinte."),
        "Impedir ultrapassar ultima pagina"
    );
    check(
        contains("Não existe página anterior."),
        "Impedir recuar antes da primeira pagina"
    );
    check(
        run_menu(
            &history, &display,
            "2\nLUÍS\n13\n0\n", 1
        ),
        "Pesquisar segundo participante"
    );
    check(
        contains("Foi encontrada 1 partida."),
        "Pesquisa encontra partida dupla"
    );
    check(
        contains("Vencedor: Luís."),
        "Preservar vencedor pesquisado"
    );
    check(
        contains("Jogador: LUÍS."),
        "Anunciar filtro de jogador ativo"
    );
    check(
        run_menu(
            &history, &display,
            "2\n123\nJoão\n13\n0\n", 1
        ),
        "Corrigir nome invalido"
    );
    check(
        contains("Nome inválido."),
        "Informar nome invalido"
    );
    check(
        contains("Foram encontradas 21 partidas."),
        "Encontrar partidas individuais de Joao"
    );
    check(
        run_menu(
            &history, &display,
            "2\nCarlos\n12\n0\n", 1
        ),
        "Pesquisar jogador inexistente"
    );
    check(
        contains("Não foram encontradas partidas"),
        "Informar pesquisa sem resultados"
    );
    check(
        contains("Não existem partidas para consultar."),
        "Impedir detalhe sem resultados"
    );
    check(
        run_menu(
            &history, &display,
            "2\nCarlos\n2\n\n0\n", 1
        ),
        "Limpar filtro de jogador com Enter"
    );
    check(
        contains("Foram encontradas 23 partidas."),
        "Restaurar total de partidas"
    );
    check(
        run_menu(
            &history, &display,
            "3\n2\n4\n2\n5\n1\n13\n0\n", 1
        ),
        "Combinar modalidade resultado e dificuldade"
    );
    check(
        contains("Modalidade: Dois jogadores."),
        "Filtro de modalidade preservado"
    );
    check(
        contains("Resultado: Derrota."),
        "Filtro de resultado preservado"
    );
    check(
        contains("Dificuldade: Fácil."),
        "Filtro de dificuldade preservado"
    );
    check(
        contains("Foi encontrada 1 partida."),
        "Combinacao encontra partida correta"
    );
    check(
        run_menu(
            &history, &display,
            "6\n2\n13\n0\n", 1
        ),
        "Filtrar categoria alimentacao"
    );
    check(
        contains("Foram encontradas 22 partidas."),
        "Encontrar partidas de alimentacao"
    );
    check(
        contains("Categoria: Alimentação."),
        "Anunciar categoria ativa"
    );
    check(
        run_menu(
            &history, &display,
            "3\n3\n13\n0\n", 1
        ),
        "Filtrar modalidade treino"
    );
    check(
        contains("Foi encontrada 1 partida."),
        "Encontrar treino"
    );
    check(
        contains("O treino não atribui pontuação competitiva."),
        "Preservar regra do treino"
    );
    check(
        run_menu(
            &history, &display,
            "3\n2\n3\n4\n13\n0\n", 1
        ),
        "Cancelar alteracao de modalidade"
    );
    check(
        contains("Filtro mantido."),
        "Informar cancelamento do filtro"
    );
    check(
        contains("Modalidade: Dois jogadores."),
        "Preservar modalidade apos cancelamento"
    );
    check(
        run_menu(
            &history, &display,
            "3\n2\n7\n13\n0\n", 1
        ),
        "Limpar todos os filtros"
    );
    check(
        contains("Todos os filtros foram limpos."),
        "Confirmar limpeza"
    );
    check(
        contains("Modalidade: Todas."),
        "Restaurar todas as modalidades"
    );
    check(
        contains("Jogador: Todos."),
        "Restaurar todos os jogadores"
    );
    check(
        run_menu(
            &history, &display,
            "10\n2\nAna\n0\n", 1
        ),
        "Reiniciar pagina apos aplicar filtro"
    );
    check(
        contains("Página 1 de 1."),
        "Filtro regressa a primeira pagina"
    );
    check(
        run_menu(
            &history, &display,
            "8\n13\n8\n13\n0\n", 1
        ),
        "Alternar ordem duas vezes"
    );
    check(
        contains("Ordem: Mais antigas primeiro."),
        "Anunciar ordem de insercao"
    );
    check(
        contains("Ordem: Mais recentes primeiro."),
        "Anunciar ordem inversa"
    );
    check(
        run_menu(
            &history, &display,
            "2\nLuís\n12\n1\n0\n", 1
        ),
        "Consultar detalhe filtrado"
    );
    check(
        contains("Jogador que escolheu: Luís."),
        "Detalhe identifica segundo participante"
    );
    check(
        contains("Jogador que tentou descobrir: Rita."),
        "Detalhe identifica primeiro participante"
    );
    check(
        run_menu(
            &history, &display,
            "12\n23\n0\n", 1
        ),
        "Consultar detalhe fora da pagina atual"
    );
    check(
        contains("Partida 23."),
        "Consultar numeracao global"
    );
    check(
        run_menu(
            &history, &display,
            "12\n0\n0\n", 1
        ),
        "Cancelar consulta de detalhe"
    );
    check(
        contains("Consulta cancelada."),
        "Confirmar cancelamento do detalhe"
    );
    check(
        run_menu(
            &history, &display,
            "9\n1\n0\n", 1
        ),
        "Alterar para modo visual"
    );
    check(
        display.mode == PS_DISPLAY_VISUAL,
        "Preservar modo visual fora do menu"
    );
    check(
        contains("HISTÓRICO DAS PARTIDAS"),
        "Apresentar tabela apos alteracao"
    );
    check(
        run_menu(
            &history, &display,
            "9\n3\n0\n", 1
        ),
        "Alterar para modo combinado"
    );
    check(
        display.mode == PS_DISPLAY_COMBINED,
        "Preservar modo combinado"
    );
    check(
        contains("Descrição acessível do histórico.") &&
        contains("HISTÓRICO DAS PARTIDAS"),
        "Apresentar ambos os formatos"
    );
    check(
        run_menu(
            &history, &display,
            "9\n2\n0\n", 1
        ),
        "Regressar ao modo acessivel"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Preservar modo acessivel"
    );
    check(
        run_menu(
            &history, &display,
            "99\n0\n", 1
        ),
        "Recuperar de opcao invalida"
    );
    check(
        contains("Regresso ao menu principal."),
        "Sair apos opcao invalida"
    );
    check(
        run_menu(&history, &display, "", 1),
        "Tratar fim de entrada no menu"
    );
    check(
        run_menu(&history, &display, "2\n", 1),
        "Tratar fim de entrada na pesquisa"
    );
    check(
        run_menu(&history, &display, "3\n", 1),
        "Tratar fim de entrada na modalidade"
    );
    check(
        run_menu(&history, &display, "4\n", 1),
        "Tratar fim de entrada no resultado"
    );
    check(
        run_menu(&history, &display, "5\n", 1),
        "Tratar fim de entrada na dificuldade"
    );
    check(
        run_menu(&history, &display, "6\n", 1),
        "Tratar fim de entrada na categoria"
    );
    check(
        run_menu(&history, &display, "9\n", 1),
        "Tratar fim de entrada na apresentacao"
    );
    check(
        run_menu(&history, &display, "12\n", 1),
        "Tratar fim de entrada no detalhe"
    );
    check(
        run_menu(NULL, &display, "0\n", 0),
        "Rejeitar historico nulo"
    );
    check(
        run_menu(&history, NULL, "0\n", 0),
        "Rejeitar apresentacao nula"
    );
    invalid_display.mode = (PsDisplayMode)99;
    check(
        run_menu(&history, &invalid_display, "0\n", 0),
        "Rejeitar modo invalido"
    );
    check(
        ps_historymenu_run(
            NULL, NULL, &history, &display
        ) == 0,
        "Rejeitar fluxos nulos"
    );
    check(
        run_menu(
            &history, &display,
            "2\nLuís\n3\n2\n13\n12\n1\n0\n", 1
        ),
        "Executar demonstracao completa"
    );
    check(
        ps_utf8_validate(buffer),
        "Preservar codificacao UTF-8"
    );
    printf("\n===== DEMONSTRACAO DO MENU =====\n");
    printf("%s\n", buffer);
    check(
        ps_history_count(&history) == 23,
        "Preservar contagem do historico"
    );
    check(
        strcmp(history.entries[0].player, "João") == 0,
        "Preservar primeiro jogador"
    );
    check(
        strcmp(history.entries[1].winner, "Luís") == 0,
        "Preservar vencedor original"
    );
    check(
        history.entries[1].points == 10,
        "Preservar pontuacao original"
    );
    ps_history_free(&history);
    ps_history_free(&empty);
    check(
        history.entries == NULL &&
        empty.entries == NULL,
        "Libertar memoria"
    );
    printf("\n===== RESULTADOS HISTORYMENU =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}