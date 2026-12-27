#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "file.h"
#include "fling.h"
#include "path.h"
#include "compat.h"
#include "sock.h"
#include "receiver.h"

#define FLING_MAX_CLIENTS 100

typedef enum {
    STATE_READING_HEADER,
    STATE_READING_NAME,
    STATE_READING_DATA,
    STATE_DONE,
    STATE_ERROR,
} Fling_ClientState;

typedef struct {
    Fling_ClientState state;
    Sock sock;
    Fling_NetHeader netHeader;
    usize readNetHeaderBytes;
    char *rawName;
    u16 readFnameBytes;
    File f;
    usize readDataBytes;
} Fling_ClientCtx;

static void Fling_Receiver_InitClientCtx(Fling_ClientCtx *ctx, Sock sock)
{
    memset(ctx, 0, sizeof(*ctx));
    ctx->f = FILE_INIT;
    ctx->sock = sock;
    ctx->state = STATE_READING_HEADER;
}

static void Fling_Receiver_CleanupClientCtx(Fling_ClientCtx *ctx)
{
    u8 ack = FLING_ACK;

    free(ctx->rawName);
    ctx->rawName = NULL;

    if (ctx->state == STATE_DONE) {
        Sock_Send(ctx->sock, &ack, 1);
    } else {
        File_Delete(&ctx->f);
    }

    File_Close(&ctx->f);
    Sock_Close(&ctx->sock);
}

static void Fling_Receiver_ResetClientCtx(Fling_ClientCtx *ctx)
{
    free(ctx->rawName);
    ctx->rawName = NULL;
    File_Close(&ctx->f);
    ctx->readNetHeaderBytes = 0;
    ctx->readFnameBytes = 0;
    ctx->readDataBytes = 0;
    ctx->state = STATE_READING_HEADER;
}

static isize Fling_Receiver_ClientRecv(Fling_ClientCtx *ctx, void *buf, usize len)
{
    isize n;

    n = Sock_Recv(ctx->sock, buf, len);
    if (n == SOCK_ERR) {
        ctx->state = STATE_ERROR;
    }
    return n;
}

static void Fling_Receiver_FinishFile(Fling_ClientCtx *ctx)
{
    printf("File %s received successfully\n", ctx->f.name);
    Fling_Receiver_ResetClientCtx(ctx);
}

static void Fling_Receiver_HandleReadingHeader(Fling_ClientCtx *ctx)
{
    usize length;
    isize bytesRead;
    u16 nameLen;

    length = FLING_NET_HEADER_SIZE - ctx->readNetHeaderBytes;
    bytesRead = Fling_Receiver_ClientRecv(ctx, ((char *)&ctx->netHeader) + ctx->readNetHeaderBytes, length);
    if (bytesRead < 0) {
        return;
    }
    if (bytesRead == 0) {
        if (ctx->readNetHeaderBytes == 0) {
            ctx->state = STATE_DONE;
            return;
        }
        fprintf(stderr, "Connection dropped unexpectedly\n");
        goto err;
    }

    ctx->readNetHeaderBytes += (usize)bytesRead;
    if (ctx->readNetHeaderBytes < FLING_NET_HEADER_SIZE) {
        return;
    }
    if (ctx->netHeader.type != FILE_TYPE_REGULAR && ctx->netHeader.type != FILE_TYPE_DIR) {
        fprintf(stderr, "reading header: incorrect file type %d\n", ctx->netHeader.type);
        goto err;
    }
    if (ctx->netHeader.type == FILE_TYPE_DIR && ctx->netHeader.fsize != 0) {
        fprintf(stderr, "reading header: dir with non-zero size\n");
        goto err;
    }
    nameLen = ntohs(ctx->netHeader.nameLen);
    if (nameLen == 0) {
        fprintf(stderr, "Invalid name\n");
        goto err;
    }
    ctx->rawName = malloc(nameLen + 1);
    if (ctx->rawName == NULL) {
        goto err;
    }
    ctx->f.mode = ntohs(ctx->netHeader.mode) & 0777;
    ctx->f.size = (usize)NetToHostU64(ctx->netHeader.fsize);
    ctx->f.type = (FileType)ctx->netHeader.type;
    ctx->state = STATE_READING_NAME;
    return;
err:
    ctx->state = STATE_ERROR;
}

