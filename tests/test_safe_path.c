#include "test_safe_path.h"
#include "test.h"

#include "../path.h"

typedef struct {
    const char *path;
    usize len;
} IsSafePath_TestCase;

#define TC(s) { (s), sizeof(s) - 1 }

static const IsSafePath_TestCase validCases[] = {
    TC("a"),
    TC("a/b/c.txt"),
    TC(".hidden/..hidden/file."),
    TC("..."),
    TC("dir/.../file"),
    TC("a/b../c"),
    TC("~/file.txt"),
    TC("carpeta/año.txt"),
    {"a/b/..", 3},
};

static const IsSafePath_TestCase invalidCases[] = {
    TC(""),
    TC("/"),
    TC("/etc/passwd"),
    TC("a//b"),
    TC("a/b/"),
    TC("."),
    TC(".."),
    TC("./file.txt"),
    TC("../etc/passwd"),
    TC("a/./b"),
    TC("a/../b"),
    TC("a/."),
    TC("a/.."),
    TC(".../.."),
    TC("\0a"),
    TC("foo\0bar"),
    TC("file.txt\0"),
    {"a/b/c", 0},
    {".a", 1},
    {"a/..b", 4},
};

static void Test_IsSafePath_Valid(void)
{
    usize count = sizeof(validCases) / sizeof(validCases[0]);
    for (usize i = 0; i < count; i++) {
        IsSafePath_TestCase testCase = validCases[i];
        bool res = IsPathSafe(testCase.path, testCase.len);
        CHECK(res == true, "`%s`: expected 1, actual %d", testCase.path, res);
    }
}

static void Test_IsSafePath_Invalid(void)
{
    usize count = sizeof(invalidCases) / sizeof(invalidCases[0]);
    for (usize i = 0; i < count; i++) {
        IsSafePath_TestCase testCase = invalidCases[i];
        bool res = IsPathSafe(testCase.path, testCase.len);
        CHECK(res == false, "`%s`: expected 0, actual %d", testCase.path, res);
    }
}

static void Test_IsSafePath_Empty(void)
{
    CHECK(!IsPathSafe(NULL, 0), "NULL path should not be valid");
    CHECK(!IsPathSafe(NULL, 5), "NULL path should not be valid");
}

void Test_IsSafePath_Run(void)
{
    Test_IsSafePath_Valid();
    Test_IsSafePath_Invalid();
    Test_IsSafePath_Empty();
}
