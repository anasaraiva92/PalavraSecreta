#include "dictionary.h"
#include "unicode.h"
#include "input.h"
#include <stdlib.h>
#include <string.h>
static const char *category_names[] = {
    "Todas as categorias",
    "Animais",
    "Alimentação",
    "Geografia",
    "Tecnologia e informática",
    "Música",
    "Desporto",
    "Profissões",
    "Natureza",
    "Objetos do quotidiano",
    "Transportes",
    "Cultura e conhecimento",
    "Vocabulário geral"
};
static const char *category_keys[] = {
    "all",
    "animals",
    "food",
    "geography",
    "technology",
    "music",
    "sports",
    "professions",
    "nature",
    "objects",
    "transport",
    "culture",
    "general"
};
static int valid_category(PsCategory category) {
    return category >= PS_CATEGORY_ALL &&
           category < PS_CATEGORY_COUNT;
}
static int valid_entry_category(
    PsCategory category
) {
    return valid_category(category) &&
           category != PS_CATEGORY_ALL;
}
void ps_dictionary_init(PsDictionary *dict) {
    if (dict) {
        dict->entries = NULL;
        dict->count = 0;
        dict->capacity = 0;
    }
}
void ps_dictionary_free(PsDictionary *dict) {
    if (!dict) {
        return;
    }
    free(dict->entries);
    ps_dictionary_init(dict);
}
const char *ps_category_name(
    PsCategory category
) {
    if (!valid_category(category)) {
        return NULL;
    }
    return category_names[category];
}
const char *ps_category_key(
    PsCategory category
) {
    if (!valid_category(category)) {
        return NULL;
    }
    return category_keys[category];
}
int ps_category_parse(
    const char *text,
    PsCategory *category
) {
    if (!text || !category) {
        return 0;
    }
    char normalized[128];
    if (!ps_utf8_lower(
        text, normalized, sizeof(normalized)
    )) {
        return 0;
    }
    ps_trim(normalized);
    for (int i = 0; i < PS_CATEGORY_COUNT; i++) {
        char name[128];
        if (!ps_utf8_lower(
            category_names[i],
            name,
            sizeof(name)
        )) {
            continue;
        }
        if (strcmp(normalized, category_keys[i]) == 0 ||
            strcmp(normalized, name) == 0) {
            *category = (PsCategory)i;
            return 1;
        }
    }
    return 0;
}
int ps_dictionary_contains(
    const PsDictionary *dict,
    const char *word
) {
    if (!dict || !word) {
        return 0;
    }
    char normalized[PS_DICT_MAX_WORD_BYTES];
    if (!ps_utf8_lower(
        word, normalized, sizeof(normalized)
    )) {
        return 0;
    }
    for (size_t i = 0; i < dict->count; i++) {
        if (strcmp(
            dict->entries[i].word,
            normalized
        ) == 0) {
            return 1;
        }
    }
    return 0;
}
PsDictionaryResult ps_dictionary_add(
    PsDictionary *dict,
    const char *word,
    PsCategory category
) {
    if (!dict ||
        !valid_entry_category(category) ||
        !ps_word_validate(word)) {
        return PS_DICT_INVALID;
    }
    size_t length = ps_utf8_length(word);
    if (length < 2 ||
        length > PS_DICT_MAX_LETTERS) {
        return PS_DICT_INVALID;
    }
    char normalized[PS_DICT_MAX_WORD_BYTES];
    if (!ps_utf8_lower(
        word, normalized, sizeof(normalized)
    )) {
        return PS_DICT_INVALID;
    }
    if (ps_dictionary_contains(
        dict, normalized
    )) {
        return PS_DICT_DUPLICATE;
    }
    if (dict->count >= PS_DICT_MAX_ENTRIES) {
        return PS_DICT_ERROR;
    }
    if (dict->count == dict->capacity) {
        size_t next_capacity =
            dict->capacity == 0
            ? 32
            : dict->capacity * 2;
        if (next_capacity > PS_DICT_MAX_ENTRIES) {
            next_capacity = PS_DICT_MAX_ENTRIES;
        }
        PsDictionaryEntry *next = realloc(
            dict->entries,
            next_capacity * sizeof(*next)
        );
        if (!next) {
            return PS_DICT_ERROR;
        }
        dict->entries = next;
        dict->capacity = next_capacity;
    }
    PsDictionaryEntry *entry =
        &dict->entries[dict->count];
    strcpy(entry->word, normalized);
    entry->length = length;
    entry->category = category;
    dict->count++;
    return PS_DICT_ADDED;
}
int ps_dictionary_load_stream(
    PsDictionary *dict,
    FILE *stream,
    PsCategory default_category,
    PsDictionaryReport *report
) {
    if (!dict ||
        !stream ||
        !valid_entry_category(default_category)) {
        return 0;
    }
    PsDictionaryReport local = {0};
    char line[1024];
    for (;;) {
        PsInputResult status = ps_read_line(
            stream, line, sizeof(line)
        );
        if (status == PS_INPUT_EOF) {
            break;
        }
        if (status == PS_INPUT_ERROR) {
            if (report) {
                *report = local;
            }
            return 0;
        }
        local.lines++;
        if (status != PS_INPUT_OK) {
            local.invalid++;
            continue;
        }
        if (local.lines == 1 &&
            strncmp(line, "\xEF\xBB\xBF", 3) == 0) {
            memmove(
                line,
                line + 3,
                strlen(line + 3) + 1
            );
        }
        ps_trim(line);
        if (line[0] == '\0' ||
            line[0] == '#') {
            local.ignored++;
            continue;
        }
        PsCategory category = default_category;
        char *word = line;
        char *separator = strchr(line, '|');
        if (separator) {
            *separator = '\0';
            word = separator + 1;
            ps_trim(line);
            ps_trim(word);
            if (!ps_category_parse(
                line, &category
            ) ||
                !valid_entry_category(category)) {
                local.invalid++;
                continue;
            }
        }
        PsDictionaryResult result =
            ps_dictionary_add(
                dict, word, category
            );
        switch (result) {
            case PS_DICT_ADDED:
                local.added++;
                break;
            case PS_DICT_DUPLICATE:
                local.duplicates++;
                break;
            case PS_DICT_INVALID:
                local.invalid++;
                break;
            case PS_DICT_ERROR:
            default:
                if (report) {
                    *report = local;
                }
                return 0;
        }
    }
    if (report) {
        *report = local;
    }
    return 1;
}
int ps_dictionary_load_file(
    PsDictionary *dict,
    const char *path,
    PsCategory default_category,
    PsDictionaryReport *report
) {
    if (report) {
        *report = (PsDictionaryReport){0};
    }
    if (!dict || !path) {
        return 0;
    }
    FILE *stream = fopen(path, "rb");
    if (!stream) {
        return 0;
    }
    int result = ps_dictionary_load_stream(
        dict,
        stream,
        default_category,
        report
    );
    if (fclose(stream) != 0) {
        return 0;
    }
    return result;
}
static int entry_matches(
    const PsDictionaryEntry *entry,
    PsCategory category,
    size_t minimum,
    size_t maximum
) {
    return
        (category == PS_CATEGORY_ALL ||
         entry->category == category) &&
        entry->length >= minimum &&
        entry->length <= maximum;
}
size_t ps_dictionary_count(
    const PsDictionary *dict,
    PsCategory category,
    size_t minimum,
    size_t maximum
) {
    if (!dict ||
        !valid_category(category) ||
        minimum > maximum) {
        return 0;
    }
    size_t count = 0;
    for (size_t i = 0; i < dict->count; i++) {
        if (entry_matches(
            &dict->entries[i],
            category,
            minimum,
            maximum
        )) {
            count++;
        }
    }
    return count;
}
const PsDictionaryEntry *ps_dictionary_at(
    const PsDictionary *dict,
    PsCategory category,
    size_t minimum,
    size_t maximum,
    size_t index
) {
    if (!dict ||
        !valid_category(category) ||
        minimum > maximum) {
        return NULL;
    }
    for (size_t i = 0; i < dict->count; i++) {
        if (entry_matches(
            &dict->entries[i],
            category,
            minimum,
            maximum
        )) {
            if (index == 0) {
                return &dict->entries[i];
            }
            index--;
        }
    }
    return NULL;
}
const PsDictionaryEntry *ps_dictionary_random(
    const PsDictionary *dict,
    PsCategory category,
    size_t minimum,
    size_t maximum
) {
    size_t count = ps_dictionary_count(
        dict,
        category,
        minimum,
        maximum
    );
    if (count == 0) {
        return NULL;
    }
    unsigned long range =
        (unsigned long)RAND_MAX + 1UL;
    unsigned long limit =
        range - (range % count);
    unsigned long value;
    do {
        value = (unsigned long)rand();
    } while (value >= limit);
    size_t index = (size_t)(value % count);
    return ps_dictionary_at(
        dict,
        category,
        minimum,
        maximum,
        index
    );
}