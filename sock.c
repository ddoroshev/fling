#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <string.h>
#include <fcntl.h>
#include <stdio.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>

#include "sock.h"

static bool Sock_SetOptionEx(Sock s, int level, int opt, int val, const char *);

#define Sock_SetOption(s, level, opt, val) \
    Sock_SetOptionEx(s, level, opt, val, #opt)

bool Sock_OpenTCP(Sock *s)
{
    int sock;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return false;
    }
    s->fd = sock;
#ifdef SO_NOSIGPIPE
    Sock_SetOption(*s, SOL_SOCKET, SO_NOSIGPIPE, 1);
#endif
    return true;
}

bool Sock_Connect(Sock s, struct addrinfo *addrInfo)
{
    if (connect(s.fd, addrInfo->ai_addr, addrInfo->ai_addrlen) < 0) {
        perror("connect");
        return false;
    }
    return true;
}

static bool Sock_SetOptionEx(Sock s, int level, int opt, int val, const char *optname)
{
    if (setsockopt(s.fd, level, opt, &val, sizeof(val)) < 0) {
        fprintf(stderr, "setsockopt %s: %s\n", optname, strerror(errno));
        return false;
    }
    return true;
}

bool Sock_SetRecvBuf(Sock s, int size)
{
    return Sock_SetOption(s, SOL_SOCKET, SO_RCVBUF, size);
}

bool Sock_SetSendBuf(Sock s, int size)
{
    return Sock_SetOption(s, SOL_SOCKET, SO_SNDBUF, size);
}

bool Sock_SetNodelay(Sock s)
{
    return Sock_SetOption(s, IPPROTO_TCP, TCP_NODELAY, 1);
}

bool Sock_SetReuseaddr(Sock s)
{
    return Sock_SetOption(s, SOL_SOCKET, SO_REUSEADDR, 1);
}

bool Sock_SetNonblocking(Sock s)
{
    int flags;

    flags = fcntl(s.fd, F_GETFL, 0);
    if (flags < 0) {
        perror("fcntl F_GETFL");
        return false;
    }
    if (fcntl(s.fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl F_SETFL");
        return false;
    }
    return true;
}

bool Sock_Send(Sock s, const void *buf, usize len)
{
    usize totalSent = 0;
    isize sent;
    const char *p = buf;
    int flags;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL;
#else
    flags = 0;
#endif

    while (totalSent < len) {
        sent = send(s.fd, p + totalSent, len - totalSent, flags);
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("send");
            return false;
        }
        if (sent == 0) {
            fprintf(stderr, "send: connection closed\n");
            return false;
        }
        totalSent += (usize)sent;
    }
    return true;
}

bool Sock_ShutdownWrite(Sock s)
{
    if (shutdown(s.fd, SHUT_WR) < 0) {
        perror("shutdown");
        return false;
    }
    return true;
}

isize Sock_Recv(Sock s, void *buf, usize len)
{
    isize bytesRead;
    while (1) {
        bytesRead = recv(s.fd, buf, len, 0);
        if (bytesRead >= 0) {
            break;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return SOCK_WOULDBLOCK;
        }

        perror("recv");
        return SOCK_ERR;
    }
    return bytesRead;
}

bool Sock_Listen(Sock s, int backlog)
{
    if (listen(s.fd, backlog) < 0) {
        perror("listen");
        return false;
    }
    return true;
}

bool Sock_Bind(Sock s, u16 port)
{
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(port),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };

    if (bind(s.fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        return false;
    }
    return true;
}

bool Sock_Accept(Sock listener, Sock *s)
{
    int sock;
    struct sockaddr_in clientAddr;
    socklen_t clientAddrLen = sizeof(clientAddr);
    char clientIp[INET_ADDRSTRLEN];

    sock = accept(listener.fd, (struct sockaddr *)&clientAddr, &clientAddrLen);
    if (sock < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("accept");
        }
        return false;
    }

    inet_ntop(AF_INET, &(clientAddr.sin_addr), clientIp, INET_ADDRSTRLEN);
    printf("Accepted connection from client of %s:%d\n",
           clientIp, ntohs(clientAddr.sin_port));

    s->fd = sock;
    return true;
}

bool Sock_GetPort(Sock s, u16 *outPort)
{
    struct sockaddr_in addr = {0};
    socklen_t len = sizeof(addr);

    if (getsockname(s.fd, (struct sockaddr *)&addr, &len) < 0) {
        perror("getsockname");
        return false;
    }

    *outPort = ntohs(addr.sin_port);
    return true;
}

void Sock_Close(Sock *s)
{
    if (s->fd < 0) {
        return;
    }
    close(s->fd);
    s->fd = -1;
}

