#ifndef POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MESSAGE_H
#define POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MESSAGE_H

#include "types.h"
#include "struct_decls.h"

void PokemonTradeSave_OpenMessageWindow(PokemonTradeWork *work, BOOL instant, u32 x, u32 y, u32 width, u32 height);
void PokemonTradeSave_OpenMessageWindowAtPosition(PokemonTradeWork *work, BOOL instant, BOOL bottom);
void PokemonTradeSave_OpenMessageWindowTop(PokemonTradeWork *work);
void PokemonTradeSave_ShowTimeIcon(PokemonTradeWork *work);
void PokemonTradeSave_CloseMessageWindow(PokemonTradeWork *work);
void PokemonTradeSave_CloseMessageWindowClear(PokemonTradeWork *work);
void PokemonTradeSave_CreateMessageResources(PokemonTradeWork *work);
void PokemonTradeSave_DeleteMessageResources(PokemonTradeWork *work);
BOOL PokemonTradeSave_IsMessagePrintDone(PokemonTradeWork *work);
void PokemonTradeSave_CloseTaskMenu(PokemonTradeWork *work);
void PokemonTradeSave_OpenTaskMenuAt(PokemonTradeWork *work, const u32 *items, int count, u32 right, u32 bottom);
void PokemonTradeSave_OpenTaskMenu(PokemonTradeWork *work, const u32 *items, int count);
void PokemonTradeSave_DrawOfferCardWindow(PokemonTradeWork *work, int side, PartyPkm *pkm);
void PokemonTradeSave_DeleteOfferStatusIcons(PokemonTradeWork *work);
void PokemonTradeSave_CloseSummaryPage(PokemonTradeWork *work, BOOL hideWindows);
void PokemonTradeSave_OpenSummaryScreen(PokemonTradeWork *work, PartyPkm *pkm);
void PokemonTradeSave_DrawSummaryPage(PokemonTradeWork *work, int page, PartyPkm *pkm);
void PokemonTradeSave_ShowSummaryMon(PokemonTradeWork *work, PartyPkm *pkm, int side, BOOL reload);
void PokemonTradeSave_DeleteOfferCardWindow(PokemonTradeWork *work, int side);
void PokemonTradeSave_CloseSummaryWindow(PokemonTradeWork *work, BOOL clear);
void PokemonTradeSave_DrawOfferListWindows(PokemonTradeWork *work, u32 unused);
void PokemonTradeSave_DeleteOfferListWindows(PokemonTradeWork *work);
void PokemonTradeSave_SetupWindowRegsSummary(PokemonTradeWork *work);
void PokemonTradeSave_DrawPartnerOfferCard(PokemonTradeWork *work, int side, PartyPkm *pkm);
void PokemonTradeSave_DeletePartnerOfferCard(PokemonTradeWork *work, int side);
AppTaskMenuWindow *PokemonTradeSave_OpenTaskMenuWindow(PokemonTradeWork *work, u32 msg);
void PokemonTradeSave_CloseTaskMenuWindow(PokemonTradeWork *work, BOOL showActor, BOOL showButton);
BOOL PokemonTradeSave_IsTouchOutsideArea(PokemonTradeWork *work);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MESSAGE_H
