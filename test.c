#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <assert.h>

// To get the size of the damn file
#include <sys/stat.h>

#include "disk.h"
#include "fat.h"
#include "file.h"

char *read_whole_file(const char *name, int *size)
{
    FILE *f = fopen(name, "rb+");

    struct stat file_status;
    int fd = fileno(f);
    fstat(fd, &file_status);

    int len = file_status.st_size;

    // Read the whole file
    char *buffer = malloc(len);
    fread(buffer, len, 1, f);

    // Close the file
    fclose(f);

    if(size)
        *size = len;

    return buffer;
}

void dump_data(char *data, char *other)
{
    for(int i = 0; i < 100; i++, data++, other++)
        fprintf(stderr, "%d %d  ", *data, *other);
}

// Check if reading the file makes sense
int disk_read_test()
{
    int size = 0;
    const char *name = RANDOM_DATA_FILE; // Defined in the makefile

    // We have read the whole thing
    char *buffer = read_whole_file(name, &size);

    disk_open(name);

    int sectors = size / SECTOR_SIZE;
    int current = 0;

    // read clusters of 2 Sectors and do it multiple times

    while(current < sectors)
    {
        const char *data;

        data = disk_read(current);
        if(memcmp(data, buffer + current * SECTOR_SIZE, SECTOR_SIZE) != 0)
            return 0;
        current++;

        data = disk_read(-1);
        if(memcmp(data, buffer + current * SECTOR_SIZE, SECTOR_SIZE) != 0)
            return 0;
        current++;
    }

    disk_close();
    free(buffer);

    return 1;
}

int fat32_read_test()
{
    const char *name = DISK_DATA_FILE;

    fat32_open(name);

    // fat32_dump_bpb();
    // Simple test would be to check the values that are consistent
    const bpb_t *bpb = fat32_get_bpb();

    if(strncmp((const char *)bpb->BS_FilSysType, "FAT32   ", 8) != 0) return 0;
    if(bpb->BS_jmpBoot[0] != 0xEB && bpb->BS_jmpBoot[0] != 0xE9) return 0;
    if(bpb->signature != 0xAA55) return 0;
    if(bpb->BS_Reserved1 != 0) return 0;
    if((bpb->BPB_Reserved[0] | bpb->BPB_Reserved[1] | bpb->BPB_Reserved[2]) != 0) return 0;
    if(bpb->BPB_FSVer != 0) return 0;

    // Read the first FAT block, it will have the ROOT directory info and the 
    // Known value

    if(fat32_next_cluster(0) != (0xFFFFF00 | bpb->BPB_Media)) return 0;
    if(fat32_next_cluster(1) != 0xFFFFFFF) return 0;

    if(!fat32_find_file("main.c")) return 0;
    if(!fat32_find_file("other/graphs.tex")) return 0;
    if(fat32_find_file("random")) return 0;
    if(fat32_find_file("other/graphs.tex/bother")) return 0;

    file_t f = file_open("other/graphs.tex");
    file_read(&f);

    int new_size = 0;
    name = "data/graphs.tex";

    char *test_file = read_whole_file(name, &new_size);

    if(new_size == f.size && memcmp(test_file, f.buffer, new_size) != 0) return 0;

    free(test_file);
    file_close(&f);

    fat32_close(name);

    return 1;
}

void run_tests()
{
    fprintf(stderr, "\n");
    fprintf(stderr, "Disk Read Test === %s\n", (disk_read_test() ? "Success" : "Faliure"));
    fprintf(stderr, "FAT  Read Test === %s\n", (fat32_read_test() ? "Success" : "Faliure"));
    fprintf(stderr, "\n");
}
