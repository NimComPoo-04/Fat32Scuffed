#include <stdio.h>
#include <signal.h>
#include <memory.h>
#include <assert.h>

#include <sys/stat.h>

#include "disk.h"


static FILE *disk;
static int disk_cursor;
static int disk_size;

static int sector_to_offset(int lba)
{
    // because lba starts from 1 goes uptil 2^48 or whatever
    return lba * SECTOR_SIZE;
}

static void change_sector(int lba)
{
    if(lba != -1)
    {
        disk_cursor = sector_to_offset(lba);
        fseek(disk, disk_cursor, SEEK_SET);
    }

    assert((lba < disk_size / SECTOR_SIZE && lba >= 0) || lba == -1);
}

const char *disk_read(int sector)
{
    static char buffer[SECTOR_SIZE] = {0};

    // change the position of the cursor?
    change_sector(sector);

    // read the thing
    memset(buffer, 0, SECTOR_SIZE);
    fread(buffer, SECTOR_SIZE, 1, disk);

    // Move the cursor forward
    disk_cursor += SECTOR_SIZE;

    return buffer;
}

void disk_write(int sector, char *data)
{
    (void)sector;
    (void)data;

    fprintf(stderr, "TODO: Not implemented Yet.");
    raise(SIGTRAP);
}

void disk_open(const char *file)
{
    // No need to worry OS caches the file
    disk = fopen(file, "rb+");
    disk_cursor = 0;

    struct stat file_status;
    int fd = fileno(disk);
    fstat(fd, &file_status);

    disk_size = file_status.st_size;
}

void disk_close()
{
    fclose(disk);
}
