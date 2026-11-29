#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H

#include "types.h"
#include "struct_decls.h"

// t_download_util.c: the BGs, windows, messages, menus and cell actors of the downloaded tournaments' screens. The name
// is ours

void WorldTournamentDownloadUtil_Nop(TDownloadWork *wk);
void WorldTournamentDownloadUtil_Init(TDownloadWork *wk);
void WorldTournamentDownloadUtil_Exit(TDownloadWork *wk);
void WorldTournamentDownloadUtil_LoadModeBG(TDownloadWork *wk, int mode);
void WorldTournamentDownloadUtil_ClearWindow(TDownloadWork *wk, int window);
void WorldTournamentDownloadUtil_InitModeWindows(TDownloadWork *wk, int mode);
void WorldTournamentDownloadUtil_ExitModeWindows(TDownloadWork *wk, int mode);
void WorldTournamentDownloadUtil_SetActorVisible(TDownloadWork *wk, int kind, int index, BOOL visible);
BOOL WorldTournamentDownloadUtil_IsActorAnimating(TDownloadWork *wk, int kind, int index);
void WorldTournamentDownloadUtil_InitTaskMenu(TDownloadWork *wk, int type);
void WorldTournamentDownloadUtil_FreeTaskMenu(TDownloadWork *wk);
int WorldTournamentDownloadUtil_UpdateTaskMenu(TDownloadWork *wk);
BOOL WorldTournamentDownloadUtil_UpdateMessage(TDownloadWork *wk);
void WorldTournamentDownloadUtil_ClearMessage(TDownloadWork *wk, BOOL clear);
void WorldTournamentDownloadUtil_PrintMessage(TDownloadWork *wk, int window, u32 msgId, BOOL stream);
void WorldTournamentDownloadUtil_PressButton(TDownloadWork *wk, int button, int state);
void WorldTournamentDownloadUtil_ScrollBG(TDownloadWork *wk);
void WorldTournamentDownloadUtil_PrintSlotInfo(TDownloadWork *wk, int type, int index);
void WorldTournamentDownloadUtil_InitList(TDownloadWork *wk, int mode);
u32 WorldTournamentDownloadUtil_UpdateList(TDownloadWork *wk);
int WorldTournamentDownloadUtil_ListResult(TDownloadWork *wk, u32 result);
void WorldTournamentDownloadUtil_FreeList(TDownloadWork *wk);
void WorldTournamentDownloadUtil_MoveCursor(TDownloadWork *wk, int type, int pos);
void WorldTournamentDownloadUtil_SetCursorKeys(TDownloadWork *wk, BOOL active);
void WorldTournamentDownloadUtil_AnimatePalette(TDownloadWork *wk);
void WorldTournamentDownloadUtil_SetPaletteAnim(TDownloadWork *wk, BOOL start);
void WorldTournamentDownloadUtil_SetTab(TDownloadWork *wk, int tab);
void WorldTournamentDownloadUtil_ShowPageButtons(TDownloadWork *wk, int tab);
void WorldTournamentDownloadUtil_ClampScrollBar(TDownloadWork *wk);
void WorldTournamentDownloadUtil_PrintDetails(TDownloadWork *wk, int type, int index, int tab);
void WorldTournamentDownloadUtil_CountDetails(TDownloadWork *wk, int type, int index);
int WorldTournamentDownloadUtil_GetTouchedPage(TDownloadWork *wk, int tab);
BOOL WorldTournamentDownloadUtil_UpdatePageBar(TDownloadWork *wk, int tab, int page, BOOL touch);
void WorldTournamentDownloadUtil_PrintTitle(TDownloadWork *wk, int mode, int tab);
int WorldTournamentDownloadUtil_GetTouch(TDownloadWork *wk, BOOL held, int mode);
void WorldTournamentDownloadUtil_DimScreen(TDownloadWork *wk, BOOL show);
void WorldTournamentDownloadUtil_DimScreenUpload(TDownloadWork *wk, BOOL show);
void WorldTournamentDownloadUtil_PauseActors(TDownloadWork *wk, BOOL show);
void WorldTournamentDownloadUtil_PrintSlotName(TDownloadWork *wk, int type, int slot);
void WorldTournamentDownloadUtil_UpdateCursorMode(TDownloadWork *wk, BOOL keys, BOOL touch, BOOL hide);
void WorldTournamentDownloadUtil_UpdateArrows(TDownloadWork *wk, int type, int min, int max, int pos);
BOOL WorldTournamentDownloadUtil_IsButtonDone(TDownloadWork *wk, int button);
void WorldTournamentDownloadUtil_ShowSlot(TDownloadWork *wk, int type, int slot);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H
