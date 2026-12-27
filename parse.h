#pragma once

typedef enum {
    MODE_SERVE,
    MODE_SEND,
    MODE_COUNT,
} Fling_Mode;

bool ParseMode(const char *s, Fling_Mode *mode);
bool ParseU16(const char *s, u16 *dest);