static void Fling_Receiver_HandleReadingName(Fling_ClientCtx *ctx)
{
    u16 nameLen;
    usize length;
    isize bytesRead;
    struct stat fileStat;

    nameLen = ntohs(ctx->netHeader.nameLen);
    length = nameLen - ctx->readFnameBytes;
    bytesRead = Fling_Receiver_ClientRecv(ctx, ctx->rawName + ctx->readFnameBytes, length);
    if (bytesRead < 0) {
        return;
    }
    if (bytesRead == 0) {
        fprintf(stderr, "Failed to receive file name\n");
        goto err;
    }

    ctx->readFnameBytes += (u16)bytesRead;
    if (ctx->readFnameBytes < nameLen) {
        return;
    }

    ctx->rawName[nameLen] = '\0';
    if (!IsPathSafe(ctx->rawName, nameLen)) {
        fprintf(stderr, "Unsafe path %s\n", ctx->rawName);
        goto err;
    }
    ctx->f.name = ctx->rawName;
    ctx->rawName = NULL;
    switch (ctx->f.type) {
    case FILE_TYPE_REGULAR:
        printf("Accepting file: name %s, size %zu...\n", ctx->f.name, ctx->f.size);

        if (!File_Create(&ctx->f)) {
            goto err;
        }
        if (ctx->f.size == 0) {
            Fling_Receiver_FinishFile(ctx);
            return;
        }
        ctx->state = STATE_READING_DATA;
        break;
    case FILE_TYPE_DIR:
        printf("Creating dir: name %s...\n", ctx->f.name);
        if (mkdir(ctx->f.name, ctx->f.mode | 0700) == -1) {
            if (errno != EEXIST) {
                perror("mkdir");
                goto err;
            }
            if (lstat(ctx->f.name, &fileStat) < 0) {
                perror("lstat");
                goto err;
            }
            if (!S_ISDIR(fileStat.st_mode)) {
                fprintf(stderr,
                        "Can't create dir `%s`: another file with the same name "
                        "already exists\n", ctx->f.name);
                goto err;
            }
            printf("Dir %s exists, skipping\n", ctx->f.name);
        }
        Fling_Receiver_ResetClientCtx(ctx);
        break;
    case FILE_TYPE_NONE:
        /* unreachable */
        break;
    }
    return;
err:
    ctx->state = STATE_ERROR;
}

static void Fling_Receiver_HandleReadingData(Fling_ClientCtx *ctx)
{
    static char buf[FLING_CHUNK_SIZE];
    usize totalWritten = 0, left, chunkSize;
    isize bytesRead, written;

    left = ctx->f.size - ctx->readDataBytes;
    chunkSize = FLING_CHUNK_SIZE <= left ? FLING_CHUNK_SIZE : left;
    bytesRead = Fling_Receiver_ClientRecv(ctx, buf, chunkSize);
    if (bytesRead < 0) {
        return;
    }
    if (bytesRead == 0) {
        fprintf(stderr, "Failed to receive file data\n");
        goto err;
    }

    while (totalWritten < (usize)bytesRead) {
        written = File_Write(ctx->f, buf + totalWritten, (usize)bytesRead - totalWritten);
        if (written <= 0) {
            goto err;
        }
        totalWritten += (usize)written;
    }

    ctx->readDataBytes += (usize)bytesRead;
    if (ctx->readDataBytes == ctx->f.size) {
        Fling_Receiver_FinishFile(ctx);
    }
    return;
err:
    ctx->state = STATE_ERROR;
}

