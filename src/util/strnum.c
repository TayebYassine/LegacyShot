/* Small number helpers. */
#include "util/strnum.h"

#include <windows.h>

/* Parse an int, or return the fallback. */
int str_to_int(const char* text, int fallback) {
    int value;
    int negative;
    int any;

    if (text == NULL) {
        return fallback;
    }
    while (*text == ' ' || *text == '\t') {
        ++text;
    }
    negative = 0;
    if (*text == '-') {
        negative = 1;
        ++text;
    }
    value = 0;
    any = 0;
    while (*text >= '0' && *text <= '9') {
        if (value < 1000000) {
            value = value * 10 + (*text - '0');
        }
        any = 1;
        ++text;
    }
    if (!any) {
        return fallback;
    }
    return negative ? -value : value;
}

/* Write an int as text. */
void int_to_str(int value, char* buf, int size) {
    wsprintfA(buf, "%d", value);
    if (size > 0) {
        buf[size - 1] = 0;
    }
}
