#include "historyfilter.h"
#include <stdio.h>
#include <string.h>
static unsigned int passed = 0;
static unsigned int failed = 0;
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
static PsHistoryEntry example(void)
{
    PsHistoryEntry entry = {0};
    strcpy(entry.timestamp, "2026-11-28 10:00:00");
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
    PsHistoryFilter altered;
    PsHistoryEntry entry;
    PsHistoryEntry original;
    size_t indices[16] = {0};
    size_t count;
    size_t i;
    char long_name[256];
    ps_history_init(&history);
    ps_history_init(&empty);
    ps_history_filter_init(&filter);
    check(ps_history_filter_valid(&filter),
          "Filtro inicial valido");
    check(filter.player[0] == '\0',
          "Pesquisa inicial sem jogador");
    check(filter.mode == PS_HISTORY_FILTER_ANY,
          "Todas as modalidades inicialmente");
    check(filter.result == PS_HISTORY_FILTER_ANY,
          "Todos os resultados inicialmente");
    check(filter.difficulty == PS_HISTORY_FILTER_ANY,
          "Todas as dificuldades inicialmente");
    check(filter.category == PS_HISTORY_FILTER_ANY,
          "Todas as categorias inicialmente");
    check(filter.newest_first == 1,
          "Ordem inversa de insercao por defeito");
    check(!ps_history_filter_valid(NULL),
          "Rejeitar filtro nulo");
    check(ps_history_filter_count(&empty, &filter) == 0,
          "Pesquisar historico vazio");
    check(ps_history_filter_count(NULL, &filter) == 0,
          "Pesquisar historico nulo");
    original = example();
    check(ps_history_add(&history, &original),
          "Adicionar vitoria individual");
    entry = original;
    entry.result = PS_GAME_LOST;
    entry.winner[0] = '\0';
    entry.errors = 5;
    entry.attempts = 5;
    entry.word_attempts = 5;
    entry.hints = 0;
    entry.points = 0;
    check(ps_history_add(&history, &entry),
          "Adicionar derrota individual");
    entry = original;
    entry.mode = PS_HISTORY_DUO;
    entry.category = PS_CATEGORY_ALL;
    strcpy(entry.player, "Rita");
    strcpy(entry.opponent, "João");
    strcpy(entry.winner, "Rita");
    strcpy(entry.secret, "mesa");
    check(ps_history_add(&history, &entry),
          "Adicionar vitoria dupla");
    entry = original;
    entry.mode = PS_HISTORY_TRAINING;
    entry.points = 0;
    strcpy(entry.player, "Ana");
    strcpy(entry.winner, "Ana");
    check(ps_history_add(&history, &entry),
          "Adicionar vitoria de treino");
    entry = original;
    entry.result = PS_GAME_ABANDONED;
    entry.winner[0] = '\0';
    entry.points = 0;
    strcpy(entry.player, "Luís");
    check(ps_history_add(&history, &entry),
          "Adicionar abandono individual");
    entry = original;
    entry.difficulty = PS_UI_MEDIUM;
    entry.category = PS_CATEGORY_ANIMALS;
    strcpy(entry.player, "Rita");
    strcpy(entry.winner, "Rita");
    strcpy(entry.secret, "elefante");
    check(ps_history_add(&history, &entry),
          "Adicionar dificuldade media");
    entry = original;
    entry.difficulty = PS_UI_HARD;
    entry.category = PS_CATEGORY_TECHNOLOGY;
    strcpy(entry.player, "Ana");
    strcpy(entry.winner, "Ana");
    strcpy(entry.secret, "programacao");
    check(ps_history_add(&history, &entry),
          "Adicionar dificuldade dificil");
    check(ps_history_count(&history) == 7,
          "Sete registos preparados");
    check(ps_history_filter_count(&history, &filter) == 7,
          "Pesquisar todas as partidas");
    check(ps_history_filter_player(&filter, "João"),
          "Definir filtro por jogador");
    check(ps_history_filter_count(&history, &filter) == 3,
          "Pesquisar ambos os participantes");
    check(ps_history_filter_player(&filter, "JOÃO"),
          "Aceitar nome em maiusculas");
    check(ps_history_filter_count(&history, &filter) == 3,
          "Pesquisa Unicode sem distinguir maiusculas");
    check(ps_history_filter_player(&filter, "  João  "),
          "Remover espacos exteriores");
    check(strcmp(filter.player, "João") == 0,
          "Preservar nome normalizado");
    check(!ps_history_filter_player(&filter, "123"),
          "Rejeitar nome numerico");
    check(strcmp(filter.player, "João") == 0,
          "Nome anterior preservado");
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    check(!ps_history_filter_player(&filter, long_name),
          "Rejeitar nome demasiado longo");
    check(!ps_history_filter_player(&filter, NULL),
          "Rejeitar nome nulo");
    check(!ps_history_filter_player(NULL, "João"),
          "Rejeitar destino nulo");
    check(ps_history_filter_player(&filter, "Luís"),
          "Pesquisar nome acentuado");
    check(ps_history_filter_count(&history, &filter) == 1,
          "Encontrar jogador acentuado");
    check(ps_history_filter_player(&filter, "Carlos"),
          "Aceitar pesquisa sem resultados");
    check(ps_history_filter_count(&history, &filter) == 0,
          "Nenhuma partida encontrada");
    check(ps_history_filter_player(&filter, ""),
          "Limpar pesquisa por jogador");
    check(ps_history_filter_count(&history, &filter) == 7,
          "Restaurar todos os jogadores");
    filter.mode = PS_HISTORY_SOLO;
    check(ps_history_filter_count(&history, &filter) == 5,
          "Filtrar modalidade individual");
    filter.mode = PS_HISTORY_DUO;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar modalidade dupla");
    filter.mode = PS_HISTORY_TRAINING;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar modalidade treino");
    ps_history_filter_init(&filter);
    filter.result = PS_GAME_WON;
    check(ps_history_filter_count(&history, &filter) == 5,
          "Filtrar vitorias");
    filter.result = PS_GAME_LOST;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar derrotas");
    filter.result = PS_GAME_ABANDONED;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar abandonos");
    ps_history_filter_init(&filter);
    filter.difficulty = PS_UI_EASY;
    check(ps_history_filter_count(&history, &filter) == 5,
          "Filtrar dificuldade facil");
    filter.difficulty = PS_UI_MEDIUM;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar dificuldade media");
    filter.difficulty = PS_UI_HARD;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar dificuldade dificil");
    ps_history_filter_init(&filter);
    filter.category = PS_CATEGORY_FOOD;
    check(ps_history_filter_count(&history, &filter) == 4,
          "Filtrar categoria alimentacao");
    filter.category = PS_CATEGORY_ANIMALS;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar categoria animais");
    filter.category = PS_CATEGORY_TECHNOLOGY;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar categoria tecnologia");
    filter.category = PS_CATEGORY_ALL;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Filtrar categoria geral sem restricao original");
    ps_history_filter_init(&filter);
    check(ps_history_filter_player(&filter, "João"),
          "Preparar pesquisa combinada");
    filter.mode = PS_HISTORY_SOLO;
    filter.result = PS_GAME_WON;
    filter.difficulty = PS_UI_EASY;
    filter.category = PS_CATEGORY_FOOD;
    check(ps_history_filter_count(&history, &filter) == 1,
          "Combinar cinco filtros");
    check(ps_history_filter_matches(
              &filter,
              ps_history_at(&history, 0)
          ),
          "Primeiro registo corresponde aos filtros");
    check(!ps_history_filter_matches(
              &filter,
              ps_history_at(&history, 1)
          ),
          "Derrota nao corresponde aos filtros");
    filter.mode = PS_HISTORY_TRAINING;
    check(ps_history_filter_count(&history, &filter) == 0,
          "Combinacao sem resultados");
    ps_history_filter_init(&filter);
    count = ps_history_filter_collect(
        &history,
        &filter,
        indices,
        16
    );
    check(count == 7,
          "Recolher sete indices");
    check(indices[0] == 6,
          "Ultimo registo apresentado primeiro");
    check(indices[6] == 0,
          "Primeiro registo apresentado no fim");
    filter.newest_first = 0;
    count = ps_history_filter_collect(
        &history,
        &filter,
        indices,
        16
    );
    check(count == 7,
          "Recolher em ordem de insercao");
    check(indices[0] == 0 && indices[6] == 6,
          "Ordem de insercao correta");
    filter.newest_first = 1;
    count = ps_history_filter_collect(
        &history,
        &filter,
        indices,
        3
    );
    check(count == 3,
          "Respeitar capacidade do destino");
    check(indices[0] == 6 &&
          indices[1] == 5 &&
          indices[2] == 4,
          "Limite preserva ordem");
    check(ps_history_filter_collect(
              &history, &filter, NULL, 16
          ) == 0,
          "Rejeitar destino nulo");
    check(ps_history_filter_collect(
              &history, &filter, indices, 0
          ) == 0,
          "Rejeitar capacidade zero");
    check(ps_history_filter_collect(
              &empty, &filter, indices, 16
          ) == 0,
          "Recolher historico vazio");
    check(ps_history_filter_collect(
              NULL, &filter, indices, 16
          ) == 0,
          "Recolher historico nulo");
    altered = filter;
    altered.mode = 99;
    check(!ps_history_filter_valid(&altered),
          "Rejeitar modalidade invalida");
    altered = filter;
    altered.result = PS_GAME_PLAYING;
    check(!ps_history_filter_valid(&altered),
          "Rejeitar resultado em curso");
    altered = filter;
    altered.difficulty = 99;
    check(!ps_history_filter_valid(&altered),
          "Rejeitar dificuldade invalida");
    altered = filter;
    altered.category = PS_CATEGORY_COUNT;
    check(!ps_history_filter_valid(&altered),
          "Rejeitar categoria invalida");
    altered = filter;
    altered.newest_first = 2;
    check(!ps_history_filter_valid(&altered),
          "Rejeitar ordenacao invalida");
    altered = filter;
    memset(
        altered.player,
        'a',
        sizeof(altered.player)
    );
    check(!ps_history_filter_valid(&altered),
          "Rejeitar nome sem terminador");
    check(ps_history_filter_count(
              &history, &altered
          ) == 0,
          "Pesquisa com filtro invalido");
    check(!ps_history_filter_matches(
              &filter, NULL
          ),
          "Rejeitar registo nulo");
    check(!ps_history_filter_matches(
              NULL, &original
          ),
          "Rejeitar correspondencia com filtro nulo");
    entry = original;
    entry.points = 999;
    check(!ps_history_filter_matches(
              &filter, &entry
          ),
          "Rejeitar registo invalido");
    ps_history_filter_init(&filter);
    check(ps_history_filter_player(&filter, "Rita"),
          "Preparar demonstracao por jogador");
    count = ps_history_filter_collect(
        &history,
        &filter,
        indices,
        16
    );
    check(count == 2,
          "Encontrar duas partidas de Rita");
    check(indices[0] == 5 && indices[1] == 2,
          "Ordenar resultados filtrados");
    printf("\n===== DEMONSTRACAO DA PESQUISA =====\n");
    printf("Jogador pesquisado: %s\n", filter.player);
    printf("Partidas encontradas: %zu\n", count);
    for (i = 0; i < count; ++i) {
        const PsHistoryEntry *record =
            ps_history_at(&history, indices[i]);
        printf("\nResultado %zu\n", i + 1);
        printf("Jogador: %s\n", record->player);
        printf("Modalidade: %s\n",
               ps_history_mode_name(record->mode));
        printf("Categoria: %s\n",
               ps_category_name(record->category));
        printf("Palavra: %s\n", record->secret);
        printf("Resultado: %s\n",
               ps_history_result_name(record->result));
        printf("Pontos: %lu\n", record->points);
    }
    check(ps_history_count(&history) == 7,
          "Pesquisa preserva historico original");
    check(strcmp(history.entries[0].player, "João") == 0,
          "Pesquisa nao altera ordem original");
    check(strcmp(history.entries[0].secret, "maçã") == 0,
          "Pesquisa preserva conteudo original");
    ps_history_filter_init(&filter);
    check(ps_history_filter_count(&history, &filter) == 7,
          "Reinicializar todos os filtros");
    ps_history_free(&history);
    ps_history_free(&empty);
    check(history.entries == NULL,
          "Libertar memoria");
    printf("\n===== RESULTADOS HISTORYFILTER =====\n");
    printf("Aprovados: %u\n", passed);
    printf("Reprovados: %u\n", failed);
    return failed == 0 ? 0 : 1;
}