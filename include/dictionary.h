#ifndef PS_DICTIONARY_H
#define PS_DICTIONARY_H
#include <stddef.h>
#include <stdio.h>
#define PS_DICT_MAX_WORD_BYTES 257
#define PS_DICT_MAX_LETTERS 64
#define PS_DICT_MAX_ENTRIES 10000
typedef enum {
    PS_CATEGORY_ALL = 0,
    PS_CATEGORY_ANIMALS,
    PS_CATEGORY_FOOD,
    PS_CATEGORY_GEOGRAPHY,
    PS_CATEGORY_TECHNOLOGY,
    PS_CATEGORY_MUSIC,
    PS_CATEGORY_SPORTS,
    PS_CATEGORY_PROFESSIONS,
    PS_CATEGORY_NATURE,
    PS_CATEGORY_OBJECTS,
    PS_CATEGORY_TRANSPORT,
    PS_CATEGORY_CULTURE,
    PS_CATEGORY_GENERAL,
    PS_CATEGORY_COUNT
} PsCategory;
typedef struct {
    char word[PS_DICT_MAX_WORD_BYTES];
    size_t length;
    PsCategory category;
} PsDictionaryEntry;
typedef struct {
    PsDictionaryEntry *entries;
    size_t count;
    size_t capacity;
} PsDictionary;
typedef struct {
    size_t lines;
    size_t added;
    size_t duplicates;
    size_t invalid;
    size_t ignored;
} PsDictionaryReport;
typedef enum {
    PS_DICT_ERROR = -1,
    PS_DICT_INVALID = 0,
    PS_DICT_ADDED = 1,
    PS_DICT_DUPLICATE = 2
} PsDictionaryResult;
void ps_dictionary_init(PsDictionary *dict);
void ps_dictionary_free(PsDictionary *dict);
const char *ps_category_name(PsCategory category);
const char *ps_category_key(PsCategory category);
int ps_category_parse(
    const char *text,
    PsCategory *category
);
PsDictionaryResult ps_dictionary_add(
    PsDictionary *dict,
    const char *word,
    PsCategory category
);
int ps_dictionary_contains(
    const PsDictionary *dict,
    const char *word
);
int ps_dictionary_load_stream(
    PsDictionary *dict,
    FILE *stream,
    PsCategory default_category,
    PsDictionaryReport *report
);
int ps_dictionary_load_file(
    PsDictionary *dict,
    const char *path,
    PsCategory default_category,
    PsDictionaryReport *report
);
size_t ps_dictionary_count(
    const PsDictionary *dict,
    PsCategory category,
    size_t minimum,
    size_t maximum
);
const PsDictionaryEntry *ps_dictionary_at(
    const PsDictionary *dict,
    PsCategory category,
    size_t minimum,
    size_t maximum,
    size_t index
);
const PsDictionaryEntry *ps_dictionary_random(
    const PsDictionary *dict,
    PsCategory category,
    size_t minimum,
    size_t maximum
);
#endif