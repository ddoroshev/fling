#pragma once

typedef struct __attribute__((packed)) {
    u8 type;
    u16 mode;
    u16 nameLen;
    u64 fsize;
} Fling_NetHeader;

#define FLING_NET_HEADER_SIZE ((usize)sizeof(Fling_NetHeader))
#define FLING_CHUNK_SIZE (1024*256)
#define FLING_SOCKET_BUF_SIZE (1024*512)
#define FLING_ACK 0x23
