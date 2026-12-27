#pragma GCC diagnostic ignored "-Wunused-result"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

#include "test.h"
#include "test_e2e.h"
#include "test_receiver.h"
#include "test_file.h"
#include "test_safe_path.h"

int runSlowTests = 0;
pid_t g_pidTestServer;
int g_testFailures = 0;

static void Test_Run(void)
{
    Test_E2E_Run();
    Test_Receiver_Run();
    Test_File_Run();
    Test_IsSafePath_Run();
}

static void Test_Cleanup(void)
{
    int status;
    if (g_pidTestServer > 0) {
        kill(g_pidTestServer, SIGTERM);
        waitpid(g_pidTestServer, &status, 0);
    }
}

static void Test_HandleSigabrt(int sig)
{
    (void)sig;
    Test_Cleanup();
    _exit(1);
}

int main(int argc, const char *argv[])
{
    signal(SIGABRT, Test_HandleSigabrt);

    /* TODO Come up with more informative arguments */
    if (argc > 1 && argv[1][0] == 's') {
        runSlowTests = 1;
    }
    system("rm -rf tests/data/*");

    g_pidTestServer = fork();
    if (g_pidTestServer < 0) {
        perror("fork filer");
        return 1;
    } else if (g_pidTestServer == 0) {
        const char *flingPath = TEST_FLING_BIN[0] == '/' ? TEST_FLING_BIN : "../../" TEST_FLING_BIN;
        printf("Running fling in server mode...\n");
        if (chdir("tests/data") != 0) {
            perror("chdir");
            _exit(1);
        }
        execl(flingPath, TEST_FLING_BIN, "serve", (char *)NULL);
        perror("execl fling");
        _exit(1);
    } else {
        WAITABIT();
        Test_Run();
        Test_Cleanup();
        if (g_testFailures > 0) {
            printf("\n%d test(s) failed!\n", g_testFailures);
            return 1;
        }
        printf("Done testing - all tests passed!\n");
    }
    return 0;
}
