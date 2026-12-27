#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ddv_walkdir.h>
#include <ddv_progress.h>

#include "fling.h"
#include "compat.h"
#include "sock.h"
#include "sender.h"

static struct addrinfo *Fling_Sender_GetAddrInfo(const char *host, const char *port)
{
    int err;
    struct addrinfo hints = {0}, *res;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    err = getaddrinfo(host, port, &hints, &res);
    if (err) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(err));
        return NULL;
    }
    return res;
}

bool Fling_Sender_Connect(const char *host, const char *port, Sock *outSock)
{
    bool ok;
    Sock sock = SOCK_INIT;
    struct addrinfo *addrInfo;

    addrInfo = Fling_Sender_GetAddrInfo(host, port);
    if (addrInfo == NULL) {
        goto err;
    }

    if (!Sock_OpenTCP(&sock)) {
        goto err_1;
    }

    Sock_SetSendBuf(sock, FLING_SOCKET_BUF_SIZE);
    Sock_SetNodelay(sock);

    DPRINT("connect...");

    /* TODO: Control the connect timeout */
    ok = Sock_Connect(sock, addrInfo);
    freeaddrinfo(addrInfo);
    if (!ok) {
        goto err;
    }
    *outSock = sock;
    return true;
err_1:
    freeaddrinfo(addrInfo);
err:
    Sock_Close(&sock);
    return false;
}

static isize Fling_Sender_SendFileToSock(File f, Sock sock, char *buf, usize length)
{
    isize bytesRead;

    bytesRead = File_Read(f, buf, length);
    if (bytesRead < 0) {
        return -1;
    }
    if (bytesRead == 0) {
        return 0;
    }

    if (!Sock_Send(sock, buf, (usize)bytesRead)) {
        return -1;
    }

    return bytesRead;
}

static bool Fling_Sender_SendFileContents(File *f, Sock sock)
{
    usize offset = 0, left, chunkSize;
    isize bytesSent;
    static char buf[FLING_CHUNK_SIZE] = {0};

    while (offset < f->size) {
        left = f->size - offset;
        chunkSize = FLING_CHUNK_SIZE <= left ? FLING_CHUNK_SIZE : left;
        bytesSent = Fling_Sender_SendFileToSock(*f, sock, buf, chunkSize);
        if (bytesSent <= 0) {
            return false;
        }
        offset += (usize)bytesSent;
        DDV_ProgressBarUpdate(offset, f->size);
    }

    return true;
}

bool Fling_Sender_SendFile(File *f, Sock sock)
{
    usize nameLen;
    Fling_NetHeader nh;

    nameLen = strlen(f->name);
    if (nameLen == 0 || nameLen > UINT16_MAX) {
        fprintf(stderr, "File name of incorrect length %zu\n", nameLen);
        return false;
    }
    nh.type = (u8)f->type;
    nh.mode = htons(f->mode);
    nh.nameLen = htons((u16)nameLen);
    nh.fsize = HostToNetU64(f->size);

    return (
        Sock_Send(sock, &nh, FLING_NET_HEADER_SIZE) &&
        Sock_Send(sock, f->name, nameLen) &&
        Fling_Sender_SendFileContents(f, sock)
    );
}

static bool Fling_Sender_SendFileWithProgress(File *f, Sock sock)
{
    printf("Sending %s\n", f->name);
    if (f->size > 0) {
        DDV_ProgressBarStart();
    }
    if (!Fling_Sender_SendFile(f, sock)) {
        DDV_ProgressBarCancel();
        return false;
    }
    DDV_ProgressBarStop(f->size);

    return true;
}

typedef struct {
    Sock sock;
} Fling_SendFileCtx;

static DDV_WalkdirStatus Fling_Sender_WalkdirCallback(DDV_WalkdirFile wdFile, void *ctx)
{
    CLEANUP(File_Close) File f = FILE_INIT;
    const Fling_SendFileCtx *sfCtx = ctx;

    if (wdFile.type == DDV_WALKDIR_SYMLINK) {
        fprintf(stderr, "Skipping symlink `%s` (not supported)\n", wdFile.relPath);
        return DDV_WALKDIR_CONTINUE;
    }

    if (!File_OpenAs(&f, wdFile.absPath, wdFile.relPath)) {
        fprintf(stderr, "Something was wrong when scanning the dir\n");
        return DDV_WALKDIR_STOP;
    }

    DPRINT("FNAME %s", f.name);
    if (!Fling_Sender_SendFileWithProgress(&f, sfCtx->sock)) {
        fprintf(stderr, "Something was wrong when sending the file\n");
        return DDV_WALKDIR_STOP;
    }
    return DDV_WALKDIR_CONTINUE;
}

static bool Fling_Sender_WaitAck(Sock sock)
{
    u8 ack = 0;
    isize n;

    n = Sock_Recv(sock, &ack, 1);
    if (n == 1 && ack == FLING_ACK) {
        return true;
    }
    if (n == 0) {
        fprintf(stderr, "Server failed or connection closed\n");
    } else if (n > 0) {
        fprintf(stderr, "Unexpected response from server: 0x%02x\n", ack);
    }
    return false;
}

bool Fling_Sender_Exec(const char *filename, const char *host, const char *port)
{
    bool ok;
    CLEANUP(Sock_Close) Sock sock = SOCK_INIT;
    CLEANUP(File_Close) File f = FILE_INIT;
    Fling_SendFileCtx ctx;

    if (!File_Open(&f, filename)) {
        return false;
    }
    if (!Fling_Sender_Connect(host, port, &sock)) {
        return false;
    }

    if (f.type == FILE_TYPE_DIR) {
        ctx.sock = sock;
        ok = DDV_Walkdir(filename, Fling_Sender_WalkdirCallback, &ctx);
    } else {
        ok = Fling_Sender_SendFileWithProgress(&f, sock);
    }
    if (!ok) return false;

    return Sock_ShutdownWrite(sock) && Fling_Sender_WaitAck(sock);
}
