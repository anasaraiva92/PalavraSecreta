#include "ui.h"
#include "input.h"
#include "accessibility.h"
#include "style.h"
#define PS_UI_MENU_SPEECH_CAPACITY 4096
#define PS_UI_INFORMATION_CAPACITY 16384
static char ps_ui_information[PS_UI_INFORMATION_CAPACITY];
static size_t ps_ui_information_used = 0;
void ps_ui_information_clear(void)
{
    ps_ui_information_used = 0;
    ps_ui_information[0] = '\0';
}
int ps_ui_information_add(
    FILE *output,
    const char *text
)
{
    size_t length = 0;
    if (output != stdout || !text ||
        !ps_accessibility_available()) {
        return 0;
    }
    while (text[length] != '\0') {
        length++;
    }
    if (length == 0) {
        return 1;
    }
    if (length >= sizeof(ps_ui_information) -
                  ps_ui_information_used) {
        return 0;
    }
    for (size_t i = 0; i < length; i++) {
        ps_ui_information[
            ps_ui_information_used++
        ] = text[i];
    }
    ps_ui_information[
        ps_ui_information_used
    ] = '\0';
    return 1;
}
void ps_ui_information_flush(FILE *output)
{
    if (output == stdout &&
        ps_ui_information_used > 0 &&
        ps_accessibility_available()) {
        (void)ps_accessibility_cancel();
        (void)ps_accessibility_speak(
            ps_ui_information
        );
    }
    ps_ui_information_clear();
}
static char ps_ui_menu_speech[PS_UI_MENU_SPEECH_CAPACITY];
static size_t ps_ui_menu_used = 0;
static void ps_ui_menu_clear(void)
{
    ps_ui_menu_used = 0;
    ps_ui_menu_speech[0] = '\0';
}
static void ps_ui_menu_append(const char *text)
{
    size_t i = 0;
    if (!text) {
        return;
    }
    while (text[i] != '\0' &&
           ps_ui_menu_used + 1 <
               sizeof(ps_ui_menu_speech)) {
        ps_ui_menu_speech[ps_ui_menu_used++] = text[i++];
    }
    ps_ui_menu_speech[ps_ui_menu_used] = '\0';
}
void ps_ui_menu_begin(
    FILE *output,
    const char *title
)
{
    ps_ui_menu_clear();
    if (output == stdout) {
        ps_ui_menu_append(title);
    }
}
void ps_ui_menu_add(
    FILE *output,
    int option,
    const char *description
)
{
    char prefix[40];
    if (output != stdout ||
        ps_ui_menu_used == 0) {
        return;
    }
    (void)snprintf(
        prefix,
        sizeof(prefix),
        "Opção %d. ",
        option
    );
    ps_ui_menu_append(prefix);
    ps_ui_menu_append(description);
    ps_ui_menu_append(". ");
}
static int ps_ui_menu_active(
    FILE *input,
    FILE *output
)
{
    return input == stdin &&
           output == stdout &&
           ps_ui_menu_used > 0 &&
           ps_accessibility_available();
}
static void ps_ui_menu_announce(void)
{
    static char combined[
        PS_UI_INFORMATION_CAPACITY +
        PS_UI_MENU_SPEECH_CAPACITY + 2
    ];
    if (ps_ui_menu_used > 0) {
        (void)ps_accessibility_cancel();
        if (ps_ui_information_used > 0) {
            int length = snprintf(
                combined,
                sizeof(combined),
                "%s %s",
                ps_ui_information,
                ps_ui_menu_speech
            );
            if (length > 0 &&
                (size_t)length < sizeof(combined)) {
                (void)ps_accessibility_speak(
                    combined
                );
            } else {
                (void)ps_accessibility_speak(
                    ps_ui_menu_speech
                );
            }
            ps_ui_information_clear();
        } else {
            (void)ps_accessibility_speak(
                ps_ui_menu_speech
            );
        }
    }
}
void ps_ui_menu_finish(void)
{
    if (ps_ui_menu_used > 0) {
        ps_ui_menu_append(
            "Escolhe uma opção. "
            "Escreve R e carrega em Enter "
            "para repetir o menu."
        );
    }
}
void ps_ui_main_menu(FILE *output)
{
    if (!output) return;
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "\nPalavra Secreta\n"
    );
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "Menu principal\n"
    );
    ps_ui_menu_begin(
        output,
        "Palavra Secreta. Menu principal. "
    );
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "\nJOGAR\n"
    );
    if (output == stdout) {
        ps_ui_menu_append("Jogar. ");
    }
    fprintf(output, "1. Jogar individualmente\n");
    ps_ui_menu_add(output, 1, "Jogar individualmente");
    fprintf(output, "2. Jogar com dois jogadores\n");
    ps_ui_menu_add(output, 2, "Jogar com dois jogadores");
    fprintf(output, "3. Modo de treino\n");
    ps_ui_menu_add(output, 3, "Modo de treino");
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "\nCONSULTAR\n"
    );
    if (output == stdout) {
        ps_ui_menu_append("Consultar. ");
    }
    fprintf(output, "4. Consultar classificações\n");
    ps_ui_menu_add(output, 4, "Consultar classificações");
    fprintf(output, "5. Consultar histórico\n");
    ps_ui_menu_add(output, 5, "Consultar histórico");
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "\nCONFIGURAÇÃO E APOIO\n"
    );
    if (output == stdout) {
        ps_ui_menu_append("Configuração e apoio. ");
    }
    fprintf(output, "6. Ajuda e instruções\n");
    ps_ui_menu_add(output, 6, "Ajuda e instruções");
    fprintf(output, "7. Configurar apresentação\n");
    ps_ui_menu_add(output, 7, "Configurar apresentação");
    fprintf(output, "8. Recuperar resultado pendente\n");
    ps_ui_menu_add(output, 8, "Recuperar resultado pendente");
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "\nNAVEGAÇÃO\n"
    );
    if (output == stdout) {
        ps_ui_menu_append("Navegação. ");
    }
    fprintf(output, "0. Sair da aplicação\n");
    ps_ui_menu_add(output, 0, "Sair da aplicação");
    if (ps_ui_menu_active(stdin, output)) {
        fprintf(output, "R. Repetir menu\n");
    }
    fprintf(output, "\n");
    ps_ui_menu_finish();
}
void ps_ui_category_menu(FILE *output)
{
    if (!output) return;
    ps_style_write(output, PS_STYLE_TITLE, "\nCategorias temáticas\n");
    ps_ui_menu_begin(
        output,
        "Categorias temáticas. "
    );
    fprintf(output, "0. Todas as categorias\n");
    ps_ui_menu_add(
        output, 0, "Todas as categorias"
    );
    for (int i = 1; i < PS_CATEGORY_COUNT; i++) {
        const char *name =
            ps_category_name((PsCategory)i);
        fprintf(output, "%d. %s\n", i, name);
        ps_ui_menu_add(output, i, name);
    }
    ps_ui_menu_add(
        output,
        PS_CATEGORY_COUNT,
        "Voltar ao menu principal"
    );
    if (ps_ui_menu_active(stdin, output)) {
        fprintf(output, "R. Repetir menu\n");
    }
    ps_ui_menu_finish();
}
void ps_ui_difficulty_menu(FILE *output)
{
    if (!output) return;
    ps_style_write(output, PS_STYLE_TITLE, "\nNíveis de dificuldade\n");
    ps_ui_menu_begin(
        output,
        "Níveis de dificuldade. "
    );
    fprintf(output, "1. Fácil: 4 a 6 letras\n");
    ps_ui_menu_add(
        output, 1, "Fácil. 4 a 6 letras"
    );
    fprintf(output, "2. Médio: 7 a 9 letras\n");
    ps_ui_menu_add(
        output, 2, "Médio. 7 a 9 letras"
    );
    fprintf(output, "3. Difícil: 10 a 64 letras\n");
    ps_ui_menu_add(
        output, 3, "Difícil. 10 a 64 letras"
    );
    fprintf(output, "0. Voltar\n");
    ps_ui_menu_add(output, 0, "Voltar");
    if (ps_ui_menu_active(stdin, output)) {
        fprintf(output, "R. Repetir menu\n");
    }
    ps_ui_menu_finish();
}
void ps_ui_help(FILE *output)
{
    if (!output) return;
    ps_style_write(output, PS_STYLE_TITLE, "\nInstruções do jogo\n");
    ps_style_write(output, PS_STYLE_TITLE, "PALAVRA SECRETA\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n1. Objetivo do jogo\n");
    fprintf(output, "O objetivo é descobrir a palavra secreta.\n");
    fprintf(output, "Podes tentar letras ou escrever a palavra completa.\n");
    fprintf(output, "Ganhas quando descobres todas as letras ou acertas na palavra completa.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n2. Navegação\n");
    fprintf(output, "Escolhe uma opção numérica e carrega em Enter.\n");
    fprintf(output, "Todas as funcionalidades podem ser utilizadas através do teclado.\n");
    fprintf(output, "Não é necessário utilizar o rato.\n");
    fprintf(output, "O jogo suporta letras portuguesas com acentos.\n");
    fprintf(output, "As letras acentuadas são diferentes das letras não acentuadas.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n3. Modalidades de jogo\n");
    ps_style_write(output, PS_STYLE_TITLE, "\nModo individual:\n");
    fprintf(output, "O computador escolhe uma palavra de acordo com a categoria e a dificuldade selecionadas.\n");
    fprintf(output, "Podes escolher uma categoria e dificuldade.\n");
    fprintf(output, "Descobre a palavra antes de esgotares os erros permitidos.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\nModo de dois jogadores:\n");
    fprintf(output, "Um jogador escolhe a palavra secreta e o outro tenta descobri-la.\n");
    fprintf(output, "Os jogadores devem utilizar nomes diferentes.\n");
    fprintf(output, "Se o jogador que tenta descobrir a palavra conseguir fazê-lo, ganha a partida.\n");
    fprintf(output, "Se esgotar os erros permitidos, ganha o jogador que escolheu a palavra.\n");
    fprintf(output, "Os papéis são alternados entre partidas.\n");
    fprintf(output, "Durante a introdução da palavra secreta, garante que o outro jogador não consegue vê-la nem ouvi-la através de um leitor de ecrã.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\nModo de treino:\n");
    fprintf(output, "Podes praticar sem limite de erros e sem pressão competitiva.\n");
    fprintf(output, "Os resultados são registados no histórico, mas não atribuem pontos para a classificação geral.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n4. Níveis de dificuldade\n");
    fprintf(output, "Fácil: palavras de 4 a 6 letras, 5 erros permitidos e 3 pistas.\n");
    fprintf(output, "Médio: palavras de 7 a 9 letras, 6 erros permitidos e 2 pistas.\n");
    fprintf(output, "Difícil: palavras de 10 a 64 letras, 7 erros permitidos e 1 pista.\n");
    fprintf(output, "Os limites de erros e pistas indicados aplicam-se às modalidades competitivas.\n");
    fprintf(output, "No modo de treino, não existe limite de erros.\n");
    fprintf(output, "O número inicial de pistas no treino corresponde ao comprimento da palavra.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n5. Tentativas\n");
    fprintf(output, "Uma letra correta revela todas as suas ocorrências na palavra.\n");
    fprintf(output, "Uma letra incorreta acrescenta um erro.\n");
    fprintf(output, "Repetir uma letra anteriormente tentada não acrescenta erros nem tentativas.\n");
    fprintf(output, "Também podes tentar descobrir a palavra completa.\n");
    fprintf(output, "Uma resposta válida, mas incorreta, acrescenta um erro.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n6. Pistas\n");
    fprintf(output, "Uma pista revela a primeira letra ainda oculta e todas as suas ocorrências.\n");
    fprintf(output, "Utilizar uma pista não acrescenta erros nem tentativas.\n");
    fprintf(output, "Cada pista utilizada reduz o número de pistas disponíveis.\n");
    fprintf(output, "Uma pista pode permitir completar a palavra e ganhar a partida.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n7. Pontuação\n");
    fprintf(output, "Cada vitória competitiva atribui 10 pontos ao vencedor.\n");
    fprintf(output, "As partidas abandonadas e as partidas de treino não atribuem pontos.\n");
    fprintf(output, "A opção 4 do menu principal permite consultar a classificação geral e a pontuação individual.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n8. Histórico\n");
    fprintf(output, "A opção 5 do menu principal permite consultar as partidas registadas.\n");
    fprintf(output, "Podes pesquisar jogadores, aplicar filtros, alterar a ordem e consultar os detalhes de cada partida.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n9. Acessibilidade e apresentação\n");
    fprintf(output, "A informação é apresentada através de texto.\n");
    fprintf(output, "O jogo disponibiliza três modos de apresentação.\n");
    fprintf(output, "Modo visual: apresenta o desenho do boneco e a representação visual da palavra.\n");
    fprintf(output, "Modo acessível: apresenta descrições textuais adequadas à utilização de leitores de ecrã.\n");
    fprintf(output, "Modo combinado: apresenta os elementos visuais e as descrições acessíveis.\n");
    fprintf(output, "O modo combinado é selecionado por predefinição quando a aplicação inicia.\n");
    fprintf(output, "Podes alterar a apresentação através da opção 7 do menu principal ou durante uma partida.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n10. Consulta e abandono de partidas\n");
    fprintf(output, "Durante uma partida, podes consultar o estado, as letras tentadas e as instruções sem gastar tentativas.\n");
    fprintf(output, "Para abandonar uma partida, escolhe a opção 0 e confirma a tua decisão.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n11. Recuperação de resultados\n");
    fprintf(output, "Se existir um resultado pendente, utiliza a opção 8 do menu principal para tentar recuperá-lo.\n");
    ps_style_write(output, PS_STYLE_TITLE, "\n12. Encerramento\n");
    fprintf(output, "Para sair da aplicação em segurança, escolhe a opção 0 do menu principal.\n");
    fprintf(output, "Respeita eventuais avisos relativos a resultados pendentes.\n");
    fprintf(output, "\nBom jogo!\n");
    fprintf(output, "Fim das instruções do jogo.\n");
}
int ps_ui_read_option(
    FILE *input,
    FILE *output,
    int minimum,
    int maximum,
    int *option
)
{
    char buffer[128];
    int announce = 1;
    if (!input || !output || !option ||
        minimum > maximum) {
        ps_ui_menu_clear();
        ps_ui_information_clear();
        return 0;
    }
    for (;;) {
        fprintf(output, "Escolhe uma opção: ");
        fflush(output);
        if (announce) {
            if (ps_ui_menu_active(input, output)) {
                ps_ui_menu_announce();
            } else if (input == stdin &&
                       output == stdout) {
                ps_ui_information_flush(output);
            } else {
                ps_ui_information_clear();
            }
        }
        announce = 0;
        PsInputResult result = ps_read_line(
            input, buffer, sizeof(buffer)
        );
        if (result == PS_INPUT_EOF ||
            result == PS_INPUT_ERROR) {
            if (ps_ui_menu_active(input, output)) {
                (void)ps_accessibility_cancel();
            }
            ps_ui_menu_clear();
            ps_ui_information_clear();
            return 0;
        }
        if (result == PS_INPUT_OK) {
            ps_trim(buffer);
            if (ps_ui_menu_active(input, output) &&
                (buffer[0] == 'r' ||
                 buffer[0] == 'R') &&
                buffer[1] == '\0') {
                announce = 1;
                continue;
            }
            if (ps_parse_int(
                    buffer,
                    minimum,
                    maximum,
                    option)) {
                if (ps_ui_menu_active(input, output)) {
                    (void)ps_accessibility_cancel();
                }
                ps_ui_menu_clear();
                return 1;
            }
        }
        fprintf(
            output,
            "Opção inválida. Introduz um número entre %d e %d.\n",
            minimum,
            maximum
        );
        if (ps_ui_menu_active(input, output)) {
            char message[256];
            (void)snprintf(
                message,
                sizeof(message),
                "Opção inválida. Introduz um número "
                "entre %d e %d. "
                "Escreve R e carrega em Enter "
                "para repetir o menu.",
                minimum,
                maximum
            );
            (void)ps_accessibility_cancel();
            (void)ps_accessibility_speak(message);
        }
    }
}
int ps_ui_read_name(
    FILE *input,
    FILE *output,
    char *name,
    size_t capacity
)
{
    if (!input || !output || !name || capacity < 2) {
        return 0;
    }
    for (;;) {
        fprintf(output, "Nome do jogador: ");
        fflush(output);
        PsInputResult result = ps_read_line(
            input, name, capacity
        );
        if (result == PS_INPUT_EOF ||
            result == PS_INPUT_ERROR) {
            name[0] = '\0';
            return 0;
        }
        if (result == PS_INPUT_OK) {
            ps_trim(name);
            if (ps_validate_name(name)) {
                return 1;
            }
        }
        fprintf(
            output,
            "Nome inválido. Introduz novamente o nome.\n"
        );
    }
}