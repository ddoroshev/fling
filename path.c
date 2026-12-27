#include <string.h>

#include "path.h"

static inline bool IsFragSafe(const char *frag, usize len)
{
    return !(
        (len == 0) ||
        (len == 1 && frag[0] == '.') ||
        (len == 2 && frag[0] == '.' && frag[1] == '.')
    );
}

bool IsPathSafe(const char *path, usize pathLen)
{
    usize start = 0, end = 0;

    if (path == NULL || pathLen == 0) {
        return false;
    }
    if (memchr(path, '\0', pathLen) != NULL) {
        return false;
    }

    for (; end < pathLen; end++) {
        if (path[end] != '/') {
            continue;
        }
        if (!IsFragSafe(&path[start], end - start)) {
            return false;
        }
        start = end + 1;
    }

    return IsFragSafe(&path[start], end - start);
}
