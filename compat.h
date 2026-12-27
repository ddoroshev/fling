#pragma once

#include <arpa/inet.h>

#ifdef __linux__
    #include <endian.h>
#elif !defined(__APPLE__)
    #include <sys/endian.h>
#endif

#ifdef __clang__
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wunused-function"
#endif

static inline u64 HostToNetU64(u64 value)
{
#ifdef __APPLE__
    return htonll(value);
#else
    return htobe64(value);
#endif
}

static inline u64 NetToHostU64(u64 value)
{
#ifdef __APPLE__
    return ntohll(value);
#else
    return be64toh(value);
#endif
}

#ifdef __clang__
    #pragma clang diagnostic pop
#endif
