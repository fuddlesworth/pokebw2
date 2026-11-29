#ifndef POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_NEGOTIATION_H
#define POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_NEGOTIATION_H

#include "types.h"
#include "struct_decls.h"

// Whether a Pokémon can't be offered in a negotiation
BOOL PokemonTrade_CanTradeMon(PokemonTradeWork *work, BoxPkm *pkm);
void PokemonTradeNegotiation_FreeOfferMons(PokemonTradeWork *work);
void PokemonTradeNegotiation_ClearOfferSlots(PokemonTradeWork *work);
BOOL PokemonTradeNegotiation_CheckCancelTouch(PokemonTradeWork *work);
void PokemonTradeNegotiation_CloseCancelMenu(PokemonTradeWork *work, u32 showActor, u32 showButton);
BOOL PokemonTradeNegotiation_CanConfirmOffers(PokemonTradeWork *work);
BOOL PokemonTradeNegotiation_HasOffer(PokemonTradeWork *work);
// The index of a Pokémon among the ones this player offers, or -1
int PokemonTradeNegotiation_FindOfferIndex(PokemonTradeWork *work, int box, int slot);
void PokemonTradeNegotiation_StoreRemoteOffer(PokemonTradeWork *work, int index, PartyPkm *pkm);
int PokemonTradeNegotiation_FindFreeOfferIndex(PokemonTradeWork *work, int side, int slot, int box);
void PokemonTradeNegotiation_RemoveOffer(PokemonTradeWork *work, int side, int index);
void PokemonTradeNegotiation_RegisterIconResources(PokemonTradeWork *work, u32 vram);
void PokemonTradeNegotiation_ReleaseIconResources(PokemonTradeWork *work);
BOOL PokemonTradeNegotiation_AddSelectedAsOffer(PokemonTradeWork *work, int slot, int box);
void PokemonTradeNegotiation_DrawPlayerNames(PokemonTradeWork *work);
// Draws the label over a side's Pokémon, whose message msg picks by its TRADE_STATUS_*, if it changed or if forced
void PokemonTradeNegotiation_DrawOfferStatusLabel(PokemonTradeWork *work, int side, u32 msg, BOOL force);
void PokemonTradeNegotiation_DeleteHeaderWindows(PokemonTradeWork *work);
void PokemonTradeNegotiation_StepShowCancelMessage(PokemonTradeWork *work);
BOOL PokemonTradeNegotiation_IsMonOwnOffer(PokemonTradeWork *work, int column, int row);
BOOL PokemonTradeNegotiation_IsMonPeerSelected(PokemonTradeWork *work, int column, int row);
void PokemonTradeNegotiation_StepSendOfferRemoval(PokemonTradeWork *work);
void PokemonTradeNegotiation_InitOfferMarkers(PokemonTradeWork *work);
void PokemonTradeNegotiation_SetOfferMarkersState(PokemonTradeWork *work, BOOL visible);
void PokemonTradeNegotiation_UpdateOfferMarkers(PokemonTradeWork *work);
void PokemonTradeNegotiation_PollMarkerTouch(PokemonTradeWork *work);
void PokemonTradeNegotiation_TickMarkerTimers(PokemonTradeWork *work);
void PokemonTradeNegotiation_FlashMarker(PokemonTradeWork *work, u32 index, int side);
void PokemonTradeNegotiation_ResetMarkers(PokemonTradeWork *work);
void PokemonTradeNegotiation_ExitMarkers(PokemonTradeWork *work);
void PokemonTradeNegotiation_ShowOfferSlotMon(PokemonTradeWork *work, int side, PartyPkm *pkm);
void PokemonTradeNegotiation_TickOfferSlotTimers(PokemonTradeWork *work);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_NEGOTIATION_H
