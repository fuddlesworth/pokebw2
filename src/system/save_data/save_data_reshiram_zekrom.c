#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_reshiram_zekrom.h"
#include "system/save_data/save_data_save_control.h"

// The save block of the Reshiram or Zekrom fused with Kyurem. The ROM has no string for the file, so the name is a
// guess (swan's getReshiramZekromBlkAddress). Block 0x2b.

u32 ReshiramZekromSave_GetSize(void) {
    return sizeof(ReshiramZekromSave);
}

void ReshiramZekromSave_Init(ReshiramZekromSave *reshiramZekrom) {
    CityState_Init(&reshiramZekrom->cityState);
}

ReshiramZekromSave *getReshiramZekromBlkAddress(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_RESHIRAM_ZEKROM);
}

void ReshiramZekromSave_SetCityState(ReshiramZekromSave *reshiramZekrom, const CityState *src) {
    MI_CpuCopy8(src, &reshiramZekrom->cityState, sizeof(reshiramZekrom->cityState));
}

void ReshiramZekromSave_GetCityState(ReshiramZekromSave *reshiramZekrom, CityState *dest) {
    MI_CpuCopy8(&reshiramZekrom->cityState, dest, sizeof(reshiramZekrom->cityState));
}

PartyPkm *ReshiramZekromSave_GetPkm(ReshiramZekromSave *reshiramZekrom) {
    return &reshiramZekrom->pkm;
}

void ReshiramZekromSave_SetPkm(ReshiramZekromSave *reshiramZekrom, const PartyPkm *pkm) {
    copyPartyPkm(pkm, &reshiramZekrom->pkm);
}
