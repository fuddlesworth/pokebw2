#ifndef POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_PROC_H
#define POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_PROC_H

#include "types.h"
#include "struct_decls.h"

// A Pokémon's icon in the strip
struct TradeBoxEntry {
    u16 species;
    u8 form;
    u8 sex;
};

typedef void (*PokemonTradeState)(PokemonTradeWork *work);

void PokemonTrade_ResetTouchbarBackButton(PokemonTradeWork *work);
void PokemonTrade_ClearNetAutoExit(PokemonTradeWork *work);
BOOL PokemonTrade_IsMonValid(const u8 *data);
u8 PokemonTrade_GetStoredBoxIndex(PokemonTradeWork *work);
// Whether the trade is with another machine
BOOL PokemonTrade_IsNetwork(PokemonTradeWork *work);
BOOL PokemonTrade_IsNegotiationType(PokemonTradeWork *work);
BOOL PokemonTrade_IsWifiMode(PokemonTradeWork *work);
// The box, or the party after the last box, and the slot of a place of the strip
int PokemonTrade_GetColumnBox(int column, PokemonTradeWork *work);
int PokemonTrade_GetColumnSlot(int column, int row);
PartyPkm *PokemonTrade_CopyPartyPkm(BoxSaveAccessor *boxes, int box, int slot, PokemonTradeWork *work);
BoxPkm *PokemonTrade_GetBoxPkm(BoxSaveAccessor *boxes, int box, int slot, PokemonTradeWork *work);
TradeBoxEntry *PokemonTrade_GetBoxEntry(int box, int slot, PokemonTradeWork *work);
void PokemonTrade_SetState(PokemonTradeWork *work, PokemonTradeState state);
u32 PokemonTrade_GetSideValue(PokemonTradeWork *work, int side);
void PokemonTrade_SetSideValue(PokemonTradeWork *work, int side, u32 value);
// The Pokémon of a side of the trade: this machine's (0) or the other's (1)
PartyPkm *PokemonTrade_GetPkm(PokemonTradeWork *work, int side);
void PokemonTrade_FadeOutToEnd(PokemonTradeWork *work);
void PokemonTrade_SetSideMon(PokemonTradeWork *work, int side, PartyPkm *pkm);
BOOL PokemonTrade_IsSelfMonReady(PokemonTradeWork *work);
BOOL PokemonTrade_IsCurrentSideMonInvalid(PokemonTradeWork *work);
BOOL PokemonTrade_IsOtherSideMonInvalid(PokemonTradeWork *work);
BOOL PokemonTrade_IsMonTradeable(PokemonTradeWork *work);
void PokemonTrade_StepShowWaitMessageA(PokemonTradeWork *work);
void PokemonTrade_StepResetForNewRound(PokemonTradeWork *work);
void PokemonTrade_StepRebuildBrowseScene(PokemonTradeWork *work);

void PokemonTrade_StepWaitCursorSync(PokemonTradeWork *work);
void PokemonTrade_DeleteAllResources(PokemonTradeWork *work);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_PROC_H
