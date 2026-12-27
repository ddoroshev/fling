#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <libgen.h>
#include <sys/stat.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>

#include "file.h"

static bool File_Init(File *f, const char *path, int fd, struct stat fileStat, const char *displayName)
{
    if (S_ISREG(fileStat.st_mode)) {
        f->type = FILE_TYPE_REGULAR;
        f->size = (usize)fileStat.st_size;
    } else {  /* is dir */
        f->type = FILE_TYPE_DIR;
        f->size = 0;
    }
    f->mode = (u16)(fileStat.st_mode & 0777);

    if (displayName == NULL) {
        char *tmp = strdup(path);
        if (!tmp) {
            perror("strdup");
            return false;
        }
        f->name = strdup(basename(tmp));
        free(tmp);
    } else {
        f->name = strdup(displayName);
    }

    if (!f->name) {
        perror("strdup");
        return false;
    }

    f->fd = fd;
    return true;
}

bool File_OpenAs(File *f, const char *path, const char *displayName)
{
    int fd;
    struct stat fileStat;

    if ((fd = open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW)) < 0) {
        if (errno == ELOOP) {
            fprintf(stderr, "%s is a symlink (not supported)\n", path);
        } else {
            perror("open");
        }
        goto err;
    }
    if (fstat(fd, &fileStat) == -1) {
        perror("fstat");
        goto err_1;
    }
    if (!(S_ISREG(fileStat.st_mode) || S_ISDIR(fileStat.st_mode))) {
        fprintf(stderr, "%s is not a regular file or directory\n", path);
        goto err_1;
    }
    if (!File_Init(f, path, fd, fileStat, displayName)) {
        goto err_1;
    }
    return true;
err_1:
    close(fd);
err:
    return false;
}

bool File_Create(File *f)
{
    int fd = open(f->name, O_WRONLY | O_CREAT | O_TRUNC, f->mode);
    if (fd < 0) {
        perror("open");
        return false;
    }
    if (fchmod(fd, f->mode) < 0) {
        perror("fchmod");
        close(fd);
        return false;
    }
    f->fd = fd;
    return true;
}

bool File_Open(File *f, const char *path)
{
    return File_OpenAs(f, path, NULL);
}

isize File_Read(File f, void *buf, usize length)
{
    isize bytesRead;
    while (1) {
        bytesRead = read(f.fd, buf, length);
        if (bytesRead >= 0) {
            break;
        }
        if (errno == EINTR) {
            continue;
        }

        perror("read");
        return -1;
    }

    return bytesRead;
}

isize File_Write(File f, const void *buf, usize length)
{
    isize bytesWritten;
    while (1) {
        bytesWritten = write(f.fd, buf, length);
        if (bytesWritten >= 0) {
            break;
        }
        if (errno == EINTR) {
            continue;
        }

        perror("write");
        return -1;
    }
    return bytesWritten;
}

void File_Delete(File *f)
{
    if (f->type != FILE_TYPE_REGULAR || f->fd < 0 || f->name == NULL) {
        return;
    }
    close(f->fd);
    unlink(f->name);
    free(f->name);
    *f = FILE_INIT;
}

void File_Close(File *f)
{
    if (f->fd >= 0) {
        close(f->fd);
    }
    free(f->name);
    *f = FILE_INIT;
}
