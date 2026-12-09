#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "dictionary.h"
#include "ui.h"
#include "style.h"
#include "accessibility.h"
#include "solo.h"
#include "solocommit.h"
#include "duosession.h"
#include "training.h"
#include "trainingcommit.h"
#include "display.h"
#include "scores.h"
#include "scoreview.h"
#include "history.h"
#include "historymenu.h"
#include "applicationguard.h"
#include "resultbuffer.h"
#include "scorefile.h"
#include "historyfile.h"
#include "pending.h"
#include "scoretransaction.h"
static PsDictionary dictionary;
static PsDisplay display;
static PsScores scores;
static PsHistory history;
static PsApplicationGuard guard;
static PsResultBuffer buffer;
int main(void)
{
    int result = EXIT_FAILURE;
    PsDictionaryReport report = {0};
    PsStartupRecoveryReport recovery = {0};
    PsApplicationGuardResult status;
#ifdef _WIN32
    DWORD attributes;
    UINT original_input_cp = GetConsoleCP();
    UINT original_output_cp = GetConsoleOutputCP();
    BOOL input_cp_ok;
    BOOL output_cp_ok;
#endif
#ifdef _WIN32
    input_cp_ok = SetConsoleCP(CP_UTF8);
    output_cp_ok = SetConsoleOutputCP(CP_UTF8);
    if (!input_cp_ok || !output_cp_ok) {
        (void)ps_style_write(stderr, PS_STYLE_WARNING, "Aviso: configuração UTF-8 não confirmada.\n");
    }
#endif
#ifdef _WIN32
    {
        DWORD input_mode;
        DWORD output_mode;
        if (GetConsoleMode(
                GetStdHandle(STD_INPUT_HANDLE),
                &input_mode) &&
            GetConsoleMode(
                GetStdHandle(STD_OUTPUT_HANDLE),
                &output_mode)) {
            (void)ps_accessibility_init();
        }
    }
#endif
    srand((unsigned int)time(NULL));
    ps_dictionary_init(&dictionary);
    ps_display_init(&display);
    ps_scores_init(&scores);
    ps_history_init(&history);
    ps_applicationguard_init(&guard);
    ps_resultbuffer_init(&buffer);
    puts("Palavra Secreta");
    puts("Inicialização da aplicação.");
    if (!ps_dictionary_load_file(
            &dictionary,
            "data/dicionario_pt.txt",
            PS_CATEGORY_GENERAL,
            &report)) {
        (void)ps_style_write(stdout, PS_STYLE_ERROR, "Não foi possível carregar o dicionário.\n");
        goto cleanup;
    }
    printf("Palavras carregadas: %zu\n", report.added);
    printf("Entradas inválidas: %zu\n", report.invalid);
    printf("Duplicados: %zu\n", report.duplicates);
    if (dictionary.count == 0 ||
        report.invalid != 0 ||
        report.duplicates != 0) {
        (void)ps_style_write(stdout, PS_STYLE_ERROR, "O dicionário não passou na validação.\n");
        goto cleanup;
    }
    printf("Modo de apresentação: %s\n",
           ps_display_name(display.mode));
#ifdef _WIN32
    if (!CreateDirectoryA("runtime", NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) {
        (void)ps_style_write(stdout, PS_STYLE_ERROR, "Não foi possível criar a pasta de dados.\n");
        goto cleanup;
    }
    attributes = GetFileAttributesA("runtime");
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        !(attributes & FILE_ATTRIBUTE_DIRECTORY) ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        (void)ps_style_write(stdout, PS_STYLE_ERROR, "Pasta de dados inválida ou insegura.\n");
        goto cleanup;
    }
#else
    (void)ps_style_write(stdout, PS_STYLE_ERROR, "Sistema operativo não suportado.\n");
    goto cleanup;
#endif
    status = ps_applicationguard_open(
        &guard,
        stdout,
        &scores,
        &history,
        PS_SESSIONLOCK_DEFAULT,
        PS_SCOREFILE_DEFAULT,
        PS_HISTORYFILE_DEFAULT,
        PS_PENDING_DEFAULT,
        PS_SCORETRANSACTION_DEFAULT,
        &recovery
    );
    if ((status != PS_APPLICATIONGUARD_READY &&
         status != PS_APPLICATIONGUARD_RECOVERED) ||
        !ps_applicationguard_is_ready(&guard)) {
        (void)ps_style_write(stdout, PS_STYLE_WARNING, "Arranque bloqueado por segurança.\n");
        goto cleanup;
    }
    (void)ps_style_write(stdout, PS_STYLE_SUCCESS, "Proteção dos dados ativa.\n");
    printf("Jogadores registados: %zu\n", scores.count);
    printf("Partidas registadas: %zu\n", history.count);
    printf("Registos migrados: %zu\n", recovery.migrated);
    printf("Transações recuperadas: %d\n",
           recovery.transaction_recovered);
    printf("Partidas pendentes recuperadas: %d\n",
           recovery.history_recovered);
    (void)ps_style_write(stdout, PS_STYLE_SUCCESS, "Inicialização concluída.\n");
    for (;;) {
        int option;
        ps_ui_main_menu(stdout);
        if (!ps_ui_read_option(stdin, stdout, PS_UI_BACK,
                               PS_UI_RETRY, &option)) {
            if (ferror(stdin) || !feof(stdin)) {
                (void)ps_style_write(stdout, PS_STYLE_ERROR, "Erro na leitura da opção.\n");
                goto cleanup;
            }
            puts("Fim de entrada. A encerrar a aplicação.");
            break;
        }
        if (option == PS_UI_BACK && buffer.occupied) {
            ps_resultbuffer_message(&buffer, stdout, PS_PENDING_DEFAULT,
                                    PS_SCORETRANSACTION_DEFAULT);
            (void)ps_style_write(stdout, PS_STYLE_WARNING, "Utilize a opção 8 antes de sair.\n");
            continue;
        }
        if (option == PS_UI_BACK) {
            puts("A encerrar a aplicação.");
            break;
        }
        switch ((PsUiMenu)option) {
        case PS_UI_HELP:
            ps_ui_help(stdout);
            break;
        case PS_UI_SOLO: {
            PsSoloSession session = {0};
            if (buffer.occupied) {
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Existe um resultado pendente.\n");
                break;
            }
            if (ps_solo_prepare(stdin, stdout,
                                &dictionary, &session)) {
                PsSoloCommitResult played = ps_solocommit_play(
                    stdin, stdout, &session, &display, &scores, &history,
                    PS_SCOREFILE_DEFAULT, PS_HISTORYFILE_DEFAULT,
                    PS_PENDING_DEFAULT, PS_SCORETRANSACTION_DEFAULT, &buffer);
                if (played == PS_SOLOCOMMIT_SAVED) {
                    (void)ps_style_write(stdout, PS_STYLE_SUCCESS, "Resultado da partida guardado.\n");
                    (void)ps_ui_information_add(stdout, "Resultado da partida guardado. ");
                } else {
                    (void)ps_style_write(stdout, PS_STYLE_WARNING, "Gravação da partida não confirmada.\n");
                    (void)ps_ui_information_add(stdout, "Gravação da partida não confirmada. ");
                }
            }
            if (ferror(stdin)) {
                goto cleanup;
            }
            break;
        }
        case PS_UI_TWO_PLAYERS: {
            PsDuoSession session = {0};
            if (buffer.occupied) {
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Existe um resultado pendente.\n");
                break;
            }
            PsDuoSessionResult played = ps_duosession_run(
                stdin, stdout, &session, &display, &scores, &history,
                PS_SCOREFILE_DEFAULT, PS_HISTORYFILE_DEFAULT,
                PS_PENDING_DEFAULT, PS_SCORETRANSACTION_DEFAULT, &buffer);
            if (ferror(stdin)) {
                goto cleanup;
            }
            if (buffer.occupied) {
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Utilize a opção 8 para recuperar o resultado.\n");
            } else if (played == PS_DUOSESSION_INVALID) {
                (void)ps_style_write(stdout, PS_STYLE_ERROR, "Não foi possível validar a sessão de dois jogadores.\n");
            } else if (played == PS_DUOSESSION_INTERRUPTED) {
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Sessão de dois jogadores interrompida.\n");
            } else if (played == PS_DUOSESSION_BLOCKED) {
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Sessão bloqueada por segurança.\n");
            }
            break;
        }
        case PS_UI_TRAINING: {
            PsSoloSession session = {0};
            if (buffer.occupied) {
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Existe um resultado pendente.\n");
                break;
            }
            if (ps_training_prepare(stdin, stdout, &dictionary, &session)) {
                PsTrainingCommitResult played = ps_trainingcommit_play(
                    stdin, stdout, &session, &display, &history,
                    PS_PENDING_DEFAULT, PS_HISTORYFILE_DEFAULT,
                    PS_SCOREFILE_DEFAULT, PS_SCORETRANSACTION_DEFAULT, &buffer);
                if (played == PS_TRAININGCOMMIT_SAVED) {
                    (void)ps_style_write(stdout, PS_STYLE_SUCCESS, "Resultado do treino guardado.\n");
                    (void)ps_ui_information_add(stdout, "Resultado do treino guardado. ");
                } else if (buffer.occupied) {
                    (void)ps_style_write(stdout, PS_STYLE_WARNING, "Utilize a opção 8 para recuperar o resultado.\n");
                    (void)ps_ui_information_add(stdout, "Utilize a opção 8 para recuperar o resultado. ");
                } else {
                    (void)ps_style_write(stdout, PS_STYLE_WARNING, "Gravação do treino não confirmada.\n");
                    (void)ps_ui_information_add(stdout, "Gravação do treino não confirmada. ");
                }
            }
            if (ferror(stdin)) {
                goto cleanup;
            }
            break;
        }
        case PS_UI_SCORES:
            if (buffer.occupied) {
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Consulta de classificações bloqueada: existe um resultado pendente.\n");
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Utilize a opção 8 para recuperar o resultado.\n");
                break;
            }
            if (!ps_scoreview_menu(stdin, stdout, &scores, &display)) {
                (void)ps_style_write(stdout, PS_STYLE_ERROR, "Não foi possível consultar as classificações.\n");
            }
            if (ferror(stdin)) {
                goto cleanup;
            }
            break;
        case PS_UI_HISTORY:
            if (buffer.occupied) {
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Consulta do histórico bloqueada: existe um resultado pendente.\n");
                (void)ps_style_write(stdout, PS_STYLE_WARNING, "Utilize a opção 8 para recuperar o resultado.\n");
                break;
            }
            if (!ps_historymenu_run(stdin, stdout, &history, &display)) {
                (void)ps_style_write(stdout, PS_STYLE_ERROR, "Não foi possível consultar o histórico.\n");
            }
            if (ferror(stdin)) {
                goto cleanup;
            }
            break;
        case PS_UI_DISPLAY:
            ps_display_configure(stdin, stdout, &display);
            if (ferror(stdin)) {
                goto cleanup;
            }
            break;
        case PS_UI_RETRY:
            if (buffer.occupied) {
                ps_resultbuffer_retry(&buffer, stdout, &scores, &history,
                    PS_SCOREFILE_DEFAULT, PS_HISTORYFILE_DEFAULT,
                    PS_PENDING_DEFAULT, PS_SCORETRANSACTION_DEFAULT);
            } else {
                puts("Não existe resultado em memória por recuperar.");
            }
            break;
        default:
            (void)ps_style_write(stdout, PS_STYLE_ERROR, "Opção inesperada.\n");
            goto cleanup;
        }
    }
    result = EXIT_SUCCESS;
cleanup:
    if (buffer.occupied) {
        if (ps_applicationguard_is_ready(&guard)) {
            (void)ps_style_write(stdout, PS_STYLE_WARNING, "A tentar recuperar o resultado antes do encerramento.\n");
            if (ps_resultbuffer_retry(
                    &buffer, stdout, &scores, &history,
                    PS_SCOREFILE_DEFAULT,
                    PS_HISTORYFILE_DEFAULT,
                    PS_PENDING_DEFAULT,
                    PS_SCORETRANSACTION_DEFAULT)) {
                (void)ps_style_write(stdout, PS_STYLE_SUCCESS, "Resultado recuperado antes do encerramento.\n");
            }
        } else {
            (void)ps_style_write(stderr, PS_STYLE_WARNING, "Recuperação final bloqueada: acesso exclusivo indisponível.\n");
        }
        if (buffer.occupied) {
            ps_resultbuffer_message(
                &buffer, stdout,
                PS_PENDING_DEFAULT,
                PS_SCORETRANSACTION_DEFAULT);
            (void)ps_style_write(stderr, PS_STYLE_WARNING, "Aviso: encerramento com resultado por guardar; dados apenas em memória podem perder-se.\n");
            result = EXIT_FAILURE;
        }
    }
    if (ps_sessionlock_is_held(&guard.lock)) {
        if (ps_applicationguard_close(&guard) !=
            PS_APPLICATIONGUARD_CLOSED) {
            (void)ps_style_write(stdout, PS_STYLE_ERROR, "Erro ao libertar o acesso exclusivo.\n");
            result = EXIT_FAILURE;
        } else {
            (void)ps_style_write(stdout, PS_STYLE_SUCCESS, "Recursos de acesso exclusivo libertados.\n");
        }
    }
    ps_history_free(&history);
    ps_dictionary_free(&dictionary);
    fflush(stdout);
    fflush(stderr);
#ifdef _WIN32
    if (original_input_cp != 0 &&
        !SetConsoleCP(original_input_cp)) {
        (void)ps_style_write(stderr, PS_STYLE_WARNING, "Aviso: falha ao restaurar a entrada da consola.\n");
        result = EXIT_FAILURE;
    }
    if (original_output_cp != 0 &&
        !SetConsoleOutputCP(original_output_cp)) {
        (void)ps_style_write(stderr, PS_STYLE_WARNING, "Aviso: falha ao restaurar a saida da consola.\n");
        result = EXIT_FAILURE;
    }
#endif
    ps_accessibility_shutdown();
    return result;
}