#pragma once

#include <stdio.h>

#include "const.h"
#include "version.h"

#define USAGE                                                   \
    "fling " FLING_VERSION ". Usage:\n"                         \
    "  %s serve [port]                   Start in server mode " \
    "(default port: " DEFAULT_PORT_STR ")\n"                    \
    "  %s send <file|dir> <host> [port]  Send a file or a dir " \
    "(default port: " DEFAULT_PORT_STR ")\n"

#define PRINT_USAGE(name) do { printf(USAGE, name, name); } while (0)