static void Fling_Receiver_HandleClient(Fling_ClientCtx *ctx)
{
    switch (ctx->state) {
    case STATE_READING_HEADER:
        Fling_Receiver_HandleReadingHeader(ctx);
        break;
    case STATE_READING_NAME:
        Fling_Receiver_HandleReadingName(ctx);
        break;
    case STATE_READING_DATA:
        Fling_Receiver_HandleReadingData(ctx);
        break;
    case STATE_DONE:
    case STATE_ERROR:
        fprintf(stderr, "STATE_DONE and STATE_ERROR are the final states\n");
        return;
    default:
        break;
    }
}

static void Fling_Receiver_AddClient(Sock clientSock, struct pollfd *fds, Fling_ClientCtx *clients)
{
    int i;

    Sock_SetNodelay(clientSock);
    if (!Sock_SetNonblocking(clientSock)) {
        goto err;
    }

    for (i = 1; i < FLING_MAX_CLIENTS; i++) {
        if (fds[i].fd == -1) {
            fds[i].fd = clientSock.fd;
            fds[i].events = POLLIN;
            Fling_Receiver_InitClientCtx(&clients[i], clientSock);
            return;
        }
    }

    fprintf(stderr, "Max clients reached, dropping connection\n");
err:
    Sock_Close(&clientSock);
}

static volatile sig_atomic_t g_receiverStop = 0;

static void Fling_Receiver_HandleStopSignal(int sig)
{
    (void)sig;
    g_receiverStop = 1;
}

static bool Fling_Receiver_BindListener(Sock listener, u16 port, u16 *outPort)
{
    if (!Sock_Bind(listener, port)) {
        return false;
    }

    if (outPort) {
        if (!Sock_GetPort(listener, outPort)) {
            return false;
        }
    }
    return true;
}

static bool Fling_Receiver_StartListener(u16 port, Sock *s)
{
    bool ok;
    u16 outPort;
    Sock listener = SOCK_INIT;

    if (!Sock_OpenTCP(&listener)) {
        goto err;
    }

    Sock_SetReuseaddr(listener);
    Sock_SetRecvBuf(listener, FLING_SOCKET_BUF_SIZE);

    ok = (
        Sock_SetNonblocking(listener) &&
        Fling_Receiver_BindListener(listener, port, &outPort) &&
        Sock_Listen(listener, 10)
    );
    if (!ok) goto err;

    printf("Listening on 0.0.0.0:%d...\n", outPort);
    *s = listener;
    return true;
err:
    Sock_Close(&listener);
    return false;
}

void Fling_Receiver_Exec(u16 port)
{
    struct sigaction sa = {0};
    struct pollfd fds[FLING_MAX_CLIENTS];
    Fling_ClientCtx clients[FLING_MAX_CLIENTS];
    Sock listener = SOCK_INIT, clientSock;
    int i;

    sa.sa_handler = Fling_Receiver_HandleStopSignal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    if (!Fling_Receiver_StartListener(port, &listener)) {
        return;
    }

    for (i = 0; i < FLING_MAX_CLIENTS; i++) {
        fds[i].fd = -1;
    }
    fds[0].fd = listener.fd;
    fds[0].events = POLLIN;

    /* Start accepting connections */
    while (!g_receiverStop) {
        if (poll(fds, FLING_MAX_CLIENTS, -1) < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            break;
        }

        if (fds[0].revents & POLLIN) {
            while (Sock_Accept(listener, &clientSock)) {
                Fling_Receiver_AddClient(clientSock, fds, clients);
            }
        }

        for (i = 1; i < FLING_MAX_CLIENTS; i++) {
            if (fds[i].fd != -1 && (fds[i].revents & (POLLIN | POLLERR | POLLHUP))) {
                Fling_Receiver_HandleClient(&clients[i]);
                if (clients[i].state == STATE_DONE || clients[i].state == STATE_ERROR) {
                    Fling_Receiver_CleanupClientCtx(&clients[i]);
                    fds[i].fd = -1;
                }
            }
        }
    }

    for (i = 1; i < FLING_MAX_CLIENTS; i++) {
        if (fds[i].fd != -1) {
            Fling_Receiver_CleanupClientCtx(&clients[i]);
        }
    }
    Sock_Close(&listener);

    printf("\nShutting down...\n");
}
