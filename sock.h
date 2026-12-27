#pragma once

#include <netdb.h>
#include <sys/socket.h>

typedef struct {
    int fd;
} Sock;

enum {
    SOCK_ERR = -1,
    SOCK_WOULDBLOCK = -2,
};

#define SOCK_INIT ((Sock){.fd=-1})

bool Sock_OpenTCP(Sock *s);
bool Sock_Connect(Sock s, struct addrinfo *addrInfo);
bool Sock_ShutdownWrite(Sock s);
void Sock_Close(Sock *s);

bool Sock_SetRecvBuf(Sock s, int size);
bool Sock_SetSendBuf(Sock s, int size);
bool Sock_SetNodelay(Sock s);
bool Sock_SetReuseaddr(Sock s);

bool Sock_Send(Sock s, const void *buf, usize len);
bool Sock_SetNonblocking(Sock s);
isize Sock_Recv(Sock s, void *buf, usize len);
bool Sock_Listen(Sock s, int backlog);
bool Sock_Accept(Sock listener, Sock *s);

bool Sock_Bind(Sock s, u16 port);
bool Sock_GetPort(Sock s, u16 *outPort);
