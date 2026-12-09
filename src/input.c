#include "input.h"
#include "unicode.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
static int ps_space(unsigned char c) {
    return c == ' ' ||
           c == '\t' ||
           c == '\r' ||
           c == '\n' ||
           c == '\v' ||
           c == '\f';
}
PsInputResult ps_read_line(
    FILE *stream,
    char *buffer,
    size_t capacity
) {
    if (!stream || !buffer || capacity < 2) {
        return PS_INPUT_ERROR;
    }
    size_t used = 0;
    int too_long = 0;
    int invalid = 0;
    int received = 0;
    int ch;
    buffer[0] = '\0';
    while ((ch = fgetc(stream)) != EOF) {
        received = 1;
        if (ch == '\n') {
            break;
        }
        if (ch == 0) {
            invalid = 1;
        }
        if (used < capacity - 1) {
            buffer[used++] = (char)ch;
        } else {
            too_long = 1;
        }
    }
    if (ferror(stream)) {
        buffer[0] = '\0';
        return PS_INPUT_ERROR;
    }
    if (ch == EOF && !received) {
        return PS_INPUT_EOF;
    }
    buffer[used] = '\0';
    if (too_long) {
        buffer[0] = '\0';
        return PS_INPUT_TOO_LONG;
    }
    if (invalid) {
        buffer[0] = '\0';
        return PS_INPUT_INVALID;
    }
    if (used > 0 && buffer[used - 1] == '\r') {
        buffer[--used] = '\0';
    }
    if (!ps_utf8_validate(buffer)) {
        buffer[0] = '\0';
        return PS_INPUT_INVALID;
    }
    return PS_INPUT_OK;
}
void ps_trim(char *text) {
    if (!text) {
        return;
    }
    char *start = text;
    while (*start &&
           ps_space((unsigned char)*start)) {
        start++;
    }
    size_t length = strlen(start);
    while (length > 0 &&
           ps_space((unsigned char)start[length - 1])) {
        length--;
    }
    memmove(text, start, length);
    text[length] = '\0';
}
int ps_parse_int(
    const char *text,
    int minimum,
    int maximum,
    int *result
) {
    if (!text || !result || minimum > maximum) {
        return 0;
    }
    while (ps_space((unsigned char)*text)) {
        text++;
    }
    if (*text == '\0') {
        return 0;
    }
    const char *digits = text;
    if (*digits == '+' || *digits == '-') {
        digits++;
    }
    if (*digits < '0' || *digits > '9') {
        return 0;
    }
    errno = 0;
    char *end = NULL;
    long value = strtol(text, &end, 10);
    if (errno == ERANGE || end == text) {
        return 0;
    }
    while (ps_space((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0' ||
        value < minimum ||
        value > maximum) {
        return 0;
    }
    *result = (int)value;
    return 1;
}
int ps_validate_name(const char *name) {
    if (!name || !*name) {
        return 0;
    }
    size_t length = ps_utf8_length(name);
    if (length == SIZE_MAX ||
        length < 2 ||
        length > 40) {
        return 0;
    }
    uint32_t cp;
    int status;
    int previous_separator = 1;
    size_t letters = 0;
    while ((status = ps_utf8_decode(
        &name, &cp
    )) == 1) {
        if (ps_is_letter(cp)) {
            letters++;
            previous_separator = 0;
        } else if (cp == ' ' ||
                   cp == '-' ||
                   cp == 0x27 ||
                   cp == 0x2019) {
            if (previous_separator) {
                return 0;
            }
            previous_separator = 1;
        } else {
            return 0;
        }
    }
    return status == 0 &&
           letters >= 2 &&
           !previous_separator;
}
int ps_parse_letter(
    const char *text,
    uint32_t *letter
) {
    if (!text || !letter) {
        return 0;
    }
    while (ps_space((unsigned char)*text)) {
        text++;
    }
    uint32_t cp;
    if (ps_utf8_decode(&text, &cp) != 1) {
        return 0;
    }
    if (!ps_is_letter(cp)) {
        return 0;
    }
    while (ps_space((unsigned char)*text)) {
        text++;
    }
    if (*text != '\0') {
        return 0;
    }
    *letter = ps_to_lower(cp);
    return 1;
}
int ps_validate_secret(
    const char *word,
    size_t minimum,
    size_t maximum
) {
    if (minimum > maximum ||
        !ps_word_validate(word)) {
        return 0;
    }
    size_t length = ps_utf8_length(word);
    return length != SIZE_MAX &&
           length >= minimum &&
           length <= maximum;
}
int ps_parse_yes_no(
    const char *text,
    int *answer
) {
    if (!text || !answer) {
        return 0;
    }
    char normalized[64];
    if (!ps_utf8_lower(
        text,
        normalized,
        sizeof(normalized)
    )) {
        return 0;
    }
    ps_trim(normalized);
    if (strcmp(normalized, "s") == 0 ||
        strcmp(normalized, "sim") == 0 ||
        strcmp(normalized, "y") == 0 ||
        strcmp(normalized, "yes") == 0) {
        *answer = 1;
        return 1;
    }
    if (strcmp(normalized, "n") == 0 ||
        strcmp(normalized, "nao") == 0 ||
        strcmp(normalized, "não") == 0 ||
        strcmp(normalized, "no") == 0) {
        *answer = 0;
        return 1;
    }
    return 0;
}