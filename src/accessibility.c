#include "accessibility.h"
#if defined(_WIN32) && !defined(PS_ACCESSIBILITY_FORCE_GENERIC)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
typedef unsigned long (WINAPI *PsNvdaTest)(void);
typedef unsigned long (WINAPI *PsNvdaText)(const wchar_t *);
typedef unsigned long (WINAPI *PsNvdaCancel)(void);
static HMODULE library = NULL;
static PsNvdaTest nvda_test = NULL;
static PsNvdaText nvda_speak = NULL;
static PsNvdaText nvda_braille = NULL;
static PsNvdaCancel nvda_cancel = NULL;
static bool load_symbol(
    const char *name,
    void *destination,
    size_t size
) {
    FARPROC address;
    if (library == NULL) {
        return false;
    }
    address = GetProcAddress(library, name);
    if (address == NULL || size != sizeof(address)) {
        return false;
    }
    memcpy(destination, &address, size);
    return true;
}
static bool desktop_is_normal(void) {
    HDESK desktop;
    wchar_t name[256];
    DWORD required = 0;
    BOOL success;
    desktop = OpenInputDesktop(
        0,
        FALSE,
        DESKTOP_READOBJECTS
    );
    if (desktop == NULL) {
        return false;
    }
    success = GetUserObjectInformationW(
        desktop,
        UOI_NAME,
        name,
        sizeof(name),
        &required
    );
    CloseDesktop(desktop);
    return success != FALSE &&
           wcscmp(name, L"Default") == 0;
}
static wchar_t *convert_utf8(const char *text) {
    int length;
    wchar_t *converted;
    if (text == NULL || text[0] == '\0') {
        return NULL;
    }
    length = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        text,
        -1,
        NULL,
        0
    );
    if (length <= 0) {
        return NULL;
    }
    converted = malloc(
        (size_t)length * sizeof(*converted)
    );
    if (converted == NULL) {
        return NULL;
    }
    if (MultiByteToWideChar(
            CP_UTF8,
            MB_ERR_INVALID_CHARS,
            text,
            -1,
            converted,
            length
        ) != length) {
        free(converted);
        return NULL;
    }
    return converted;
}
bool ps_accessibility_init(void) {
    wchar_t path[MAX_PATH];
    wchar_t *separator;
    DWORD length;
    if (library != NULL) {
        return ps_accessibility_available();
    }
    length = GetModuleFileNameW(
        NULL,
        path,
        MAX_PATH
    );
    if (length == 0 || length >= MAX_PATH) {
        return false;
    }
    separator = wcsrchr(path, L'\\');
    if (separator == NULL) {
        return false;
    }
    separator[1] = L'\0';
    if (wcslen(path) +
        wcslen(L"nvdaControllerClient.dll") >= MAX_PATH) {
        return false;
    }
    wcscat(path, L"nvdaControllerClient.dll");
    library = LoadLibraryExW(
        path,
        NULL,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
        LOAD_LIBRARY_SEARCH_SYSTEM32
    );
    if (library == NULL) {
        return false;
    }
    if (!load_symbol(
            "nvdaController_testIfRunning",
            &nvda_test,
            sizeof(nvda_test)
        ) ||
        !load_symbol(
            "nvdaController_speakText",
            &nvda_speak,
            sizeof(nvda_speak)
        ) ||
        !load_symbol(
            "nvdaController_brailleMessage",
            &nvda_braille,
            sizeof(nvda_braille)
        ) ||
        !load_symbol(
            "nvdaController_cancelSpeech",
            &nvda_cancel,
            sizeof(nvda_cancel)
        )) {
        ps_accessibility_shutdown();
        return false;
    }
    return ps_accessibility_available();
}
bool ps_accessibility_available(void) {
    return library != NULL &&
           nvda_test != NULL &&
           desktop_is_normal() &&
           nvda_test() == 0;
}
static bool send_text(
    PsNvdaText function,
    const char *text
) {
    wchar_t *converted;
    unsigned long result;
    if (function == NULL ||
        !ps_accessibility_available()) {
        return false;
    }
    converted = convert_utf8(text);
    if (converted == NULL) {
        return false;
    }
    if (!desktop_is_normal()) {
        free(converted);
        return false;
    }
    result = function(converted);
    free(converted);
    return result == 0;
}
bool ps_accessibility_speak(const char *text) {
    return send_text(nvda_speak, text);
}
bool ps_accessibility_braille(const char *text) {
    return send_text(nvda_braille, text);
}
bool ps_accessibility_cancel(void) {
    if (nvda_cancel == NULL ||
        !ps_accessibility_available()) {
        return false;
    }
    return nvda_cancel() == 0;
}
void ps_accessibility_shutdown(void) {
    nvda_test = NULL;
    nvda_speak = NULL;
    nvda_braille = NULL;
    nvda_cancel = NULL;
    if (library != NULL) {
        FreeLibrary(library);
        library = NULL;
    }
}
#else
bool ps_accessibility_init(void) {
    return false;
}
bool ps_accessibility_available(void) {
    return false;
}
bool ps_accessibility_speak(const char *text) {
    (void)text;
    return false;
}
bool ps_accessibility_braille(const char *text) {
    (void)text;
    return false;
}
bool ps_accessibility_cancel(void) {
    return false;
}
void ps_accessibility_shutdown(void) {
}
#endif