#ifndef POKEBW2_APP_BAG_BAG_ITEM_MENU_DISPLAY_H
#define POKEBW2_APP_BAG_BAG_ITEM_MENU_DISPLAY_H

#include "types.h"
#include "struct_decls.h"

// The bag's screens, in overlay 142 (itemmenu_disp.c)

void ItemMenuDisplay_ShowBGs(void);
void ItemMenuDisplay_Init(ItemMenuWork *work);
void ItemMenuDisplay_FreeBGChars(ItemMenuWork *work);
void ItemMenuDisplay_ShowTMInfoBGs(ItemMenuWork *work, BOOL show);
void ItemMenuDisplay_ShowTMIcons(ItemMenuWork *work, BOOL keys);
void ItemMenuDisplay_DrawItemInfo(ItemMenuWork *work);
void ItemMenuDisplay_HideItemInfo(ItemMenuWork *work);
void ItemMenuDisplay_Exit(ItemMenuWork *work);
void ItemMenuDisplay_CreateWindows(ItemMenuWork *work);
void ItemMenuDisplay_Update(ItemMenuWork *work);
void ItemMenuDisplay_LoadListResource(ItemMenuWork *work);
void ItemMenuDisplay_CreateListActors(ItemMenuWork *work);
void ItemMenuDisplay_DrawList(ItemMenuWork *work);
void ItemMenuDisplay_UpdateListCursor(ItemMenuWork *work);
void ItemMenuDisplay_UpdateListRows(ItemMenuWork *work);
void ItemMenuDisplay_TouchScrollBar(ItemMenuWork *work);
void ItemMenuDisplay_UpdateScrollBar(ItemMenuWork *work);
void ItemMenuDisplay_CreatePocketTabs(ItemMenuWork *work);
void ItemMenuDisplay_SetPocketTab(ItemMenuWork *work, u32 pocket);
void ItemMenuDisplay_ClearMessageWindow(ItemMenuWork *work);
void ItemMenuDisplay_OpenItemMenu(ItemMenuWork *work, u32 *messageIds, s32 count);
void ItemMenuDisplay_OpenSortMenu(ItemMenuWork *work, u32 *messageIds, s32 count);
void ItemMenuDisplay_OpenFilterMenu(ItemMenuWork *work, u8 count);
void ItemMenuDisplay_LoadPocketFrame(ItemMenuWork *work, u32 pocket);
void ItemMenuDisplay_ShowMessage(ItemMenuWork *work, BOOL stream);
void ItemMenuDisplay_ShowMessageNow(ItemMenuWork *work);
void ItemMenuDisplay_SetItemMenuMessage(ItemMenuWork *work, u32 item);
BOOL ItemMenuDisplay_IsMessageDone(ItemMenuWork *work);
void ItemMenuDisplay_CreatePocketWindows(ItemMenuWork *work);
void ItemMenuDisplay_FreePocketWindows(ItemMenuWork *work);
void ItemMenuDisplay_DrawPocketName(ItemMenuWork *work, u32 pocket);
void ItemMenuDisplay_DrawMoney(ItemMenuWork *work);
void ItemMenuDisplay_ShowMoney(ItemMenuWork *work);
void ItemMenuDisplay_HideMoney(ItemMenuWork *work);
void ItemMenuDisplay_OpenYesNoMenu(ItemMenuWork *work);
void ItemMenuDisplay_CloseMenu(ItemMenuWork *work);
void ItemMenuDisplay_DrawQuantityFrame(ItemMenuWork *work);
void ItemMenuDisplay_DrawQuantity(ItemMenuWork *work, s32 quantity);
u32 ItemMenuDisplay_GetPocketShortcut(s32 pocket);
void ItemMenuDisplay_SetListCursorPalette(ItemMenuWork *work, u32 state);
void ItemMenuDisplay_SetButtonsActive(ItemMenuWork *work, BOOL active);
void ItemMenuDisplay_SetBackButtonActive(ItemMenuWork *work, BOOL active);
void ItemMenuDisplay_UpdateSortButton(ItemMenuWork *work);
void ItemMenuDisplay_SetMoveButtons(ItemMenuWork *work, BOOL active);
BOOL ItemMenuDisplay_SlidePocketTabs(ItemMenuWork *work);
void ItemMenuDisplay_FlushWindows(ItemMenuWork *work);

#endif // POKEBW2_APP_BAG_BAG_ITEM_MENU_DISPLAY_H
