#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "pml/pml_pokemon_party.h"
#include "system/player/player_world_trade_data.h"
#include "system/save_data/save_data_save_control.h"

// The Global Trade Station's save block, which keeps the Pokémon the player deposited. The ROM has no string for
// the file, so the name is a guess (swan's SaveControl_GetWorldTradeData). Block 0x2e.

WorldTradeData *SaveControl_GetWorldTradeData(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_WORLD_TRADE);
}

u32 WorldTradeData_GetBlockSize(void) {
    return sizeof(WorldTradeData);
}

void WorldTradeData_Init(WorldTradeData *data) {
    MIi_CpuClearFast(0, data, sizeof(WorldTradeData));
}

u16 WorldTradeData_GetFlag(WorldTradeData *data) {
    return data->flag;
}

void WorldTradeData_SetFlag(WorldTradeData *data, u16 flag) {
    data->flag = flag;
}

void WorldTradeData_GetPkm(WorldTradeData *data, PartyPkm *pkm) {
    MI_CpuCopy8(&data->pkm, pkm, PokemonParty_GetPkmRawSize());
}

PartyPkm *WorldTradeData_GetPkmPtr(WorldTradeData *data) {
    return &data->pkm;
}

void WorldTradeData_SetPkm(WorldTradeData *data, PartyPkm *pkm, u32 box) {
    MI_CpuCopy8(pkm, &data->pkm, PokemonParty_GetPkmRawSize());
}

void WorldTradeData_SetDepositTradeDate(WorldTradeData *data, u32 value) {
    data->depositTradeDate = value;
}

void WorldTradeData_SetExchangeDate(WorldTradeData *data, u32 value) {
    data->exchangeDate = value;
}

u16 WorldTradeData_GetReturnBox(WorldTradeData *data) {
    return data->returnBox;
}
