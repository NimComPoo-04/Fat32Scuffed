#ifndef _DISK_H_
#define _DISK_H_

#define SECTOR_SIZE 512

// Returns a buffer of size 512
void disk_open(const char *file);
void disk_close();

// Read Write the stuff lol
// if sector == -1 then we read the next sector
const char *disk_read(int sector);
void disk_write(int sector, char *data);

#endif
