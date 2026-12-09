#include "matchid.h"
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#endif
static int hex_value(unsigned char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}
int ps_matchid_validate(const char *identifier)
{
    size_t i;
    int variant;
    if (!identifier ||
        strlen(identifier) != PS_MATCHID_LENGTH) {
        return 0;
    }
    for (i = 0; i < PS_MATCHID_LENGTH; ++i) {
        if (i == 8 ||
            i == 13 ||
            i == 18 ||
            i == 23) {
            if (identifier[i] != '-') {
                return 0;
            }
        } else if (
            hex_value(
                (unsigned char)identifier[i]
            ) < 0
        ) {
            return 0;
        }
    }
    if (identifier[14] != '4') {
        return 0;
    }
    variant = hex_value(
        (unsigned char)identifier[19]
    );
    if (variant < 8 || variant > 11) {
        return 0;
    }
    return 1;
}
int ps_matchid_equal(
    const char *first,
    const char *second
)
{
    size_t i;
    if (!ps_matchid_validate(first) ||
        !ps_matchid_validate(second)) {
        return 0;
    }
    for (i = 0; i < PS_MATCHID_LENGTH; ++i) {
        if (first[i] == '-') {
            continue;
        }
        if (
            hex_value((unsigned char)first[i]) !=
            hex_value((unsigned char)second[i])
        ) {
            return 0;
        }
    }
    return 1;
}
int ps_matchid_generate(
    char *output,
    size_t capacity
)
{
    if (!output ||
        capacity < PS_MATCHID_CAPACITY) {
        return 0;
    }
#ifdef _WIN32
    {
        unsigned char bytes[16];
        char result[PS_MATCHID_CAPACITY];
        static const char hex[] =
            "0123456789abcdef";
        size_t i;
        size_t position = 0;
        NTSTATUS status = BCryptGenRandom(
            NULL,
            bytes,
            (ULONG)sizeof(bytes),
            BCRYPT_USE_SYSTEM_PREFERRED_RNG
        );
        if (status != 0) {
            return 0;
        }
        bytes[6] = (unsigned char)(
            (bytes[6] & 0x0f) | 0x40
        );
        bytes[8] = (unsigned char)(
            (bytes[8] & 0x3f) | 0x80
        );
        for (i = 0; i < sizeof(bytes); ++i) {
            if (i == 4 ||
                i == 6 ||
                i == 8 ||
                i == 10) {
                result[position++] = '-';
            }
            result[position++] =
                hex[bytes[i] >> 4];
            result[position++] =
                hex[bytes[i] & 0x0f];
        }
        result[position] = '\0';
        if (!ps_matchid_validate(result)) {
            return 0;
        }
        memcpy(
            output,
            result,
            PS_MATCHID_CAPACITY
        );
        return 1;
    }
#else
    return 0;
#endif
}