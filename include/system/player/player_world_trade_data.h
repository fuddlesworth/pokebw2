#ifndef POKEBW2_SYSTEM_PLAYER_PLAYER_WORLD_TRADE_DATA_H
#define POKEBW2_SYSTEM_PLAYER_PLAYER_WORLD_TRADE_DATA_H

#include "types.h"
#include "pml/pml_pokemon_party.h"
#include "struct_decls.h"

// The Global Trade Station's save block, which keeps the Pokémon the player deposited. The header's name is a guess

struct WorldTradeData {
    // The deposited Pokémon
    PartyPkm pkm;
    // Never accessed: the block is cleared and saved whole
    u8 paddingDC[0x10];
    u16 flag;
    // The box the deposited Pokémon returns to
    u16 returnBox;
    // When the deposited Pokémon was traded away, and when the player last traded for a deposited one, as
    // year << 24 | month << 16 | day << 8 | week
    u32 depositTradeDate;
    u32 exchangeDate;
}; // size: 0xf8

u32 WorldTradeData_GetBlockSize(void);
void WorldTradeData_Init(WorldTradeData *data);
u16 WorldTradeData_GetFlag(WorldTradeData *data);
void WorldTradeData_SetFlag(WorldTradeData *data, u16 flag);
// Copies the deposited Pokémon out, or in
void WorldTradeData_GetPkm(WorldTradeData *data, PartyPkm *pkm);
PartyPkm *WorldTradeData_GetPkmPtr(WorldTradeData *data);
// Its callers pass the box the Pokémon came from as well, which it ignores
void WorldTradeData_SetPkm(WorldTradeData *data, PartyPkm *pkm, u32 box);
void WorldTradeData_SetDepositTradeDate(WorldTradeData *data, u32 value);
void WorldTradeData_SetExchangeDate(WorldTradeData *data, u32 value);
u16 WorldTradeData_GetReturnBox(WorldTradeData *data);

#endif // POKEBW2_SYSTEM_PLAYER_PLAYER_WORLD_TRADE_DATA_H
