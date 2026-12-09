#include "unicode.h"
#include <string.h>
int ps_utf8_decode(
    const char **cursor,
    uint32_t *codepoint
) {
    if (!cursor || !*cursor || !codepoint) {
        return -1;
    }
    const unsigned char *p =
        (const unsigned char *)*cursor;
    uint32_t cp;
    uint32_t minimum;
    size_t count;
    if (p[0] == 0) {
        return 0;
    }
    if (p[0] <= 0x7F) {
        cp = p[0];
        count = 1;
        minimum = 0;
    } else if (p[0] >= 0xC2 && p[0] <= 0xDF) {
        cp = p[0] & 0x1F;
        count = 2;
        minimum = 0x80;
    } else if (p[0] >= 0xE0 && p[0] <= 0xEF) {
        cp = p[0] & 0x0F;
        count = 3;
        minimum = 0x800;
    } else if (p[0] >= 0xF0 && p[0] <= 0xF4) {
        cp = p[0] & 0x07;
        count = 4;
        minimum = 0x10000;
    } else {
        return -1;
    }
    for (size_t i = 1; i < count; i++) {
        if (p[i] == 0 ||
            (p[i] & 0xC0) != 0x80) {
            return -1;
        }
        cp = (cp << 6) | (p[i] & 0x3F);
    }
    if (cp < minimum ||
        cp > 0x10FFFF ||
        (cp >= 0xD800 && cp <= 0xDFFF)) {
        return -1;
    }
    *codepoint = cp;
    *cursor += count;
    return 1;
}
size_t ps_utf8_encode(
    uint32_t cp,
    char output[5]
) {
    if (!output) {
        return 0;
    }
    output[0] = '\0';
    if (cp == 0 ||
        cp > 0x10FFFF ||
        (cp >= 0xD800 && cp <= 0xDFFF)) {
        return 0;
    }
    if (cp <= 0x7F) {
        output[0] = (char)cp;
        output[1] = '\0';
        return 1;
    }
    if (cp <= 0x7FF) {
        output[0] = (char)(0xC0 | (cp >> 6));
        output[1] = (char)(0x80 | (cp & 0x3F));
        output[2] = '\0';
        return 2;
    }
    if (cp <= 0xFFFF) {
        output[0] = (char)(0xE0 | (cp >> 12));
        output[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        output[2] = (char)(0x80 | (cp & 0x3F));
        output[3] = '\0';
        return 3;
    }
    output[0] = (char)(0xF0 | (cp >> 18));
    output[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    output[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    output[3] = (char)(0x80 | (cp & 0x3F));
    output[4] = '\0';
    return 4;
}
int ps_utf8_validate(const char *text) {
    if (!text) {
        return 0;
    }
    uint32_t cp;
    int status;
    while ((status = ps_utf8_decode(
        &text, &cp
    )) == 1) {
    }
    return status == 0;
}
size_t ps_utf8_length(const char *text) {
    if (!text) {
        return SIZE_MAX;
    }
    size_t length = 0;
    uint32_t cp;
    int status;
    while ((status = ps_utf8_decode(
        &text, &cp
    )) == 1) {
        length++;
    }
    return status == 0 ? length : SIZE_MAX;
}
uint32_t ps_to_lower(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') {
        return cp + 32;
    }
    if ((cp >= 0xC0 && cp <= 0xD6) ||
        (cp >= 0xD8 && cp <= 0xDE)) {
        return cp + 32;
    }
    return cp;
}
int ps_is_letter(uint32_t cp) {
    cp = ps_to_lower(cp);
    if (cp >= 'a' && cp <= 'z') {
        return 1;
    }
    switch (cp) {
        case 0xE0:
        case 0xE1:
        case 0xE2:
        case 0xE3:
        case 0xE4:
        case 0xE7:
        case 0xE8:
        case 0xE9:
        case 0xEA:
        case 0xEB:
        case 0xEC:
        case 0xED:
        case 0xEE:
        case 0xEF:
        case 0xF2:
        case 0xF3:
        case 0xF4:
        case 0xF5:
        case 0xF6:
        case 0xF9:
        case 0xFA:
        case 0xFB:
        case 0xFC:
            return 1;
        default:
            return 0;
    }
}
int ps_word_validate(const char *word) {
    if (!word || !*word) {
        return 0;
    }
    uint32_t cp;
    int status;
    while ((status = ps_utf8_decode(
        &word, &cp
    )) == 1) {
        if (!ps_is_letter(cp)) {
            return 0;
        }
    }
    return status == 0;
}
int ps_utf8_lower(
    const char *input,
    char *output,
    size_t capacity
) {
    if (!input || !output || capacity == 0) {
        return 0;
    }
    size_t used = 0;
    uint32_t cp;
    int status;
    while ((status = ps_utf8_decode(
        &input, &cp
    )) == 1) {
        char encoded[5];
        size_t count = ps_utf8_encode(
            ps_to_lower(cp),
            encoded
        );
        if (count == 0 ||
            count >= capacity - used) {
            output[0] = '\0';
            return 0;
        }
        memcpy(output + used, encoded, count);
        used += count;
    }
    if (status < 0) {
        output[0] = '\0';
        return 0;
    }
    output[used] = '\0';
    return 1;
}