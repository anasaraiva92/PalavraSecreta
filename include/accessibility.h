#ifndef PS_ACCESSIBILITY_H
#define PS_ACCESSIBILITY_H
#include <stdbool.h>
bool ps_accessibility_init(void);
bool ps_accessibility_available(void);
bool ps_accessibility_speak(const char *text);
bool ps_accessibility_braille(const char *text);
bool ps_accessibility_cancel(void);
void ps_accessibility_shutdown(void);
#endif