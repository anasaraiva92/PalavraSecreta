#include "history.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed = 0;
static unsigned int failed = 0;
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
static PsHistoryEntry make_entry(void)
{
    PsHistoryEntry entry = {0};
    strcpy(
        entry.timestamp,
        "2026-11-28 11:00:00"
    );
    entry.mode = PS_HISTORY_SOLO;
    strcpy(entry.player, "João");
    strcpy(entry.winner, "João");
    strcpy(entry.secret, "casa");
    entry.category = PS_CATEGORY_ALL;
    entry.difficulty = PS_UI_EASY;
    entry.result = PS_GAME_WON;
    entry.attempts = 1;
    entry.word_attempts = 1;
    entry.points = 10;
    return entry;
}
static void uppercase_id(char *text)
{
    size_t i;
    for (i = 0; text[i] != '\0'; ++i) {
        if (text[i] >= 'a' && text[i] <= 'f') {
            text[i] = (char)(
                text[i] - 'a' + 'A'
            );
        }
    }
}
int main(void)
{
    PsHistory history;
    PsHistoryEntry first;
    PsHistoryEntry second;
    PsHistoryEntry invalid;
    PsHistoryEntry legacy;
    PsHistoryEntry duplicate;
    const PsHistoryEntry *found;
    char saved[PS_MATCHID_CAPACITY];
    char upper[PS_MATCHID_CAPACITY];
    char absent[PS_MATCHID_CAPACITY];
    size_t before;
    ps_history_init(&history);
    first = make_entry();
    check(
        sizeof(first.match_id) ==
            PS_MATCHID_CAPACITY,
        "Capacidade do identificador"
    );
    check(
        first.match_id[0] == '\0',
        "Identificador inicialmente vazio"
    );
    check(
        ps_history_validate(&first),
        "Compatibilidade temporaria com registo antigo"
    );
    check(
        !ps_history_assign_id(NULL),
        "Rejeitar registo nulo"
    );
    check(
        ps_history_assign_id(&first),
        "Atribuir primeiro identificador"
    );
    check(
        ps_matchid_validate(first.match_id),
        "Validar identificador atribuido"
    );
    check(
        ps_history_validate(&first),
        "Validar registo identificado"
    );
    strcpy(saved, first.match_id);
    check(
        ps_history_assign_id(&first),
        "Repetir atribuicao"
    );
    check(
        strcmp(saved, first.match_id) == 0,
        "Preservar identificador existente"
    );
    check(
        ps_history_add(&history, &first),
        "Adicionar primeira partida identificada"
    );
    check(
        ps_history_count(&history) == 1,
        "Confirmar primeira partida"
    );
    found = ps_history_find_id(
        &history,
        first.match_id
    );
    check(
        found != NULL,
        "Encontrar partida pelo identificador"
    );
    check(
        found == ps_history_at(&history, 0),
        "Encontrar registo correto"
    );
    check(
        found != NULL &&
        strcmp(found->player, "João") == 0,
        "Preservar nome Unicode"
    );
    strcpy(upper, first.match_id);
    uppercase_id(upper);
    check(
        ps_history_find_id(&history, upper) ==
            ps_history_at(&history, 0),
        "Pesquisa independente de maiusculas"
    );
    before = ps_history_count(&history);
    check(
        !ps_history_add(&history, &first),
        "Rejeitar identificador duplicado"
    );
    check(
        ps_history_count(&history) == before,
        "Duplicacao preserva contagem"
    );
    duplicate = first;
    strcpy(duplicate.match_id, upper);
    check(
        !ps_history_add(&history, &duplicate),
        "Rejeitar duplicado em maiusculas"
    );
    duplicate = first;
    strcpy(duplicate.player, "Rita");
    strcpy(duplicate.winner, "Rita");
    check(
        ps_history_validate(&duplicate),
        "Validar conteudo alternativo"
    );
    check(
        !ps_history_add(&history, &duplicate),
        "Rejeitar mesmo ID com conteudo diferente"
    );
    second = make_entry();
    check(
        ps_history_assign_id(&second),
        "Atribuir segundo identificador"
    );
    check(
        !ps_matchid_equal(
            first.match_id,
            second.match_id
        ),
        "Distinguir partidas identicas"
    );
    check(
        ps_history_add(&history, &second),
        "Aceitar partida identica com ID diferente"
    );
    check(
        ps_history_count(&history) == 2,
        "Confirmar duas partidas distintas"
    );
    check(
        ps_history_find_id(
            &history,
            second.match_id
        ) == ps_history_at(&history, 1),
        "Encontrar segunda partida"
    );
    invalid = make_entry();
    strcpy(invalid.match_id, "invalido");
    check(
        !ps_history_validate(&invalid),
        "Rejeitar identificador invalido"
    );
    check(
        !ps_history_assign_id(&invalid),
        "Nao substituir identificador invalido"
    );
    check(
        strcmp(invalid.match_id, "invalido") == 0,
        "Preservar identificador invalido para diagnostico"
    );
    check(
        !ps_history_add(&history, &invalid),
        "Impedir insercao de ID invalido"
    );
    invalid = make_entry();
    memset(
        invalid.match_id,
        'a',
        sizeof(invalid.match_id)
    );
    check(
        !ps_history_validate(&invalid),
        "Rejeitar identificador sem terminacao"
    );
    check(
        !ps_history_assign_id(&invalid),
        "Rejeitar atribuicao a registo malformado"
    );
    invalid = make_entry();
    invalid.points = 99;
    check(
        !ps_history_assign_id(&invalid),
        "Rejeitar registo com pontos invalidos"
    );
    check(
        invalid.match_id[0] == '\0',
        "Nao identificar registo invalido"
    );
    check(
        ps_history_find_id(NULL, saved) == NULL,
        "Rejeitar historico nulo"
    );
    check(
        ps_history_find_id(&history, NULL) == NULL,
        "Rejeitar pesquisa nula"
    );
    check(
        ps_history_find_id(&history, "") == NULL,
        "Rejeitar pesquisa vazia"
    );
    check(
        ps_history_find_id(
            &history,
            "invalido"
        ) == NULL,
        "Rejeitar pesquisa invalida"
    );
    check(
        ps_matchid_generate(
            absent,
            sizeof(absent)
        ),
        "Gerar identificador para pesquisa ausente"
    );
    check(
        ps_history_find_id(
            &history,
            absent
        ) == NULL,
        "Identificador inexistente"
    );
    legacy = make_entry();
    check(
        ps_history_add(&history, &legacy),
        "Aceitar temporariamente registo antigo"
    );
    check(
        ps_history_count(&history) == 3,
        "Confirmar tres registos"
    );
    check(
        ps_history_at(
            &history,
            2
        )->match_id[0] == '\0',
        "Preservar compatibilidade antiga"
    );
    check(
        ps_history_find_id(
            &history,
            saved
        ) == ps_history_at(&history, 0),
        "Pesquisa ignora registos antigos"
    );
    printf("\n===== IDENTIFICADORES =====\n");
    printf("Partida 1: %s\n", first.match_id);
    printf("Partida 2: %s\n", second.match_id);
    ps_history_free(&history);
    check(
        history.entries == NULL &&
        history.count == 0 &&
        history.capacity == 0,
        "Libertar memoria"
    );
    check(
        ps_history_find_id(
            &history,
            saved
        ) == NULL,
        "Pesquisar historico vazio"
    );
    printf(
        "\n===== RESULTADOS HISTORY MATCHID =====\n"
    );
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}