#include <assert.h>
#include <stdio.h>

#include "const.h"
#include "fling.h"
#include "sender.h"
#include "usage.h"
#include "parse.h"
#include "receiver.h"

static_assert(FLING_CHUNK_SIZE <= 1024 * 512, "FLING_CHUNK_SIZE is too large");

int main(int argc, char *argv[])
{
    Fling_Mode mode;

    if (argc < 2) {
        PRINT_USAGE(argv[0]);
        return 1;
    }

    if (!ParseMode(argv[1], &mode)) {
        fprintf(stderr, "Unknown command: %s\n", argv[1]);
        PRINT_USAGE(argv[0]);
        return 1;
    }

    switch (mode) {
    case MODE_SERVE: {
        /* Server mode - receive files */
        u16 port = DEFAULT_PORT;
        if (argc > 2 && !ParseU16(argv[2], &port)) {
            fprintf(stderr, "Incorrect port number '%s'\n", argv[2]);
            return 1;
        }
        Fling_Receiver_Exec(port);
        break;
    }
    case MODE_SEND: {
        /* Client mode - send file */
        if (argc < 4) {
            fprintf(stderr, "Error: Missing file or host arguments for send command\n");
            PRINT_USAGE(argv[0]);
            return 1;
        }

        const char *port = DEFAULT_PORT_STR;

        if (argc > 4) {
            port = argv[4];
        }
        if (!Fling_Sender_Exec(argv[2], argv[3], port)) {
            return 1;
        }
        break;
    }
    case MODE_COUNT:  /* unreachable */
    default:
        break;
    }
    return 0;
}
