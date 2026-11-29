#ifndef POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MESSAGE_H
#define POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MESSAGE_H

#include "types.h"
#include "struct_decls.h"

void PokemonTradeSave_OpenMessageWindow(PokemonTradeWork *wk, BOOL instant, u32 x, u32 y, u32 width, u32 height);
void PokemonTradeSave_OpenMessageWindowAtPosition(PokemonTradeWork *wk, BOOL instant, BOOL bottom);
void PokemonTradeSave_OpenMessageWindowTop(PokemonTradeWork *wk);
void PokemonTradeSave_ShowTimeIcon(PokemonTradeWork *wk);
void PokemonTradeSave_CloseMessageWindow(PokemonTradeWork *wk);
void PokemonTradeSave_CloseMessageWindowClear(PokemonTradeWork *wk);
void PokemonTradeSave_CreateMessageResources(PokemonTradeWork *wk);
void PokemonTradeSave_DeleteMessageResources(PokemonTradeWork *wk);
BOOL PokemonTradeSave_IsMessagePrintDone(PokemonTradeWork *wk);
void PokemonTradeSave_CloseTaskMenu(PokemonTradeWork *wk);
void PokemonTradeSave_OpenTaskMenuAt(PokemonTradeWork *wk, const u32 *items, int count, u32 right, u32 bottom);
void PokemonTradeSave_OpenTaskMenu(PokemonTradeWork *wk, const u32 *items, int count);
void PokemonTradeSave_DrawOfferCardWindow(PokemonTradeWork *wk, int side, PartyPkm *pkm);
void PokemonTradeSave_DeleteOfferStatusIcons(PokemonTradeWork *wk);
void PokemonTradeSave_CloseSummaryPage(PokemonTradeWork *wk, BOOL hideWindows);
void PokemonTradeSave_OpenSummaryScreen(PokemonTradeWork *wk, PartyPkm *pkm);
void PokemonTradeSave_DrawSummaryPage(PokemonTradeWork *wk, int page, PartyPkm *pkm);
void PokemonTradeSave_ShowSummaryMon(PokemonTradeWork *wk, PartyPkm *pkm, int side, BOOL reload);
void PokemonTradeSave_DeleteOfferCardWindow(PokemonTradeWork *wk, int side);
void PokemonTradeSave_CloseSummaryWindow(PokemonTradeWork *wk, BOOL clear);
void PokemonTradeSave_DrawOfferListWindows(PokemonTradeWork *wk, u32 unused);
void PokemonTradeSave_DeleteOfferListWindows(PokemonTradeWork *wk);
void PokemonTradeSave_SetupWindowRegsSummary(PokemonTradeWork *wk);
void PokemonTradeSave_DrawPartnerOfferCard(PokemonTradeWork *wk, int side, PartyPkm *pkm);
void PokemonTradeSave_DeletePartnerOfferCard(PokemonTradeWork *wk, int side);
AppTaskMenuWin *PokemonTradeSave_OpenTaskMenuWindow(PokemonTradeWork *wk, u32 msg);
void PokemonTradeSave_CloseTaskMenuWindow(PokemonTradeWork *wk, BOOL showActor, BOOL showButton);
BOOL PokemonTradeSave_IsTouchOutsideArea(PokemonTradeWork *wk);

#endif // POKEBW2_COMMUNICATION_POKEMON_TRADE_POKEMON_TRADE_MESSAGE_H
