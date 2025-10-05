#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <ctype.h>

#include "disk.h"
#include "fat.h"

static fat32_t fs = {
    .bpb = {},
    .cFATSector = -1,
    .cFAT = {0},
    .data_sector_start = 0
};

void fat32_open(const char *name)
{
    disk_open(name);

    const char *bpb = disk_read(0);
    memcpy(&fs.bpb, bpb, sizeof(fs.bpb));

    bpb = disk_read(0);
    memcpy(&fs.bpb, bpb, sizeof(fs.bpb));

    // Reference Material for the structure and the functions : Microsoft FAT Specification

    int TotSec = 0;
    int FatSiz= 0;
    int RootDirSectors  = 0;

    RootDirSectors = (fs.bpb.BPB_RootEntCnt * 32 + (fs.bpb.BPB_BytsPerSec - 1)) / fs.bpb.BPB_BytsPerSec;

    if(fs.bpb.BPB_FATSz16)
        FatSiz = fs.bpb.BPB_FATSz16;
    else
        FatSiz = fs.bpb.BPB_FATSz32;

    if(fs.bpb.BPB_TotSec16)
        TotSec = fs.bpb.BPB_TotSec16;
    else
        TotSec = fs.bpb.BPB_TotSec32;

    int DataSec = TotSec - (fs.bpb.BPB_RsvdSecCnt + fs.bpb.BPB_NumFATs * FatSiz + RootDirSectors);

    int CountOfClusters = DataSec / fs.bpb.BPB_SecPerClus;

    if(CountOfClusters < 65525)
    {
        fprintf(stderr, "We only operate on fat32 filessytems\n");
        exit(1);
    }

    fs.data_sector_start = fs.bpb.BPB_RsvdSecCnt + (fs.bpb.BPB_NumFATs * FatSiz);
}

// We make an assumption that the disk is not heavily fragmented.
uint32_t fat32_next_cluster(uint32_t cluster)
{
    uint32_t sector = cluster / (fs.bpb.BPB_BytsPerSec / 4) + fs.bpb.BPB_RsvdSecCnt;
    uint32_t indx = (cluster % (fs.bpb.BPB_BytsPerSec / 4));

    if (fs.cFATSector == sector)
        return fs.cFAT[indx];

    fs.cFATSector = sector;

    const uint32_t *data = (void *)disk_read(fs.cFATSector);
    memcpy(fs.cFAT, data, SECTOR_SIZE);

    return fs.cFAT[indx];
}

int fat32_is_halt_cluster(uint32_t cluster)
{
    return (cluster | 7) == 0x0FFFFFFF;
}

const char *fat32_read(int cluster)
{
    // Cluster 2 means the first entry of the data region,
    int sector = fs.data_sector_start + ((cluster - 2) * fs.bpb.BPB_SecPerClus);
    return disk_read(sector);
}

// Ok so we are going to read the listing in the root directory
// We are also going to ignore long name directory entry stuff
void fat32_dump_root_directory()
{
    int current = fs.bpb.BPB_RootClus;

    fprintf(stderr, "sizeof of dir %ld\n", sizeof(dir_t));

    while(!fat32_is_halt_cluster(current))
    {
        const char *data = fat32_read(current);

        dir_t *root = (void *)data;
        int max_count = SECTOR_SIZE / sizeof(dir_t);

        while(root->DIR_name[0] && max_count)
        {
            if(root->DIR_attr_readonly &&
                    root->DIR_attr_hidden &&
                    root->DIR_attr_system &&
                    root->DIR_attr_volume_id)
            {
                // TODO: long names imma ignore this
            }
            else
            {
                fprintf(stderr, "%.11s\n", root->DIR_name);
            }

            root++;
            max_count--;
        }

        current = fat32_next_cluster(current);
    }
}


typedef struct basename_t
{
    const char *name;
    int len;
} basename_t;

basename_t extract_name(const char *path, int *pos)
{
    basename_t b;

    b.name = &path[*pos];
    b.len = *pos;
    while(path[*pos] != '/' && path[*pos] != '\0' && *pos < MAX_PATH_SIZE)
    {
        ++*pos;
    }
    b.len = *pos - b.len;

    return b;
}

static const char *fatify_name(const char *name)
{
    static char buffer[11];

    memset(buffer, ' ', sizeof buffer);

    int i = 0;
    for(i = 0; i < 8 && *name; i++)
    {
        if(*name == '.')
            break;
        else
        {
            buffer[i] = toupper(*name);
            name++;
        }
    }

    if(*name == '.')
    {
        i = 11 - 3;
        name++;
    }

    for(; i < 11 && *name; i++)
    {
        buffer[i] = toupper(*name);
        name++;
    }

    return buffer;
}

dir_t *fat32_read_dirent(int current, const char *name)
{
    while(!fat32_is_halt_cluster(current))
    {
        const char *data = fat32_read(current);

        dir_t *root = (void *)data;
        int max_count = SECTOR_SIZE / sizeof(dir_t);

        while(root->DIR_name[0] && max_count)
        {
            if(root->DIR_attr_readonly &&
                    root->DIR_attr_hidden &&
                    root->DIR_attr_system &&
                    root->DIR_attr_volume_id)
            {
                // TODO: long names imma ignore this
            }
            else
            {
                if(strncmp(name, (const char *)root->DIR_name, 11) == 0)
                    return root;
            }

            root++;
            max_count--;
        }

        current = fat32_next_cluster(current);
    }

    return NULL;
}

