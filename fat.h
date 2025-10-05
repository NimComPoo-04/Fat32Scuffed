#ifndef _FAT_H_
#define _FAT_H_

#include <stdint.h>
#include "disk.h"

// This whole implementation goes off the assumption that Clusters are the same
// size as sectors. Bad assumption but don't care 🤣 

// Reference Material for the structure and the functions : Microsoft FAT Specification

// 0 - Reserve Region
// 1 - FAT Region
// 2 - Root Directory Region (if FAT 12/16)
// 3 - File and Directory Data region

#pragma pack(push, 1)
typedef struct bpb_t {

    uint8_t  BS_jmpBoot[3]; // Jump location (boot code)
    uint8_t  BS_OEMName[8]; // OEM Name

    uint16_t BPB_BytsPerSec;    // Bytes Per Sector
    uint8_t  BPB_SecPerClus;    // Sector Per Cluster
    uint16_t BPB_RsvdSecCnt;    // Reserved Sector Count
    uint8_t  BPB_NumFATs;       // Number of FATs on the volume

    uint16_t BPB_RootEntCnt;    // Root Directory Entries Count
    uint16_t BPB_TotSec16;      // All the sectors in the FAT (can be zero then TotSec32 is not zero)
    uint8_t  BPB_Media;         // Type of Media or something to that effect

    uint16_t BPB_FATSz16;      // Number of sectors the FATs eat (not used by FAT 32)
    uint16_t BPB_SecPerTrk;    // Sectors per track
    uint16_t BPB_NumHeads;     // Number of Heads
    uint32_t BPB_HiddSec;      // Hidden Sectors (sectors before this)

    uint32_t BPB_TotSec32;     // Number of sectors everything Eats
    uint32_t BPB_FATSz32;      // Number of sectors the FAT eats
    uint16_t BPB_ExtFlags;     // The active FAT?
    uint16_t BPB_FSVer;        // Must be set to zero
    uint32_t BPB_RootClus;     // Root Cluster, i.e. The data cluster
    uint16_t BPB_FSInfo;       // Location of the FS Info structure
    uint16_t BPB_BkBootSec;    // Backup Boot Sector (0 or 6)
    uint32_t BPB_Reserved[3];  // 12 bytes of 0s

    uint8_t  BS_DrvNum;        // Drive number
    uint8_t  BS_Reserved1;     // Set to zero
    uint8_t  BS_BootSig;       // Extended Boot Sig
    uint32_t BS_VoLID;         // Volume Serial Number
    uint8_t  BS_VoLLab[11];    // Volume Label
    uint8_t  BS_FilSysType[8]; // Set to "FAT32  "

    uint8_t  data_part1[420];  // Data Part 
    uint16_t signature;     // 0xAA55
} bpb_t;
#pragma pack(pop)

typedef struct fat32_t
{
    bpb_t bpb;

    // A cache for the fat that we are currently using
    uint32_t cFATSector;
    uint32_t cFAT[SECTOR_SIZE / sizeof(uint32_t)];

    uint32_t data_sector_start;
} fat32_t;

void fat32_open(const char *name);
void fat32_close();

void fat32_dump_bpb();
const bpb_t *fat32_get_bpb();

uint32_t fat32_next_cluster(uint32_t cluster);
int fat32_is_halt_cluster(uint32_t cluster);
const char *fat32_read(int cluster);

#pragma pack(push, 1)
typedef struct dir_t
{
    uint8_t DIR_name[11];

    union {
        struct {
            uint8_t DIR_attr_readonly : 1;
            uint8_t DIR_attr_hidden   : 1;
            uint8_t DIR_attr_system   : 1;
            uint8_t DIR_attr_volume_id: 1;
            uint8_t DIR_attr_directory: 1;
            uint8_t DIR_attr_archive  : 1;
            uint8_t DIR_attr_reserved : 2;
        };
        uint8_t DIR_attr;
    };

    uint8_t DIR_NTRes;

    uint8_t  DIR_CrtTimeTenth;
    uint16_t DIR_CrtTime;
    uint16_t DIR_CrtDate;

    uint16_t DIR_LstAccDate;
    uint16_t DIR_FstClusHI;
    uint16_t DIR_WrtTime;
    uint16_t DIR_WrtDate;
    uint16_t DIR_FstClusLO;
    uint32_t DIR_FileSize;
} dir_t;
#pragma pack(pop)

typedef void(* dir_func_t)(dir_t);

// Dumps the root directory only
void fat32_dump_root_directory();

// Breath First Search the whole directory tree
void fat32_walk_directory(dir_func_t func);

#define MAX_PATH_SIZE 256

// path is relative to the root, absolute path not supported,
// directory names separated by '/'. max size is 256
dir_t *fat32_find_file(const char *path);

#endif
