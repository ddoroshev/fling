#pragma once

#include <stdbool.h>

typedef enum {
    DDV_WALKDIR_FILE,
    DDV_WALKDIR_DIR,
    DDV_WALKDIR_SYMLINK,
} DDV_WalkdirFileType;

typedef struct {
    DDV_WalkdirFileType type;
    const char *absPath;
    const char *relPath;
    const char *name;
} DDV_WalkdirFile;

typedef enum {
    DDV_WALKDIR_CONTINUE,
    DDV_WALKDIR_SKIP_DIR,
    DDV_WALKDIR_STOP,
} DDV_WalkdirStatus;

typedef DDV_WalkdirStatus (*DDV_WalkdirCallback)(DDV_WalkdirFile, void *ctx);
bool DDV_Walkdir(const char *path, DDV_WalkdirCallback, void *ctx);
