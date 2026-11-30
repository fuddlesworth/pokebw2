#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_SAVE_TABLE_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_SAVE_TABLE_H

#include "types.h"
#include "gfl/save/save_backup_system.h"
#include "system/save_data/save_data_save_control.h"

// The saves that save_control.c loads (save_table.c, a guessed name): the main save, with its backup copy, and the
// extra saves that follow it on the card

extern const SaveDataParams gSaveBlockData;
extern const SaveDataParams gSaveExtraBlockData[SAVE_EXTRA_ID_MAX];

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_SAVE_TABLE_H
