#pragma once

#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

#ifndef TEST_FLING_BIN
#define TEST_FLING_BIN "bin/fling"
#endif

#define OK      "\033[0;32mOK\033[0m"
#define FAIL    "\033[0;31mFAIL\033[0m"
#define ERROR   "\033[0;31mERROR\033[0m"
#define SKIPPED "\033[0;94mSKIPPED\033[0m"

#define SKIP(msg) do { \
    printf(SKIPPED " [%s:%s]: %s\n", __FILE__, __func__, msg); \
    return; \
} while (0)

extern int g_testFailures;

#define CHECK(chk, fmt, ...) do { \
    if (chk) { \
        printf(OK "   [%s:%s] - " #chk "\n", __FILE__, __func__); \
    } else { \
        printf(FAIL " [%s:%s] - " #chk " - " fmt "\n", __FILE__, __func__, ##__VA_ARGS__); \
        g_testFailures++; \
    } \
} while (0)

#define WAITABIT() usleep(200000)

extern int runSlowTests;
extern pid_t g_pidTestServer;
