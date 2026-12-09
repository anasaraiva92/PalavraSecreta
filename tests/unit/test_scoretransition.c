#include "scoretransition.h"
#include "scorefile.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
static PsScores scores;
static PsScores current;
static PsScores loaded;
static PsScores invalid;
static PsScoreTransition transition;
static PsScoreTransition previous;
static PsScoreTransition modified;
static unsigned int passed;
static unsigned int failed;
static void check(int condition, const char *label)
{
    if (condition) {
        ++passed;
        printf("PASS: %s\n", label);
    } else {
        ++failed;
        printf("FAIL: %s\n", label);
    }
}
int main(void)
{
    const PsScoreEntry *entry;
    size_t i;
    char name[PS_SCORE_NAME_CAPACITY];
    ps_scores_init(&scores);
    ps_scores_init(&current);
    ps_scores_init(&loaded);
    ps_scores_init(&invalid);
    check(
        ps_scoretransition_valid_scores(&scores),
        "Validar classificacao vazia"
    );
    check(
        ps_scoretransition_prepare(
            &transition, &scores, "Ana"
        ),
        "Preparar primeira vitoria"
    );
    check(
        ps_scoretransition_validate(&transition),
        "Validar primeira transicao"
    );
    check(
        scores.count == 0,
        "Preservar classificacao original"
    );
    check(
        transition.before.count == 0,
        "Preservar estado anterior vazio"
    );
    check(
        transition.after.count == 1,
        "Preparar novo jogador"
    );
    entry = ps_scores_find(
        &transition.after, "Ana"
    );
    check(
        entry && entry->points == 10,
        "Preparar dez pontos"
    );
    check(
        entry && entry->wins == 1,
        "Preparar uma vitoria"
    );
    check(
        ps_scoretransition_state(
            &transition, &scores
        ) == PS_SCORETRANSITION_BEFORE,
        "Reconhecer pontos ainda nao atribuidos"
    );
    current = transition.after;
    check(
        ps_scoretransition_state(
            &transition, &current
        ) == PS_SCORETRANSITION_AFTER,
        "Reconhecer pontos ja atribuidos"
    );
    check(
        ps_scores_record_win(&current, "Ana"),
        "Simular atribuicao adicional"
    );
    check(
        ps_scoretransition_state(
            &transition, &current
        ) == PS_SCORETRANSITION_CONFLICT,
        "Detetar atribuicao adicional inesperada"
    );
    scores = transition.after;
    check(
        ps_scores_record_win(&scores, "Ana"),
        "Preparar vinte pontos anteriores"
    );
    check(
        ps_scores_record_win(&scores, "João"),
        "Preparar segundo jogador Unicode"
    );
    check(
        ps_scoretransition_prepare(
            &transition, &scores, "ANA"
        ),
        "Preparar vitoria com nome maiusculo"
    );
    entry = ps_scores_find(
        &transition.after, "ana"
    );
    check(
        entry && entry->points == 30,
        "Preparar trinta pontos"
    );
    check(
        entry && entry->wins == 3,
        "Preparar tres vitorias"
    );
    check(
        entry && strcmp(entry->name, "Ana") == 0,
        "Preservar grafia original"
    );
    entry = ps_scores_find(
        &transition.after, "João"
    );
    check(
        entry &&
        entry->points == 10 &&
        entry->wins == 1,
        "Preservar pontuacao do outro jogador"
    );
    check(
        transition.before.count == 2 &&
        transition.after.count == 2,
        "Nao duplicar jogadores"
    );
    check(
        ps_scoretransition_equal(
            &scores, &transition.before
        ),
        "Preservar estado anterior completo"
    );
    check(
        !ps_scoretransition_equal(
            &transition.before,
            &transition.after
        ),
        "Distinguir estados anterior e posterior"
    );
    check(
        ps_scoretransition_validate(&transition),
        "Validar transicao acumulada"
    );
    check(
        ps_scores_save(
            &transition.before,
            "scores_test.txt"
        ) == PS_SCOREFILE_OK,
        "Guardar estado anterior"
    );
    check(
        ps_scores_load(
            &loaded,
            "scores_test.txt"
        ) == PS_SCOREFILE_OK,
        "Recarregar estado anterior"
    );
    check(
        ps_scoretransition_state(
            &transition, &loaded
        ) == PS_SCORETRANSITION_BEFORE,
        "Reconhecer estado anterior em disco"
    );
    check(
        ps_scores_save(
            &transition.after,
            "scores_test.txt"
        ) == PS_SCOREFILE_OK,
        "Guardar estado posterior"
    );
    check(
        ps_scores_load(
            &loaded,
            "scores_test.txt"
        ) == PS_SCOREFILE_OK,
        "Recarregar estado posterior"
    );
    check(
        ps_scoretransition_state(
            &transition, &loaded
        ) == PS_SCORETRANSITION_AFTER,
        "Reconhecer estado posterior em disco"
    );
    for (i = 0; i < 10; ++i) {
        check(
            ps_scoretransition_state(
                &transition, &loaded
            ) == PS_SCORETRANSITION_AFTER,
            "Reconhecer recuperacao repetida"
        );
    }
    entry = ps_scores_find(&loaded, "Ana");
    check(
        entry && entry->points == 30,
        "Consultas repetidas nao duplicam pontos"
    );
    current = transition.before;
    check(
        ps_scores_record_win(&current, "João"),
        "Simular alteracao de outro jogador"
    );
    check(
        ps_scoretransition_state(
            &transition, &current
        ) == PS_SCORETRANSITION_CONFLICT,
        "Detetar alteracao externa"
    );
    current = transition.after;
    check(
        ps_scores_register(&current, "Rita"),
        "Simular novo jogador externo"
    );
    check(
        ps_scoretransition_state(
            &transition, &current
        ) == PS_SCORETRANSITION_CONFLICT,
        "Detetar jogador externo inesperado"
    );
    modified = transition;
    modified.after.entries[0].points += 10;
    modified.after.entries[0].wins++;
    check(
        !ps_scoretransition_validate(&modified),
        "Rejeitar transicao com pontos excessivos"
    );
    modified = transition;
    modified.after.entries[1].points += 10;
    modified.after.entries[1].wins++;
    check(
        !ps_scoretransition_validate(&modified),
        "Rejeitar alteracao de outro jogador"
    );
    modified = transition;
    strcpy(modified.winner, "Rita");
    check(
        !ps_scoretransition_validate(&modified),
        "Rejeitar vencedor incompatível"
    );
    modified = transition;
    memset(
        modified.winner,
        'A',
        sizeof(modified.winner)
    );
    check(
        !ps_scoretransition_validate(&modified),
        "Rejeitar vencedor sem terminador"
    );
    invalid = scores;
    invalid.count = PS_SCORE_MAX_PLAYERS + 1;
    check(
        !ps_scoretransition_valid_scores(&invalid),
        "Rejeitar contagem invalida"
    );
    invalid = scores;
    invalid.entries[0].points++;
    check(
        !ps_scoretransition_valid_scores(&invalid),
        "Rejeitar pontos inconsistentes"
    );
    invalid = scores;
    strcpy(invalid.entries[1].name, "ANA");
    check(
        !ps_scoretransition_valid_scores(&invalid),
        "Rejeitar jogadores duplicados"
    );
    invalid = scores;
    memset(
        invalid.entries[0].name,
        'A',
        sizeof(invalid.entries[0].name)
    );
    check(
        !ps_scoretransition_valid_scores(&invalid),
        "Rejeitar nome sem terminador"
    );
    previous = transition;
    check(
        !ps_scoretransition_prepare(
            &transition, &scores, ""
        ),
        "Rejeitar vencedor vazio"
    );
    check(
        !ps_scoretransition_prepare(
            &transition, &scores, "123"
        ),
        "Rejeitar vencedor numerico"
    );
    check(
        !ps_scoretransition_prepare(
            &transition, &scores, NULL
        ),
        "Rejeitar vencedor nulo"
    );
    check(
        !ps_scoretransition_prepare(
            NULL, &scores, "Ana"
        ),
        "Rejeitar transicao nula"
    );
    check(
        !ps_scoretransition_prepare(
            &transition, NULL, "Ana"
        ),
        "Rejeitar classificacao nula"
    );
    check(
        ps_scoretransition_equal(
            &previous.before,
            &transition.before
        ) &&
        ps_scoretransition_equal(
            &previous.after,
            &transition.after
        ) &&
        strcmp(
            previous.winner,
            transition.winner
        ) == 0,
        "Falhas preservam transicao anterior"
    );
    check(
        ps_scoretransition_state(
            NULL, &scores
        ) == PS_SCORETRANSITION_INVALID,
        "Rejeitar estado com transicao nula"
    );
    check(
        ps_scoretransition_state(
            &transition, NULL
        ) == PS_SCORETRANSITION_INVALID,
        "Rejeitar estado com classificacao nula"
    );
    check(
        !ps_scoretransition_equal(NULL, &scores),
        "Rejeitar comparacao invalida"
    );
    ps_scores_init(&invalid);
    check(
        ps_scores_register(&invalid, "Ana"),
        "Preparar limite de pontuacao"
    );
    invalid.entries[0].wins =
        ULONG_MAX / PS_SCORE_WIN_POINTS;
    invalid.entries[0].points =
        invalid.entries[0].wins *
        PS_SCORE_WIN_POINTS;
    check(
        ps_scoretransition_valid_scores(&invalid),
        "Validar pontuacao maxima representavel"
    );
    check(
        !ps_scoretransition_prepare(
            &transition, &invalid, "Ana"
        ),
        "Impedir excesso de pontuacao"
    );
    ps_scores_init(&current);
    for (i = 0; i < PS_SCORE_MAX_PLAYERS; ++i) {
        snprintf(
            name,
            sizeof(name),
            "Jogador %c%c%c",
            (int)('A' + i / 676),
            (int)('A' + (i / 26) % 26),
            (int)('A' + i % 26)
        );
        if (!ps_scores_register(&current, name)) {
            break;
        }
    }
    check(
        current.count == PS_SCORE_MAX_PLAYERS,
        "Preparar mil jogadores"
    );
    check(
        ps_scoretransition_valid_scores(&current),
        "Validar classificacao completa"
    );
    check(
        !ps_scoretransition_prepare(
            &transition, &current, "Novo Jogador"
        ),
        "Impedir jogador acima da capacidade"
    );
    check(
        ps_scoretransition_prepare(
            &transition, &current, "Jogador AAA"
        ),
        "Permitir vitoria de jogador existente"
    );
    check(
        transition.after.count ==
            PS_SCORE_MAX_PLAYERS,
        "Preservar capacidade maxima"
    );
    check(
        ps_scoretransition_validate(&transition),
        "Validar transicao com mil jogadores"
    );
    check(
        ps_scoretransition_state(
            &transition, &current
        ) == PS_SCORETRANSITION_BEFORE,
        "Reconhecer classificacao completa anterior"
    );
    printf("\n===== DEMONSTRACAO =====\n");
    printf("Vencedor: %s\n", previous.winner);
    entry = ps_scores_find(
        &previous.before, "Ana"
    );
    if (entry) {
        printf(
            "Estado anterior: %lu pontos, %lu vitorias.\n",
            entry->points,
            entry->wins
        );
    }
    entry = ps_scores_find(
        &previous.after, "Ana"
    );
    if (entry) {
        printf(
            "Estado esperado: %lu pontos, %lu vitorias.\n",
            entry->points,
            entry->wins
        );
    }
    check(
        remove("scores_test.txt") == 0,
        "Remover classificacao de teste"
    );
    printf("\n===== RESULTADOS SCORETRANSITION =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed ? 1 : 0;
}