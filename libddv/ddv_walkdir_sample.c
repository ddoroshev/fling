#include <stdio.h>
#include <string.h>

#include "include/ddv_walkdir.h"

DDV_WalkdirStatus PrintFile(DDV_WalkdirFile f, void *ctx)
{
    (void)ctx;
    printf("%d, %s,\t%s\n", f.type, f.absPath, f.relPath);
    /* let's pretend we're looking for Doxyfile */
    if (strcmp(f.name, "Doxyfile") == 0) {
        return DDV_WALKDIR_STOP;
    }
    /* ignore .git dir */
    if (f.type == DDV_WALKDIR_DIR && strcmp(f.name, ".git") == 0) {
        printf(".git detected\n");
        return DDV_WALKDIR_SKIP_DIR;
    }
    return DDV_WALKDIR_CONTINUE;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Usage: %s <path>\n", argv[0]);
        return 1;
    }
    char *path = argv[1];
    bool rc = DDV_Walkdir(path, PrintFile, NULL);
    if (!rc) {
        perror("DDV_Walkdir");
        return 1;
    }
    return 0;
}
