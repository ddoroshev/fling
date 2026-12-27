#pragma once

#include <stdbool.h>

#include "file.h"
#include "sock.h"

bool Fling_Sender_Exec(const char *filename, const char *host, const char *port);
bool Fling_Sender_SendFile(File *f, Sock sock);
bool Fling_Sender_Connect(const char *host, const char *port, Sock *outSock);
