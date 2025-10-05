#ifndef _FILE_H_
#define _FILE_H_

#include "disk.h"
#include "fat.h"

typedef struct file_t
{
    // directory entry referring to the file
    dir_t meta;

    // the whole file
    char *buffer;
    int size;
} file_t;

file_t file_open(const char *path);
void file_read(file_t *f);
void file_close(file_t *f);

#endif
