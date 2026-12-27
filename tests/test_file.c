#pragma GCC diagnostic ignored "-Wunused-result"

#include <string.h>

#include "../fling.h"
#include "../sock.h"
#include "../file.h"
#include "../sender.h"

#include "test.h"
#include "test_file.h"

static void Test_File_Open_Success(void)
{
    CLEANUP(File_Close) File f = FILE_INIT;
    bool resFileOpen;
    int rc;

    resFileOpen = File_Open(&f, "tests/gen-data/" FILE_NAME_1M);

    CHECK(resFileOpen, "Unexpected File_Open result code: %d", resFileOpen);
    rc = strcmp(f.name, FILE_NAME_1M);
    CHECK(rc == 0, "Unexpected strcmp result code: %d", rc);
    CHECK(f.size == 1024 * 1024, "Unexpected file size: %zu", f.size);
}

static void Test_File_Open_NotFound(void)
{
    CLEANUP(File_Close) File f = FILE_INIT;
    bool rc;

    rc = File_Open(&f, "tests/gen-data/foobar");

    CHECK(!rc, "Unexpected result code: %d", rc);
}

static void Test_File_Open_Dir(void)
{
    CLEANUP(File_Close) File f = FILE_INIT;
    bool rc;

    rc = File_Open(&f, "tests/gen-data");

    CHECK(rc, "Unexpected result code: %d", rc);
}

static void Test_File_Open_UnsupportedDev(void)
{
    CLEANUP(File_Close) File f = FILE_INIT;
    bool rc;

    rc = File_Open(&f, "/dev/null");

    CHECK(!rc, "Unexpected result code: %d", rc);
}

static void Test_File_Open_255(void)
{
    CLEANUP(File_Close) File f = FILE_INIT;
    bool resFileOpen;
    int rc;

    resFileOpen = File_Open(&f, "tests/gen-data/" FILE_NAME_255);

    CHECK(resFileOpen, "Unexpected result code: %d", resFileOpen);
    rc = strcmp(f.name, FILE_NAME_255);
    CHECK(rc == 0, "Unexpected result code: %d", rc);
    CHECK(f.size == 0, "Unexpected file size: %zu", f.size);
}

static void Test_File_Close_Success(void)
{
    File f = FILE_INIT;
    File_Open(&f, "tests/gen-data/" FILE_NAME_1M);

    File_Close(&f);

    CHECK(f.fd == -1, "Unexpected fd: %d", f.fd);
}

static void Test_File_Close_NotOpened(void)
{
    File f = FILE_INIT;

    File_Close(&f);

    CHECK(f.fd == -1, "Unexpected fd: %d", f.fd);
}

static void Test_File_Send_ConcurrentAppend(void)
{
    int fds[2];
    bool rc;
    CLEANUP(Sock_Close) Sock sender = SOCK_INIT;
    CLEANUP(Sock_Close) Sock receiver = SOCK_INIT;
    CLEANUP(File_Close) File f = FILE_INIT;
    char recvBuf[1024];
    usize totalReceived = 0, expectedSize;
    isize b;

    socketpair(AF_UNIX, SOCK_STREAM, 0, fds);
    sender.fd = fds[0];
    receiver.fd = fds[1];
    system("printf '0123456789' > tests/gen-data/append_test.dat");

    File_Open(&f, "tests/gen-data/append_test.dat");
    system("printf 'ABCDEFGHIJ' >> tests/gen-data/append_test.dat");

    rc = Fling_Sender_SendFile(&f, sender);
    CHECK(rc, "Fling_Sender_SendFile failed");

    while ((b = recv(receiver.fd, recvBuf, sizeof(recvBuf), MSG_DONTWAIT)) > 0) {
        totalReceived += (usize)b;
    }

    expectedSize = FLING_NET_HEADER_SIZE + strlen(f.name) + 10;
    CHECK(totalReceived == expectedSize, "Sent %zu bytes, expected %zu", totalReceived, expectedSize);
}

static void Test_File_OpenAs(void)
{
    CLEANUP(File_Close) File f = FILE_INIT;
    bool rc;

    rc = File_OpenAs(&f, "tests/gen-data/" FILE_NAME_1M, "custom/path.dat");

    CHECK(rc, "Unexpected rc: %d", rc);
    CHECK(strcmp(f.name, "custom/path.dat") == 0, "Unexpected file name: %s", f.name);
    CHECK(f.size == 1024 * 1024, "Unexpected file size: %zu", f.size);
}

void Test_File_Run(void)
{
    Test_File_Open_Success();
    Test_File_Open_NotFound();
    Test_File_Open_Dir();
    Test_File_Open_UnsupportedDev();
    Test_File_Open_255();
    Test_File_OpenAs();
    Test_File_Close_Success();
    Test_File_Close_NotOpened();
    Test_File_Send_ConcurrentAppend();
}
