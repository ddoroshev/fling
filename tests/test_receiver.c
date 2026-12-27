#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "test.h"
#include "test_receiver.h"

static struct {
    Sock sock;
    char buf[FLING_CHUNK_SIZE * 2];
} Test_Receiver_Ctx;

static void Test_Receiver_PathTraversal(void)
{
    SETUP();

    int isFileOutside, isFileInside;
    const char *badName = "../" TEST_FNAME_PATH_TRAVERSAL;

    SEND_TLV_HDR(Test_Receiver_Ctx.sock, badName, 0);
    WAITABIT();

    isFileOutside = access("tests/" TEST_FNAME_PATH_TRAVERSAL, F_OK) == 0;
    isFileInside = access("tests/data/" TEST_FNAME_PATH_TRAVERSAL, F_OK) == 0;

    CHECK(!isFileOutside, "File was found outside the test dir");
    CHECK(!isFileInside, "File was found inside the test dir");

    TEARDOWN();
}

static void Test_Receiver_FileSizeMismatchActualSizeIsLarger1(void)
{
    SETUP();

    usize headerSize = 2, actualSize = 5;
    int fd;
    isize len;

    memset(Test_Receiver_Ctx.buf, 'a', actualSize);

    SEND_TLV_HDR(Test_Receiver_Ctx.sock, TEST_FNAME_SIZE_MISMATCH_1_1, headerSize);
    SEND(Test_Receiver_Ctx.sock, Test_Receiver_Ctx.buf, actualSize);

    WAITABIT();
    memset(Test_Receiver_Ctx.buf, 0, actualSize);
    OPEN(fd, "tests/data/" TEST_FNAME_SIZE_MISMATCH_1_1, O_RDONLY);
    len = read(fd, Test_Receiver_Ctx.buf, actualSize);
    CHECK(len >= 0, "Failed to read file");
    CHECK((usize)len == headerSize, "File size is incorrect (%zd)", len);
    close(fd);

    TEARDOWN();
}

static void Test_Receiver_FileSizeMismatchActualSizeIsLarger2(void)
{
    SETUP();

    usize headerSize = FLING_CHUNK_SIZE + 2, actualSize = FLING_CHUNK_SIZE + 5;
    int fd;
    isize len;
    memset(Test_Receiver_Ctx.buf, 'a', actualSize);

    /* Action */
    SEND_TLV_HDR(Test_Receiver_Ctx.sock, TEST_FNAME_SIZE_MISMATCH_1_2, headerSize);
    SEND(Test_Receiver_Ctx.sock, Test_Receiver_Ctx.buf, actualSize);

    /* Check */
    WAITABIT();
    memset(Test_Receiver_Ctx.buf, 0, actualSize);
    OPEN(fd, "tests/data/" TEST_FNAME_SIZE_MISMATCH_1_2, O_RDONLY);
    len = read(fd, Test_Receiver_Ctx.buf, actualSize);
    CHECK(len >= 0, "Failed to read file");
    CHECK((usize)len == headerSize, "File size is incorrect (%zd)", len);
    close(fd);

    TEARDOWN();
}

static void Test_Receiver_FileSizeMismatchActualSizeIsSmaller(void)
{
    SETUP();

    const char *path = "tests/data/" TEST_FNAME_SIZE_MISMATCH_2;
    usize headerSize = 5, actualSize = 3;
    int fd;
    isize len;

    memset(Test_Receiver_Ctx.buf, 'a', actualSize);

    /* Action */
    SEND_TLV_HDR(Test_Receiver_Ctx.sock, TEST_FNAME_SIZE_MISMATCH_2, headerSize);
    SEND(Test_Receiver_Ctx.sock, Test_Receiver_Ctx.buf, actualSize);

    /* Check */
    WAITABIT();
    memset(Test_Receiver_Ctx.buf, 0, headerSize);
    OPEN(fd, path, O_RDONLY);
    len = read(fd, Test_Receiver_Ctx.buf, headerSize);
    close(fd);
    CHECK(len >= 0, "Failed to read file");
    CHECK((usize)len == actualSize, "File size is incorrect (%zd)", len);

    Sock_Close(&Test_Receiver_Ctx.sock);
    WAITABIT();
    CHECK(access(path, F_OK) != 0, "Incomplete file was not deleted after disconnect");

    TEARDOWN();
}

void Test_Receiver_Run(void)
{
    Test_Receiver_PathTraversal();
    Test_Receiver_FileSizeMismatchActualSizeIsLarger1();
    Test_Receiver_FileSizeMismatchActualSizeIsLarger2();
    Test_Receiver_FileSizeMismatchActualSizeIsSmaller();
}
