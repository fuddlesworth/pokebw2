#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_DOWNLOAD_DATA_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_DOWNLOAD_DATA_H

// The data the save keeps at 0x68 of SaveControl, which looks like what the game downloads: entries of 0x18 bytes with
// an 8-character name, flags and values, and the musical program and props, of ARM9 main. The name is descriptive

#include "types.h"
#include "struct_decls.h"
#include "system/save_data/save_data_memory_link.h"

MemoryLinkSave *SaveControl_GetMemoryLink(SaveControl *save);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_DOWNLOAD_DATA_H