dir_t *fat32_find_file(const char *path)
{
    int pos = 0;
    int current = fs.bpb.BPB_RootClus;

    dir_t *found = NULL;

    while(pos < MAX_PATH_SIZE)
    {
        basename_t b = extract_name(path, &pos);

        if(b.len == 0)
            break;

        char tmp_name[MAX_PATH_SIZE];
        memcpy(tmp_name, b.name, b.len);
        tmp_name[b.len] = 0;

        const char *name = fatify_name(tmp_name);

        found = fat32_read_dirent(current, name);

        // Cant find it
        if(found == NULL)
            return NULL;

        if(path[pos] == 0)
            break;

        if(found->DIR_attr_directory)
            current = ((uint32_t)found->DIR_FstClusHI << 16) | found->DIR_FstClusLO;
        else
            return NULL;

        pos++;
    }

    return found;
}

void fat32_walk_directory(dir_func_t func)
{
    uint32_t current = fs.bpb.BPB_RootClus;

    // Thats enough i think
    static int directories[1024];
    int size = 0;

    directories[size++] = current;

    while(size)
    {
        current = directories[--size];
        int count = 0;

        while(!fat32_is_halt_cluster(current))
        {
            const char *data = fat32_read(current);

            dir_t *root = (void *)data;
            int max_count = SECTOR_SIZE / sizeof(dir_t);

            while(root->DIR_name[0] && max_count)
            {
                if(root->DIR_attr_readonly &&
                        root->DIR_attr_hidden &&
                        root->DIR_attr_system &&
                        root->DIR_attr_volume_id)
                {
                    // TODO: long names imma ignore this
                }
                else
                {
                    func(*root);
                }

                if(root->DIR_attr_directory && (count >= 2 || current == fs.bpb.BPB_RootClus))
                {
                    directories[size++] = ((uint32_t)root->DIR_FstClusHI << 16) | root->DIR_FstClusLO;
                }
                count++;

                root++;
                max_count--;
            }

            current = fat32_next_cluster(current);
        }
    }
}

void fat32_close()
{
    disk_close();
}

void fat32_dump_bpb()
{
    uint8_t *k = fs.bpb.BS_jmpBoot;
    uint32_t *d = fs.bpb.BPB_Reserved;

    printf("BS_jmpBoot     : %2x %2x %2x\n", k[0], k[1], k[2]);
    printf("BS_OEMName     : %.8s\n", fs.bpb.BS_OEMName);

    printf("BPB_BytsPerSec : %4x\n", fs.bpb.BPB_BytsPerSec);
    printf("BPB_SecPerClus : %4x\n", fs.bpb.BPB_SecPerClus);
    printf("BPB_RsvdSecCnt : %4x\n", fs.bpb.BPB_RsvdSecCnt);
    printf("BPB_NumFATs    : %4x\n", fs.bpb.BPB_NumFATs);

    printf("BPB_RootEntCnt : %4x\n", fs.bpb.BPB_RootEntCnt);
    printf("BPB_TotSec16   : %4x\n", fs.bpb.BPB_TotSec16);
    printf("BPB_Media      : %4x\n", fs.bpb.BPB_Media);

    printf("BPB_FATSz16    : %4x\n", fs.bpb.BPB_FATSz16);
    printf("BPB_SecPerTrk  : %4x\n", fs.bpb.BPB_SecPerTrk);
    printf("BPB_NumHeads   : %4x\n", fs.bpb.BPB_NumHeads);
    printf("BPB_HiddSec    : %4x\n", fs.bpb.BPB_HiddSec);

    printf("BPB_TotSec32   : %4x\n", fs.bpb.BPB_TotSec32);
    printf("BPB_FATSz32    : %4x\n", fs.bpb.BPB_FATSz32);
    printf("BPB_ExtFlags   : %4x\n", fs.bpb.BPB_ExtFlags);
    printf("BPB_FSVer      : %4x\n", fs.bpb.BPB_FSVer);
    printf("BPB_RootClus   : %4x\n", fs.bpb.BPB_RootClus);
    printf("BPB_FSInfo     : %4x\n", fs.bpb.BPB_FSInfo);
    printf("BPB_BkBootSec  : %4x\n", fs.bpb.BPB_BkBootSec);
    printf("BPB_Reserved   : %4x\n", d[0] | d[1] | d[2]);

    printf("BS_DrvNum      : %4x\n", fs.bpb.BS_DrvNum);
    printf("BS_Reserved1   : %4x\n", fs.bpb.BS_Reserved1);
    printf("BS_BootSig     : %4x\n", fs.bpb.BS_BootSig);
    printf("BS_VoLID       : %4x\n", fs.bpb.BS_VoLID);
    printf("BS_VoLLab      : %.11s\n", fs.bpb.BS_VoLLab);
    printf("BS_FilSysType  : %.8s\n", fs.bpb.BS_FilSysType);

    //printf("data_part1     : ", fs.bpb.data_part1);
    printf("signature      : %4x\n", fs.bpb.signature);
    //printf("data_part2     : ", fs.bpb.data_part2);    
}

const bpb_t *fat32_get_bpb()
{
    return &fs.bpb;
}
