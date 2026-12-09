#ifndef PS_STYLE_H
#define PS_STYLE_H
#include <stdbool.h>
#include <stdio.h>
typedef enum {
    PS_STYLE_NORMAL = 0,
    PS_STYLE_TITLE = 1,
    PS_STYLE_SUCCESS = 2,
    PS_STYLE_ERROR = 3,
    PS_STYLE_WARNING = 4
} PsStyle;
/*
 * Enables or disables the use of terminal colours.
 * NO_COLOR takes precedence over this preference.
 */
void ps_style_set_enabled(bool enabled);
/*
 * Returns the effective colour preference.
 * This does not imply that the output supports colours.
 */
bool ps_style_is_enabled(void);
/*
 * Checks whether a style identifier is valid.
 */
bool ps_style_is_valid(PsStyle style);
/*
 * Checks whether an output supports native console colours.
 */
bool ps_style_can_colour(FILE *output);
/*
 * Writes formatted text using a semantic style.
 * Falls back to plain text when colours are unavailable.
 * Returns a negative value on failure.
 */
int ps_style_printf(
    FILE *output,
    PsStyle style,
    const char *format,
    ...
);
/*
 * Writes text without interpreting format specifiers.
 * Returns a negative value on failure.
 */
int ps_style_write(
    FILE *output,
    PsStyle style,
    const char *text
);
#endif
