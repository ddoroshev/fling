#include <string.h>
#include <stdlib.h>

#include "parse.h"

static const char *MODES[MODE_COUNT] = {
    [MODE_SERVE] = "serve",
    [MODE_SEND] = "send",
};

bool ParseMode(const char *s, Fling_Mode *mode)
{
    int i;

    if (!s) {
        return false;
    }

    for (i = 0; i < MODE_COUNT; i++) {
        if (strcmp(s, MODES[i]) == 0) {
            *mode = (Fling_Mode)i;
            return true;
        }
    }
    return false;
}

static bool ParseLong(const char *s, long *dest)
{
    char *end;
    long value;

    value = strtol(s, &end, 10);
    if (end == s || *end != '\0') {
        return false;
    }
    *dest = value;
    return true;
}

bool ParseU16(const char *s, u16 *dest)
{
    long value;
    if (!ParseLong(s, &value) || value < 0 || value > UINT16_MAX) {
        return false;
    }
    *dest = (u16)value;
    return true;
}
