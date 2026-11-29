#ifndef POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_NEGOTIATION_H
#define POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_NEGOTIATION_H

#include "types.h"
#include "struct_decls.h"

// Whether a Pokémon can't be offered in a negotiation
BOOL PokemonTrade_CanTradeMon(PokemonTradeWork *wk, BoxPkm *pkm);
void PokemonTradeNegotiation_FreeOfferMons(PokemonTradeWork *wk);
void PokemonTradeNegotiation_ClearOfferSlots(PokemonTradeWork *wk);
BOOL PokemonTradeNegotiation_CheckCancelTouch(PokemonTradeWork *wk);
void PokemonTradeNegotiation_CloseCancelMenu(PokemonTradeWork *wk, u32 showActor, u32 showButton);
BOOL PokemonTradeNegotiation_CanConfirmOffers(PokemonTradeWork *wk);
BOOL PokemonTradeNegotiation_HasOffer(PokemonTradeWork *wk);
// The index of a Pokémon among the ones this player offers, or -1
int PokemonTradeNegotiation_FindOfferIndex(PokemonTradeWork *wk, int box, int slot);
void PokemonTradeNegotiation_StoreRemoteOffer(PokemonTradeWork *wk, int index, PartyPkm *pkm);
int PokemonTradeNegotiation_FindFreeOfferIndex(PokemonTradeWork *wk, int side, int slot, int box);
void PokemonTradeNegotiation_RemoveOffer(PokemonTradeWork *wk, int side, int index);
void PokemonTradeNegotiation_RegisterIconResources(PokemonTradeWork *wk, u32 vram);
void PokemonTradeNegotiation_ReleaseIconResources(PokemonTradeWork *wk);
BOOL PokemonTradeNegotiation_AddSelectedAsOffer(PokemonTradeWork *wk, int slot, int box);
void PokemonTradeNegotiation_DrawPlayerNames(PokemonTradeWork *wk);
// Draws the label over a side's Pokémon, whose message msg picks by its TRADE_STATUS_*, if it changed or if forced
void PokemonTradeNegotiation_DrawOfferStatusLabel(PokemonTradeWork *wk, int side, u32 msg, BOOL force);
void PokemonTradeNegotiation_DeleteHeaderWindows(PokemonTradeWork *wk);
void PokemonTradeNegotiation_StepShowCancelMessage(PokemonTradeWork *wk);
BOOL PokemonTradeNegotiation_IsMonOwnOffer(PokemonTradeWork *wk, int column, int row);
BOOL PokemonTradeNegotiation_IsMonPeerSelected(PokemonTradeWork *wk, int column, int row);
void PokemonTradeNegotiation_StepSendOfferRemoval(PokemonTradeWork *wk);
void PokemonTradeNegotiation_InitOfferMarkers(PokemonTradeWork *wk);
void PokemonTradeNegotiation_SetOfferMarkersState(PokemonTradeWork *wk, BOOL visible);
void PokemonTradeNegotiation_UpdateOfferMarkers(PokemonTradeWork *wk);
void PokemonTradeNegotiation_PollMarkerTouch(PokemonTradeWork *wk);
void PokemonTradeNegotiation_TickMarkerTimers(PokemonTradeWork *wk);
void PokemonTradeNegotiation_FlashMarker(PokemonTradeWork *wk, u32 index, int side);
void PokemonTradeNegotiation_ResetMarkers(PokemonTradeWork *wk);
void PokemonTradeNegotiation_ExitMarkers(PokemonTradeWork *wk);
void PokemonTradeNegotiation_ShowOfferSlotMon(PokemonTradeWork *wk, int side, PartyPkm *pkm);
void PokemonTradeNegotiation_TickOfferSlotTimers(PokemonTradeWork *wk);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_NEGOTIATION_H
