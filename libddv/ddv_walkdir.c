#include <errno.h>
#include <fts.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "ddv_walkdir.h"

static int FTSENT_Compare(const FTSENT **a, const FTSENT **b)
{
    int aIsDir, bIsDir;

    aIsDir = S_ISDIR((*a)->fts_statp->st_mode);
    bIsDir = S_ISDIR((*b)->fts_statp->st_mode);
    if (aIsDir && !bIsDir) {
        return -1;
    }
    if (!aIsDir && bIsDir) {
        return 1;
    }

    return strcmp((*a)->fts_name, (*b)->fts_name);
}

static bool FTSENT_Process(FTS *fts, FTSENT *ent, usize prefixLen, DDV_WalkdirCallback cb, void *ctx)
{
    char *relPath;
    DDV_WalkdirStatus cbStatus;
    DDV_WalkdirFile wdFile;

    switch (ent->fts_info) {
    case FTS_F:
        wdFile.type = DDV_WALKDIR_FILE;
        break;
    case FTS_D:
        wdFile.type = DDV_WALKDIR_DIR;
        break;
    case FTS_SL:
    case FTS_SLNONE:
        wdFile.type = DDV_WALKDIR_SYMLINK;
        break;
    default:
        return true;
    }

    relPath = ent->fts_path + prefixLen;
    if (*relPath == '\0') {
        return true;
    }
    if (*relPath == '/') {
        relPath++;
    }
    wdFile.absPath = ent->fts_path;
    wdFile.relPath = relPath;
    wdFile.name = ent->fts_name;

    cbStatus = cb(wdFile, ctx);

    if (cbStatus == DDV_WALKDIR_STOP) {
        return false;
    }
    if (cbStatus == DDV_WALKDIR_SKIP_DIR) {
        fts_set(fts, ent, FTS_SKIP);
    }

    return true;
}

bool DDV_Walkdir(const char *path, DDV_WalkdirCallback cb, void *ctx)
{
    char *absPath, *slash;
    usize prefixLen = 0;
    bool rc = false;
    FTS *fts;
    FTSENT *ent;

    absPath = realpath(path, NULL);
    if (absPath == NULL) {
        return false;
    }

    slash = strrchr(absPath, '/');
    if (slash) {
        prefixLen = (usize)(slash - absPath) + 1;
    }
    fts = fts_open((char *[]){absPath, NULL}, FTS_NOCHDIR | FTS_PHYSICAL, FTSENT_Compare);
    if (fts == NULL) {
        goto fin;
    }

    while (1) {
        errno = 0;
        ent = fts_read(fts);
        if (ent == NULL) {
            if (errno == 0) {
                rc = true;
            }
            break;
        }

        if (!FTSENT_Process(fts, ent, prefixLen, cb, ctx)) {
            errno = ECANCELED;
            break;
        }
    }

    fts_close(fts);
fin:
    free(absPath);
    return rc;
}
