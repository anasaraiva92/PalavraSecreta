#ifndef PS_UNICODE_H
#define PS_UNICODE_H
#include <stddef.h>
#include <stdint.h>
int ps_utf8_decode(
    const char **cursor,
    uint32_t *codepoint
);
size_t ps_utf8_encode(
    uint32_t codepoint,
    char output[5]
);
int ps_utf8_validate(const char *text);
size_t ps_utf8_length(const char *text);
int ps_is_letter(uint32_t codepoint);
uint32_t ps_to_lower(uint32_t codepoint);
int ps_word_validate(const char *word);
int ps_utf8_lower(
    const char *input,
    char *output,
    size_t capacity
);
#endif