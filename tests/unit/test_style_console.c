#include "style.h"
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
static unsigned int passed, failed;
static FILE *report;
static HANDLE console;
static void check(int ok, const char *label) {
    fprintf(report, "%s: %s\n", ok ? "PASS" : "FAIL", label);
    fflush(report);
    if (ok) ++passed; else ++failed;
}
static void scenario(const char *label, PsStyle style, WORD original, WORD expected, int enabled) {
    COORD position = {0, 0};
    CONSOLE_SCREEN_BUFFER_INFO info;
    WORD attributes[3] = {0};
    char text[4] = {0};
    DWORD count = 0;
    int i;
    fprintf(report, "===== %s =====\n", label);
    ps_style_set_enabled(enabled != 0);
    check(SetConsoleTextAttribute(console, original) != 0, "Definir atributos iniciais");
    check(SetConsoleCursorPosition(console, position) != 0, "Posicionar cursor");
    check(ps_style_write(stdout, style, "ABC") == 3, "Escrever tres caracteres");
    check(fflush(stdout) == 0, "Confirmar escrita");
    check(GetConsoleScreenBufferInfo(console, &info) != 0, "Consultar atributos finais");
    check(info.wAttributes == original, "Restaurar atributos originais");
    check(ReadConsoleOutputAttribute(console, attributes, 3, position, &count) && count == 3, "Ler atributos dos caracteres");
    for (i = 0; i < 3; ++i) {
        fprintf(report, "Caractere %d: atributo esperado=%u encontrado=%u\n", i+1, (unsigned)expected, (unsigned)attributes[i]);
        check(attributes[i] == expected, "Atributo aplicado corretamente");
        check((attributes[i] & 0x00F0) == (original & 0x00F0), "Preservar fundo");
    }
    count = 0;
    check(ReadConsoleOutputCharacterA(console, text, 3, position, &count) && count == 3, "Ler texto escrito");
    check(text[0] == 65 && text[1] == 66 && text[2] == 67, "Preservar texto ABC");
}
int main(void) {
    int descriptor;
    WORD normal = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    WORD title = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    WORD success = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    WORD error = FOREGROUND_RED | FOREGROUND_INTENSITY;
    WORD warning = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    WORD background = BACKGROUND_BLUE;
    WORD light = BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY;
    WORD reversed = COMMON_LVB_REVERSE_VIDEO;
    WORD same = BACKGROUND_GREEN | BACKGROUND_INTENSITY;
    report = fopen("console_results.txt", "wb");
    if (!report) return 2;
    if (!GetConsoleWindow() && !AllocConsole()) {
        fprintf(report, "FAIL: Consola Windows indisponivel\n");
        fclose(report); return 2;
    }
    console = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
    check(console != INVALID_HANDLE_VALUE, "Criar buffer independente");
    if (console == INVALID_HANDLE_VALUE) { fclose(report); return 2; }
    descriptor = _open_osfhandle((intptr_t)console, _O_WRONLY | _O_BINARY);
    check(descriptor >= 0, "Associar descritor ao buffer");
    if (descriptor < 0) { CloseHandle(console); fclose(report); return 2; }
    if (!freopen("NUL", "wb", stdout)) { fclose(report); return 2; }
    check(_dup2(descriptor, _fileno(stdout)) == 0, "Associar stdout ao buffer");
    setvbuf(stdout, NULL, _IONBF, 0);
    ps_style_set_enabled(true);
    check(_putenv("NO_COLOR=") == 0, "Remover NO_COLOR apenas neste processo");
    check(ps_style_can_colour(stdout), "Reconhecer consola nativa");
    scenario("NORMAL", PS_STYLE_NORMAL, normal, normal, 1);
    scenario("TITLE", PS_STYLE_TITLE, normal, title, 1);
    scenario("SUCCESS", PS_STYLE_SUCCESS, normal, success, 1);
    scenario("ERROR", PS_STYLE_ERROR, normal, error, 1);
    scenario("WARNING", PS_STYLE_WARNING, normal, warning, 1);
    scenario("FUNDO AZUL", PS_STYLE_SUCCESS, normal | background, success | background, 1);
    scenario("CORES DESATIVADAS", PS_STYLE_ERROR, normal, normal, 0);
    scenario("FUNDO CLARO", PS_STYLE_ERROR, normal | light, normal | light, 1);
    scenario("VIDEO INVERTIDO", PS_STYLE_TITLE, normal | reversed, normal | reversed, 1);
    scenario("COR IGUAL AO FUNDO", PS_STYLE_SUCCESS, normal | same, normal | same, 1);
    check(_putenv("NO_COLOR=1") == 0, "Definir NO_COLOR");
    check(!ps_style_is_enabled(), "NO_COLOR tem prioridade");
    check(!ps_style_can_colour(stdout), "Cores indisponiveis com NO_COLOR");
    scenario("NO_COLOR", PS_STYLE_WARNING, normal, normal, 1);
    check(_putenv("NO_COLOR=0") == 0, "Definir NO_COLOR igual a zero");
    scenario("NO_COLOR ZERO", PS_STYLE_TITLE, normal, normal, 1);
    check(_putenv("NO_COLOR=") == 0, "Remover NO_COLOR");
    check(ps_style_is_enabled(), "Recuperar preferencia de cores");
    scenario("RECUPERACAO", PS_STYLE_SUCCESS, normal, success, 1);
    fflush(stdout);
    fclose(stdout);
    _close(descriptor);
    fprintf(report, "Aprovados: %u\nReprovados: %u\n", passed, failed);
    fclose(report);
    return failed ? 1 : 0;
}
