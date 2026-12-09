#include "style.h"
#include <string.h>
#include <limits.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#endif
#include "secret.h"
#include "input.h"
#include "unicode.h"
static int valid_limits(
    size_t minimum,
    size_t maximum
)
{
    return minimum >= 1 &&
           maximum >= minimum &&
           maximum <= PS_SECRET_MAX_LETTERS;
}
int ps_secret_validate(
    const char *secret,
    size_t minimum,
    size_t maximum
)
{
    if (!secret ||
        !valid_limits(minimum, maximum)) {
        return 0;
    }
    return ps_validate_secret(
        secret, minimum, maximum
    );
}
#ifdef _WIN32
static PsInputResult read_windows_secret(
    HANDLE handle,
    DWORD original_mode,
    char *buffer,
    size_t capacity
)
{
    WCHAR wide[512] = {0};
    size_t used = 0;
    int overflow = 0;
    PsInputResult result = PS_INPUT_ERROR;
    DWORD private_mode =
        (original_mode |
         ENABLE_LINE_INPUT |
         ENABLE_PROCESSED_INPUT)
        & ~ENABLE_ECHO_INPUT;
    if (!SetConsoleMode(handle, private_mode)) {
        return PS_INPUT_ERROR;
    }
    for (;;) {
        WCHAR chunk[128];
        DWORD received = 0;
        if (!ReadConsoleW(
                handle,
                chunk,
                128,
                &received,
                NULL)) {
            result = PS_INPUT_ERROR;
            break;
        }
        if (received == 0) {
            result = PS_INPUT_EOF;
            break;
        }
        int finished = 0;
        for (DWORD i = 0; i < received; i++) {
            if (chunk[i] == L'\r' ||
                chunk[i] == L'\n') {
                finished = 1;
                break;
            }
            if (used < 511) {
                wide[used++] = chunk[i];
            } else {
                overflow = 1;
            }
        }
        SecureZeroMemory(chunk, sizeof(chunk));
        if (finished) {
            if (overflow) {
                result = PS_INPUT_TOO_LONG;
                break;
            }
            wide[used] = L'\0';
            if (capacity > INT_MAX) {
                result = PS_INPUT_ERROR;
                break;
            }
            int converted = WideCharToMultiByte(
                CP_UTF8,
                WC_ERR_INVALID_CHARS,
                wide,
                -1,
                buffer,
                (int)capacity,
                NULL,
                NULL
            );
            if (converted == 0) {
                result =
                    GetLastError() ==
                    ERROR_INSUFFICIENT_BUFFER
                    ? PS_INPUT_TOO_LONG
                    : PS_INPUT_INVALID;
            } else {
                result = PS_INPUT_OK;
            }
            break;
        }
    }
    SecureZeroMemory(wide, sizeof(wide));
    if (!SetConsoleMode(handle, original_mode)) {
        result = PS_INPUT_ERROR;
    }
    if (result != PS_INPUT_OK) {
        buffer[0] = '\0';
    }
    return result;
}
#endif
static PsInputResult read_private_line(
    FILE *input,
    FILE *output,
    char *buffer,
    size_t capacity
)
{
#ifdef _WIN32
    int descriptor = _fileno(input);
    if (descriptor >= 0) {
        intptr_t raw = _get_osfhandle(descriptor);
        if (raw != -1) {
            HANDLE handle = (HANDLE)raw;
            DWORD mode;
            if (GetConsoleMode(handle, &mode)) {
                PsInputResult result =
                    read_windows_secret(
                        handle,
                        mode,
                        buffer,
                        capacity
                    );
                fprintf(output, "\n");
                return result;
            }
            if (_isatty(descriptor)) {
                return PS_INPUT_ERROR;
            }
        }
    }
#else
    if (input == stdin) {
        return PS_INPUT_ERROR;
    }
#endif
    /*
     * Entrada redirecionada para testes automatizados.
     * O modulo nunca escreve o segredo na saida.
     */
    return ps_read_line(
        input, buffer, capacity
    );
}
int ps_secret_read(
    FILE *input,
    FILE *output,
    char *secret,
    size_t capacity,
    size_t minimum,
    size_t maximum
)
{
    if (secret && capacity > 0) {
        secret[0] = '\0';
    }
    if (!input || !output || !secret ||
        capacity < 2 ||
        !valid_limits(minimum, maximum)) {
        return 0;
    }
    char temporary[PS_SECRET_CAPACITY];
    for (;;) {
        memset(
            temporary, 0, sizeof(temporary)
        );
        fprintf(
            output,
            "Introduz uma palavra secreta "
            "com %zu a %zu letras: ",
            minimum,
            maximum
        );
        fflush(output);
        PsInputResult result =
            read_private_line(
                input,
                output,
                temporary,
                sizeof(temporary)
            );
        if (result == PS_INPUT_EOF ||
            result == PS_INPUT_ERROR) {
            memset(
                temporary, 0, sizeof(temporary)
            );
            ps_style_write(output, PS_STYLE_WARNING, "Introdução da palavra cancelada "
                "ou indisponível.\n");
            return 0;
        }
        if (result == PS_INPUT_OK) {
            ps_trim(temporary);
            if (ps_secret_validate(
                    temporary,
                    minimum,
                    maximum) &&
                ps_utf8_lower(
                    temporary,
                    secret,
                    capacity)) {
                memset(
                    temporary, 0, sizeof(temporary)
                );
                ps_style_write(output, PS_STYLE_SUCCESS, "Palavra secreta aceite.\n");
                return 1;
            }
        }
        secret[0] = '\0';
        memset(
            temporary, 0, sizeof(temporary)
        );
        ps_style_write(output, PS_STYLE_WARNING, "Palavra inválida. "
            "Utiliza apenas letras e respeita "
            "o comprimento indicado.\n");
    }
}