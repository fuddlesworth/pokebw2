#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H

#include "types.h"
#include "struct_decls.h"

// t_download_util.c: the BGs, windows, messages, menus and cell actors of the downloaded tournaments' screens. The name
// is ours

void WorldTournamentDownloadUtil_Nop(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadUtil_Init(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadUtil_Exit(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadUtil_LoadModeBG(WorldTournamentDownloadWork *work, int mode);
void WorldTournamentDownloadUtil_ClearWindow(WorldTournamentDownloadWork *work, int window);
void WorldTournamentDownloadUtil_InitModeWindows(WorldTournamentDownloadWork *work, int mode);
void WorldTournamentDownloadUtil_ExitModeWindows(WorldTournamentDownloadWork *work, int mode);
void WorldTournamentDownloadUtil_SetActorVisible(WorldTournamentDownloadWork *work, int kind, int index, BOOL visible);
BOOL WorldTournamentDownloadUtil_IsActorAnimating(WorldTournamentDownloadWork *work, int kind, int index);
void WorldTournamentDownloadUtil_InitTaskMenu(WorldTournamentDownloadWork *work, int type);
void WorldTournamentDownloadUtil_FreeTaskMenu(WorldTournamentDownloadWork *work);
int WorldTournamentDownloadUtil_UpdateTaskMenu(WorldTournamentDownloadWork *work);
BOOL WorldTournamentDownloadUtil_UpdateMessage(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadUtil_ClearMessage(WorldTournamentDownloadWork *work, BOOL clear);
void WorldTournamentDownloadUtil_PrintMessage(WorldTournamentDownloadWork *work, int window, u32 messageId,
                                              BOOL stream);
void WorldTournamentDownloadUtil_PressButton(WorldTournamentDownloadWork *work, int button, int state);
void WorldTournamentDownloadUtil_ScrollBG(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadUtil_PrintSlotInfo(WorldTournamentDownloadWork *work, int type, int index);
void WorldTournamentDownloadUtil_InitList(WorldTournamentDownloadWork *work, int mode);
u32 WorldTournamentDownloadUtil_UpdateList(WorldTournamentDownloadWork *work);
int WorldTournamentDownloadUtil_ListResult(WorldTournamentDownloadWork *work, u32 result);
void WorldTournamentDownloadUtil_FreeList(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadUtil_MoveCursor(WorldTournamentDownloadWork *work, int type, int pos);
void WorldTournamentDownloadUtil_SetCursorKeys(WorldTournamentDownloadWork *work, BOOL active);
void WorldTournamentDownloadUtil_AnimatePalette(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadUtil_SetPaletteAnim(WorldTournamentDownloadWork *work, BOOL start);
void WorldTournamentDownloadUtil_SetTab(WorldTournamentDownloadWork *work, int tab);
void WorldTournamentDownloadUtil_ShowPageButtons(WorldTournamentDownloadWork *work, int tab);
void WorldTournamentDownloadUtil_ClampScrollBar(WorldTournamentDownloadWork *work);
void WorldTournamentDownloadUtil_PrintDetails(WorldTournamentDownloadWork *work, int type, int index, int tab);
void WorldTournamentDownloadUtil_CountDetails(WorldTournamentDownloadWork *work, int type, int index);
int WorldTournamentDownloadUtil_GetTouchedPage(WorldTournamentDownloadWork *work, int tab);
BOOL WorldTournamentDownloadUtil_UpdatePageBar(WorldTournamentDownloadWork *work, int tab, int page, BOOL touch);
void WorldTournamentDownloadUtil_PrintTitle(WorldTournamentDownloadWork *work, int mode, int tab);
int WorldTournamentDownloadUtil_GetTouch(WorldTournamentDownloadWork *work, BOOL held, int mode);
void WorldTournamentDownloadUtil_DimScreen(WorldTournamentDownloadWork *work, BOOL show);
void WorldTournamentDownloadUtil_DimScreenUpload(WorldTournamentDownloadWork *work, BOOL show);
void WorldTournamentDownloadUtil_PauseActors(WorldTournamentDownloadWork *work, BOOL show);
void WorldTournamentDownloadUtil_PrintSlotName(WorldTournamentDownloadWork *work, int type, int slot);
void WorldTournamentDownloadUtil_UpdateCursorMode(WorldTournamentDownloadWork *work, BOOL keys, BOOL touch, BOOL hide);
void WorldTournamentDownloadUtil_UpdateArrows(WorldTournamentDownloadWork *work, int type, int min, int max, int pos);
BOOL WorldTournamentDownloadUtil_IsButtonDone(WorldTournamentDownloadWork *work, int button);
void WorldTournamentDownloadUtil_ShowSlot(WorldTournamentDownloadWork *work, int type, int slot);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_DOWNLOAD_UTIL_H
