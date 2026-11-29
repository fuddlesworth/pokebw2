#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_reshiram_zekrom.h"
#include "system/save_data/save_data_save_control.h"

// The save block of the Reshiram or Zekrom fused with Kyurem. The ROM has no string for the file, so the name is a
// guess (swan's getReshiramZekromBlkAddress). Block 0x2b.

u32 ReshiramZekromSave_GetSize(void) {
    return sizeof(ReshZekSave);
}

void ReshiramZekromSave_Init(ReshZekSave *reshZek) {
    CityState_Init(&reshZek->cityState);
}

ReshZekSave *getReshiramZekromBlkAddress(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_RESHIRAM_ZEKROM);
}

void ReshiramZekromSave_SetCityState(ReshZekSave *reshZek, const CityState *src) {
    MI_CpuCopy8(src, &reshZek->cityState, sizeof(reshZek->cityState));
}

void ReshiramZekromSave_GetCityState(ReshZekSave *reshZek, CityState *dest) {
    MI_CpuCopy8(&reshZek->cityState, dest, sizeof(reshZek->cityState));
}

PartyPkm *ReshZekSave_GetPkm(ReshZekSave *reshZek) {
    return &reshZek->pkm;
}

void ReshZekSave_SetPkm(ReshZekSave *reshZek, const PartyPkm *pkm) {
    copyPartyPkm(pkm, &reshZek->pkm);
}
