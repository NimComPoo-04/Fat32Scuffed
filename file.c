#include <stdlib.h>
#include <stdio.h>
#include <memory.h>

#include "file.h"

void file_read(file_t *f)
{
    uint32_t cluster = ((uint32_t)f->meta.DIR_FstClusHI << 16) | f->meta.DIR_FstClusLO;

    while(!fat32_is_halt_cluster(cluster))
    {
        const char *data = fat32_read(cluster);

        f->buffer = realloc(f->buffer, f->size + SECTOR_SIZE);
        memcpy(f->buffer + f->size, data, SECTOR_SIZE);
        f->size += SECTOR_SIZE;

        cluster = fat32_next_cluster(cluster);
    }

    f->size = f->meta.DIR_FileSize;
}

file_t file_open(const char *path)
{
    file_t f = {0};
    dir_t *dirent = fat32_find_file(path);

    f.meta = *dirent;

    f.buffer = NULL;
    f.size = 0;

    return f;
}

void file_close(file_t *f)
{
    free(f->buffer);
}
