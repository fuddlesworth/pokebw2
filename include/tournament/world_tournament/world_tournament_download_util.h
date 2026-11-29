#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H

#include "types.h"
#include "struct_decls.h"

// t_download_util.c: the BGs, windows, messages, menus and cell actors of the downloaded tournaments' screens. The name
// is ours

void WorldTournamentDownloadUtil_Nop(TDownloadWork *work);
void WorldTournamentDownloadUtil_Init(TDownloadWork *work);
void WorldTournamentDownloadUtil_Exit(TDownloadWork *work);
void WorldTournamentDownloadUtil_LoadModeBG(TDownloadWork *work, int mode);
void WorldTournamentDownloadUtil_ClearWindow(TDownloadWork *work, int window);
void WorldTournamentDownloadUtil_InitModeWindows(TDownloadWork *work, int mode);
void WorldTournamentDownloadUtil_ExitModeWindows(TDownloadWork *work, int mode);
void WorldTournamentDownloadUtil_SetActorVisible(TDownloadWork *work, int kind, int index, BOOL visible);
BOOL WorldTournamentDownloadUtil_IsActorAnimating(TDownloadWork *work, int kind, int index);
void WorldTournamentDownloadUtil_InitTaskMenu(TDownloadWork *work, int type);
void WorldTournamentDownloadUtil_FreeTaskMenu(TDownloadWork *work);
int WorldTournamentDownloadUtil_UpdateTaskMenu(TDownloadWork *work);
BOOL WorldTournamentDownloadUtil_UpdateMessage(TDownloadWork *work);
void WorldTournamentDownloadUtil_ClearMessage(TDownloadWork *work, BOOL clear);
void WorldTournamentDownloadUtil_PrintMessage(TDownloadWork *work, int window, u32 messageId, BOOL stream);
void WorldTournamentDownloadUtil_PressButton(TDownloadWork *work, int button, int state);
void WorldTournamentDownloadUtil_ScrollBG(TDownloadWork *work);
void WorldTournamentDownloadUtil_PrintSlotInfo(TDownloadWork *work, int type, int index);
void WorldTournamentDownloadUtil_InitList(TDownloadWork *work, int mode);
u32 WorldTournamentDownloadUtil_UpdateList(TDownloadWork *work);
int WorldTournamentDownloadUtil_ListResult(TDownloadWork *work, u32 result);
void WorldTournamentDownloadUtil_FreeList(TDownloadWork *work);
void WorldTournamentDownloadUtil_MoveCursor(TDownloadWork *work, int type, int pos);
void WorldTournamentDownloadUtil_SetCursorKeys(TDownloadWork *work, BOOL active);
void WorldTournamentDownloadUtil_AnimatePalette(TDownloadWork *work);
void WorldTournamentDownloadUtil_SetPaletteAnim(TDownloadWork *work, BOOL start);
void WorldTournamentDownloadUtil_SetTab(TDownloadWork *work, int tab);
void WorldTournamentDownloadUtil_ShowPageButtons(TDownloadWork *work, int tab);
void WorldTournamentDownloadUtil_ClampScrollBar(TDownloadWork *work);
void WorldTournamentDownloadUtil_PrintDetails(TDownloadWork *work, int type, int index, int tab);
void WorldTournamentDownloadUtil_CountDetails(TDownloadWork *work, int type, int index);
int WorldTournamentDownloadUtil_GetTouchedPage(TDownloadWork *work, int tab);
BOOL WorldTournamentDownloadUtil_UpdatePageBar(TDownloadWork *work, int tab, int page, BOOL touch);
void WorldTournamentDownloadUtil_PrintTitle(TDownloadWork *work, int mode, int tab);
int WorldTournamentDownloadUtil_GetTouch(TDownloadWork *work, BOOL held, int mode);
void WorldTournamentDownloadUtil_DimScreen(TDownloadWork *work, BOOL show);
void WorldTournamentDownloadUtil_DimScreenUpload(TDownloadWork *work, BOOL show);
void WorldTournamentDownloadUtil_PauseActors(TDownloadWork *work, BOOL show);
void WorldTournamentDownloadUtil_PrintSlotName(TDownloadWork *work, int type, int slot);
void WorldTournamentDownloadUtil_UpdateCursorMode(TDownloadWork *work, BOOL keys, BOOL touch, BOOL hide);
void WorldTournamentDownloadUtil_UpdateArrows(TDownloadWork *work, int type, int min, int max, int pos);
BOOL WorldTournamentDownloadUtil_IsButtonDone(TDownloadWork *work, int button);
void WorldTournamentDownloadUtil_ShowSlot(TDownloadWork *work, int type, int slot);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H
