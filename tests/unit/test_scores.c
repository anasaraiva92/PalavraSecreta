#include "scores.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
static unsigned int passed = 0;
static unsigned int failed = 0;
static PsScores scores;
static void check(int condition, const char *description)
{
    if (condition) {
        passed++;
        printf("PASS: %s\n", description);
    } else {
        failed++;
        printf("FAIL: %s\n", description);
    }
}
int main(void)
{
    const PsScoreEntry *entry;
    PsScoreEntry top[PS_SCORE_TOP_LIMIT];
    size_t count;
    size_t i;
    ps_scores_init(&scores);
    check(
        ps_scores_count(&scores) == 0,
        "Classificacao inicialmente vazia"
    );
    check(
        ps_scores_find(&scores, "Ana") == NULL,
        "Jogador inicialmente inexistente"
    );
    check(
        ps_scores_register(&scores, "Ana"),
        "Registar primeiro jogador"
    );
    check(
        ps_scores_count(&scores) == 1,
        "Contabilizar primeiro jogador"
    );
    entry = ps_scores_find(&scores, "Ana");
    check(
        entry != NULL,
        "Consultar jogador registado"
    );
    check(
        entry && entry->points == 0,
        "Pontuacao inicial a zero"
    );
    check(
        entry && entry->wins == 0,
        "Vitorias inicialmente a zero"
    );
    check(
        ps_scores_register(&scores, "ANA"),
        "Aceitar nome existente em maiusculas"
    );
    check(
        ps_scores_count(&scores) == 1,
        "Impedir jogador duplicado"
    );
    check(
        ps_scores_record_win(&scores, "Ana"),
        "Registar primeira vitoria"
    );
    entry = ps_scores_find(&scores, "ana");
    check(
        entry && entry->points == 10,
        "Atribuir dez pontos"
    );
    check(
        entry && entry->wins == 1,
        "Contabilizar primeira vitoria"
    );
    check(
        ps_scores_record_win(&scores, "ANA"),
        "Registar segunda vitoria"
    );
    entry = ps_scores_find(&scores, "Ana");
    check(
        entry && entry->points == 20,
        "Acumular vinte pontos"
    );
    check(
        entry && entry->wins == 2,
        "Acumular duas vitorias"
    );
    check(
        entry && strcmp(entry->name, "Ana") == 0,
        "Preservar grafia original"
    );
    check(
        ps_scores_record_win(&scores, "Rita"),
        "Registar novo jogador por vitoria"
    );
    check(
        ps_scores_count(&scores) == 2,
        "Contabilizar segundo jogador"
    );
    check(
        ps_scores_record_win(&scores, "João"),
        "Registar jogador com acentos"
    );
    entry = ps_scores_find(&scores, "JOÃO");
    check(
        entry && entry->points == 10,
        "Pesquisar nome Unicode em maiusculas"
    );
    check(
        ps_scores_record_win(&scores, "joão"),
        "Acumular pontos em nome Unicode"
    );
    check(
        ps_scores_count(&scores) == 3,
        "Impedir duplicacao Unicode"
    );
    count = ps_scores_top(
        &scores,
        top,
        PS_SCORE_TOP_LIMIT
    );
    check(
        count == 3,
        "Apresentar tres jogadores"
    );
    check(
        count == 3 &&
        strcmp(top[0].name, "Ana") == 0,
        "Desempate por nome"
    );
    check(
        count == 3 &&
        strcmp(top[1].name, "João") == 0,
        "Segunda posicao em empate"
    );
    check(
        count == 3 &&
        strcmp(top[2].name, "Rita") == 0,
        "Ordenar pontuacao inferior"
    );
    check(
        strcmp(scores.entries[1].name, "Rita") == 0,
        "Ordenacao nao altera registos originais"
    );
    check(
        ps_scores_top(&scores, top, 1) == 1,
        "Respeitar capacidade do destino"
    );
    check(
        !ps_scores_register(&scores, ""),
        "Rejeitar nome vazio"
    );
    check(
        !ps_scores_register(&scores, "123"),
        "Rejeitar nome numerico"
    );
    check(
        !ps_scores_register(&scores, NULL),
        "Rejeitar nome nulo"
    );
    check(
        !ps_scores_register(NULL, "Ana"),
        "Rejeitar classificacao nula"
    );
    check(
        !ps_scores_record_win(&scores, "A1"),
        "Rejeitar vitoria com nome invalido"
    );
    check(
        ps_scores_count(&scores) == 3,
        "Entradas invalidas nao alteram contagem"
    );
    check(
        ps_scores_find(NULL, "Ana") == NULL,
        "Consulta com classificacao nula"
    );
    check(
        ps_scores_find(&scores, NULL) == NULL,
        "Consulta com nome nulo"
    );
    check(
        ps_scores_top(NULL, top, 10) == 0,
        "Top com classificacao nula"
    );
    check(
        ps_scores_top(&scores, NULL, 10) == 0,
        "Top com destino nulo"
    );
    check(
        ps_scores_top(&scores, top, 0) == 0,
        "Top com capacidade zero"
    );
    scores.entries[0].points = ULONG_MAX;
    check(
        !ps_scores_record_win(&scores, "Ana"),
        "Impedir excesso de pontos"
    );
    check(
        scores.entries[0].points == ULONG_MAX &&
        scores.entries[0].wins == 2,
        "Preservar valores apos excesso de pontos"
    );
    scores.entries[0].points = 20;
    scores.entries[0].wins = ULONG_MAX;
    check(
        !ps_scores_record_win(&scores, "Ana"),
        "Impedir excesso de vitorias"
    );
    check(
        scores.entries[0].points == 20,
        "Preservar pontos apos excesso de vitorias"
    );
    ps_scores_init(&scores);
    check(
        ps_scores_count(&scores) == 0,
        "Reinicializar classificacao"
    );
    check(
        ps_scores_top(&scores, top, 10) == 0,
        "Top de classificacao vazia"
    );
    {
        const char *names[] = {
            "Ana", "Rita", "João", "Maria",
            "Pedro", "Paulo", "Carla", "Sofia",
            "Tiago", "Miguel", "Carlos", "Luís"
        };
        int all_ok = 1;
        for (i = 0; i < 12; ++i) {
            if (!ps_scores_record_win(
                &scores,
                names[i]
            )) {
                all_ok = 0;
            }
        }
        check(
            all_ok && scores.count == 12,
            "Registar doze jogadores"
        );
    }
    check(
        ps_scores_top(&scores, top, 10) == 10,
        "Limitar classificacao aos dez melhores"
    );
    check(
        ps_scores_record_win(&scores, "Tiago"),
        "Atualizar pontuacao de jogador"
    );
    count = ps_scores_top(&scores, top, 10);
    check(
        count == 10 &&
        strcmp(top[0].name, "Tiago") == 0 &&
        top[0].points == 20,
        "Atualizar primeiro lugar"
    );
    printf("\n===== DEMONSTRACAO DA CLASSIFICACAO =====\n");
    for (i = 0; i < count; ++i) {
        printf(
            "Posição %zu: %s. %lu pontos. %lu %s.\n",
            i + 1,
            top[i].name,
            top[i].points,
            top[i].wins,
            top[i].wins == 1 ? "vitória" : "vitórias"
        );
    }
    ps_scores_init(&scores);
    {
        int all_ok = 1;
        char name[PS_SCORE_NAME_CAPACITY];
        for (i = 0; i < PS_SCORE_MAX_PLAYERS; ++i) {
            snprintf(
                name,
                sizeof(name),
                "Jogador %c%c%c",
                (int)('A' + (i / 676) % 26),
                (int)('A' + (i / 26) % 26),
                (int)('A' + i % 26)
            );
            if (!ps_scores_register(&scores, name)) {
                all_ok = 0;
                break;
            }
        }
        check(
            all_ok &&
            scores.count == PS_SCORE_MAX_PLAYERS,
            "Preencher capacidade maxima"
        );
    }
    check(
        !ps_scores_register(&scores, "Extra"),
        "Rejeitar jogador acima da capacidade"
    );
    check(
        ps_scores_record_win(
            &scores,
            "Jogador AAA"
        ),
        "Atualizar jogador com tabela cheia"
    );
    check(
        scores.count == PS_SCORE_MAX_PLAYERS,
        "Preservar capacidade maxima"
    );
    ps_scores_init(NULL);
    check(
        ps_scores_count(NULL) == 0,
        "Tratar inicializacao e contagem nulas"
    );
    printf("\n===== RESULTADOS SCORES =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}