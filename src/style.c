#include "style.h"
#include <stdarg.h>
#include <stdlib.h>
#if defined(_WIN32) && !defined(PS_STYLE_FORCE_GENERIC)
#include <windows.h>
#include <io.h>
#include <stdint.h>
#endif
static bool style_enabled = true;
void ps_style_set_enabled(bool enabled)
{
    style_enabled = enabled;
}
bool ps_style_is_enabled(void)
{
    const char *no_colour = getenv("NO_COLOR");
    return style_enabled &&
           !(no_colour && no_colour[0] != '\0');
}
bool ps_style_is_valid(PsStyle style)
{
    switch (style) {
        case PS_STYLE_NORMAL:
        case PS_STYLE_TITLE:
        case PS_STYLE_SUCCESS:
        case PS_STYLE_ERROR:
        case PS_STYLE_WARNING:
            return true;
        default:
            return false;
    }
}
#if defined(_WIN32) && !defined(PS_STYLE_FORCE_GENERIC)
static bool style_console_info(
    FILE *output,
    HANDLE *handle,
    CONSOLE_SCREEN_BUFFER_INFO *info
)
{
    int descriptor;
    intptr_t native_handle;
    HANDLE console;
    if (!output || !handle || !info) {
        return false;
    }
    if (output != stdout && output != stderr) {
        return false;
    }
    descriptor = _fileno(output);
    if (descriptor < 0) {
        return false;
    }
    native_handle = _get_osfhandle(descriptor);
    if (native_handle == (intptr_t)-1 ||
        native_handle == (intptr_t)-2) {
        return false;
    }
    console = (HANDLE)native_handle;
    if (!console || console == INVALID_HANDLE_VALUE) {
        return false;
    }
    if (!GetConsoleScreenBufferInfo(console, info)) {
        return false;
    }
    *handle = console;
    return true;
}
static WORD style_foreground(PsStyle style)
{
    switch (style) {
        case PS_STYLE_TITLE:
            return FOREGROUND_GREEN |
                   FOREGROUND_BLUE |
                   FOREGROUND_INTENSITY;
        case PS_STYLE_SUCCESS:
            return FOREGROUND_GREEN |
                   FOREGROUND_INTENSITY;
        case PS_STYLE_ERROR:
            return FOREGROUND_RED |
                   FOREGROUND_INTENSITY;
        case PS_STYLE_WARNING:
            return FOREGROUND_RED |
                   FOREGROUND_GREEN |
                   FOREGROUND_INTENSITY;
        default:
            return 0;
    }
}
#endif
bool ps_style_can_colour(FILE *output)
{
    if (!output || !ps_style_is_enabled()) {
        return false;
    }
#if defined(_WIN32) && !defined(PS_STYLE_FORCE_GENERIC)
    HANDLE handle;
    CONSOLE_SCREEN_BUFFER_INFO info;
    return style_console_info(
        output,
        &handle,
        &info
    );
#else
    return false;
#endif
}
static int style_vprintf(
    FILE *output,
    PsStyle style,
    const char *format,
    va_list arguments
)
{
    if (!output || !format) {
        return -1;
    }
    if (!ps_style_is_valid(style)) {
        return -1;
    }
#if defined(_WIN32) && !defined(PS_STYLE_FORCE_GENERIC)
    if (style != PS_STYLE_NORMAL &&
        ps_style_is_enabled()) {
        HANDLE handle;
        CONSOLE_SCREEN_BUFFER_INFO info;
        if (style_console_info(
                output,
                &handle,
                &info)) {
            const WORD foreground_mask =
                FOREGROUND_RED |
                FOREGROUND_GREEN |
                FOREGROUND_BLUE |
                FOREGROUND_INTENSITY;
            const WORD background_mask =
                BACKGROUND_RED |
                BACKGROUND_GREEN |
                BACKGROUND_BLUE |
                BACKGROUND_INTENSITY;
            const WORD original =
                info.wAttributes;
            const WORD background =
                (WORD)((original & background_mask) >> 4);
            const WORD foreground =
                style_foreground(style);
            /*
             * Avoid applying colours on light backgrounds,
             * reversed attributes or identical colour indices.
             * Keep the original terminal appearance instead.
             */
            if ((original & BACKGROUND_INTENSITY) == 0 &&
                (original & COMMON_LVB_REVERSE_VIDEO) == 0 &&
                background != foreground) {
                const WORD attributes = (WORD)(
                    (original & ~foreground_mask) |
                    foreground
                );
                /*
                 * Flush previous text before changing colours.
                 */
                if (fflush(output) == EOF) {
                    return -1;
                }
                if (SetConsoleTextAttribute(
                        handle,
                        attributes)) {
                    int result = vfprintf(
                        output,
                        format,
                        arguments
                    );
                    int flush_result = fflush(output);
                    BOOL restored =
                        SetConsoleTextAttribute(
                            handle,
                            original
                        );
                    if (result < 0 ||
                        flush_result == EOF ||
                        !restored) {
                        return -1;
                    }
                    return result;
                }
            }
        }
    }
#endif
    /*
     * Plain text fallback.
     * No ANSI escape sequences are generated.
     */
    return vfprintf(
        output,
        format,
        arguments
    );
}
int ps_style_printf(
    FILE *output,
    PsStyle style,
    const char *format,
    ...
)
{
    int result;
    va_list arguments;
    if (!output || !format ||
        !ps_style_is_valid(style)) {
        return -1;
    }
    va_start(arguments, format);
    result = style_vprintf(
        output,
        style,
        format,
        arguments
    );
    va_end(arguments);
    return result;
}
int ps_style_write(
    FILE *output,
    PsStyle style,
    const char *text
)
{
    if (!text) {
        return -1;
    }
    return ps_style_printf(
        output,
        style,
        "%s",
        text
    );
}
