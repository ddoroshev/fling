#pragma once

#include <arpa/inet.h>

#include "../fling.h"
#include "../sock.h"
#include "../sender.h"
#include "../compat.h"

#define TEST_FNAME_PATH_TRAVERSAL    "fname-traversal.dat"
#define TEST_FNAME_SIZE_MISMATCH_1_1 "file-size-mismatch-1-1.dat"
#define TEST_FNAME_SIZE_MISMATCH_1_2 "file-size-mismatch-1-2.dat"
#define TEST_FNAME_SIZE_MISMATCH_2   "file-size-mismatch-2.dat"

#define SEND(sock, buf, size) \
    do { \
        if (send(sock.fd, buf, size, 0) < 0) { \
            perror("send"); \
            g_testFailures++; \
            goto _teardown; \
        } \
    } while (0)

#define SEND_TLV_HDR(sock, name_str, size_val) \
    do { \
        Fling_NetHeader nh; \
        u16 nlen = (u16)strlen(name_str); \
        nh.mode = htons(0644); \
        nh.type = (u8)FILE_TYPE_REGULAR; \
        nh.nameLen = htons(nlen); \
        nh.fsize = HostToNetU64(size_val); \
        SEND(sock, &nh, FLING_NET_HEADER_SIZE); \
        SEND(sock, name_str, nlen); \
    } while (0)

#define OPEN(fd, fname, mode) \
    do { \
        fd = open(fname, mode); \
        if (fd < 0) { \
            perror("open"); \
            g_testFailures++; \
            goto _teardown; \
        } \
    } while (0)

#define SETUP() do { \
    bool rc = Fling_Sender_Connect("127.0.0.1", "54321", &Test_Receiver_Ctx.sock); \
    assert(rc); \
} while (0)

#define TEARDOWN() \
_teardown: \
    do { Sock_Close(&Test_Receiver_Ctx.sock); } while (0)

void Test_Receiver_Run(void);
