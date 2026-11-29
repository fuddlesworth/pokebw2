#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_MUSICAL_DISTRIBUTION_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_MUSICAL_DISTRIBUTION_H

#include "types.h"
#include "struct_decls.h"

// The downloaded musical, extra save block 6: a header with the size of its archive, then the archive.
// musical_dist_save.c is the ROM's string. The work's functions are declared in save/save_control.h

#define MUSICAL_DISTRIBUTION_SAVE_SIZE 0x17c00
#define MUSICAL_DISTRIBUTION_BUFFER_SIZE 0x18000

typedef struct {
    // The size of the archive
    u32 size;
    u8 padding4[0xc];
} MusicalDistributionHeader;

// The work that reads the block, or that writes a downloaded musical to it
struct MusicalDistributionWork {
    u16 heapId;
    // Whether the block was read
    BOOL loaded;
    u32 seq;
    MusicalDistributionHeader header;
    // The block, its header and the archive after it
    void *block;
    MusicalDistributionHeader *blockHeader;
    void *data;
    GameData *gameData;
}; // size: 0x2c

// The size of the block and its init
u32 MusicalDistribution_GetSaveSize(void);
void MusicalDistribution_InitBlock(void *block);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_MUSICAL_DISTRIBUTION_H
