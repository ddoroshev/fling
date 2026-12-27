#pragma once

typedef enum {
    FILE_TYPE_NONE = 0,
    FILE_TYPE_REGULAR,
    FILE_TYPE_DIR,
} FileType;

typedef struct {
    FileType type;
    u16 mode;
    char *name;
    usize size;
    int fd;
} File;

#define FILE_INIT ((File){.fd=-1})

bool File_Open(File *f, const char *path);
bool File_OpenAs(File *f, const char *path, const char *displayName);
bool File_Create(File *f);
isize File_Read(File f, void *buf, usize length);
isize File_Write(File f, const void *buf, usize length);
void File_Delete(File *f);
void File_Close(File *f);
