#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "system/save_data/save_data_extra_block.h"
#include "system/save_data/save_data_world_tournament.h"
#include <stddef.h>

// Two extra save blocks that are only cleared here: one of 0xc8 bytes, and the three of a downloaded tournament of
// the Pokémon World Tournament, with the check of its checksum. The ROM has no string for the file, so the name is
// descriptive.

u32 ExtraBlock20_GetSize(void) {
    return 0xc8;
}

void ExtraBlock20_Clear(void *block) {
    MI_CpuFill8(block, 0, ExtraBlock20_GetSize());
}

u32 WorldTournamentDownloadNetData_GetSize(void) {
    return sizeof(WorldTournamentDownloadNetData);
}

void WorldTournamentDownloadNetData_Clear(void *block) {
    MI_CpuFill8(block, 0, WorldTournamentDownloadNetData_GetSize());
}

BOOL WorldTournamentDownloadNetData_IsCRCValid(WorldTournamentDownloadNetData *download) {
    u16 crc = download->crc;

    if (crc == getCRC16(download, offsetof(WorldTournamentDownloadNetData, crc))) {
        return TRUE;
    }
    return FALSE;
}
