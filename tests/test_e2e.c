#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

#include "test_e2e.h"

#define FNAME_CONC "conc%d.dat"
#define FNAME_CONC_SRC "tests/gen-data/" FNAME_CONC
#define FNAME_CONC_DST "tests/data/" FNAME_CONC

static void Test_E2E_ConcurrentSends(void)
{
    pid_t pids[3];
    int status;

    system("rm -rf tests/data/*");
    for (int i = 0; i < 3; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            char cmd[256];
            snprintf(cmd, sizeof(cmd),
                     "'" TEST_FLING_BIN "' send " FNAME_CONC_SRC
                     " 127.0.0.1 54321 > /dev/null", i + 1);
            _exit(system(cmd) == 0 ? 0 : 1);
        }
    }

    for (int i = 0; i < 3; i++) {
        waitpid(pids[i], &status, 0);
        CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0,
              "send failed for " FNAME_CONC_SRC, i + 1);
    }

    for (int i = 1; i <= 3; i++) {
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "diff " FNAME_CONC_DST " " FNAME_CONC_SRC, i, i);
        int rc = system(cmd);
        CHECK(rc == 0, "diff failed for " FNAME_CONC_SRC, i);
    }
}

static void Test_E2E_SendFile(const char *fname)
{
    int rc;
    char cmd[1000];

    snprintf(cmd, sizeof(cmd), "'" TEST_FLING_BIN "' send tests/gen-data/%s 127.0.0.1 54321", fname);
    rc = system(cmd);
    CHECK(rc == 0, "send failed for %s", fname);

    snprintf(cmd, sizeof(cmd), "diff tests/data/%s tests/gen-data/%s", fname, fname);
    rc = system(cmd);
    CHECK(rc == 0, "diff failed for %s", fname);
}

static void Test_E2E_SendFiles(void)
{
    system("rm -rf tests/data/*");
    Test_E2E_SendFile("file-0.dat");
    Test_E2E_SendFile("file-1k.dat");
    Test_E2E_SendFile("file-1M.dat");
    Test_E2E_SendFile("file-10M.dat");

    if (runSlowTests) {
        Test_E2E_SendFile("file-100M.dat");
        Test_E2E_SendFile("file-1G.dat");
        Test_E2E_SendFile("file-5G.dat");
        Test_E2E_SendFile("file-10G.dat");
    }
}

static void Test_E2E_SendDir(void)
{
    int rc;
    const char dirname[] = "dir1";
    char cmd[1000];

    system("rm -rf tests/data/*");
    snprintf(cmd, sizeof(cmd), "'" TEST_FLING_BIN "' send tests/gen-data/%s 127.0.0.1 54321", dirname);
    rc = system(cmd);
    CHECK(rc == 0, "send failed for %s", dirname);

    snprintf(cmd, sizeof(cmd), "diff -qar tests/data/%s tests/gen-data/%s", dirname, dirname);
    rc = system(cmd);
    CHECK(rc == 0, "diff failed for %s", dirname);
}

void Test_E2E_Run(void)
{
    Test_E2E_SendFiles();
    Test_E2E_SendDir();
    Test_E2E_ConcurrentSends();
}
