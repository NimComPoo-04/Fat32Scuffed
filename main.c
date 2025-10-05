#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "test.h"

#include "fat.h"
#include "file.h"

 file_t files[100];
int file_count;

void thing(dir_t d)
{
    if(strncmp((const char *)d.DIR_name, ".          ", 11) == 0)
        fprintf(stdout, "\n");
    fprintf(stdout, "%s\t", (d.DIR_attr_directory ? "DIRECTORY" : "   FILE  "));
    fprintf(stdout, "%.11s\n", d.DIR_name);

    if(!d.DIR_attr_directory)
    {
        file_t f = { .meta = d, .buffer = NULL, .size = 0 };
        files[file_count++] = f;
    }
}

int main(int argc, char **argv)
{
    if(argc > 1 && strcmp(argv[1], "test") == 0)
        run_tests();

    fat32_open("data/disk_data");

    fprintf(stderr, "Reading Directory Entries Off the Disk: (Directories are read in reverse order.)\n\n");
    fat32_walk_directory(thing);

    fprintf(stderr, "\n\n\n");
    fprintf(stderr, "The Files That were listed from the Disk in no particular Order.\n\n");

    for(int i = 0; i < file_count; i++)
    {
        file_read(&files[i]);
        fprintf(stdout, "=====================================================\n");
        fprintf(stdout, "%32.11s\n", files[i].meta.DIR_name);
        fprintf(stdout, "=====================================================\n");
        fprintf(stdout, "%.*s\n", files[i].size, files[i].buffer);
        fprintf(stdout, "=====================================================\n");
    }

    fat32_close();

    return EXIT_SUCCESS;
}
