#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_SYSTEM_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_SYSTEM_H

#include "types.h"
#include "communication/xtransceiver/xtransceiver_comm_xtransceiver.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/ui/ui_print_system.h"

// The Xtransceiver's system, which owns every part of the video chat and hands them to each other

// How the top screen is split between the members of the call. Game Freak's name for the first is in an assert; the
// others are guesses
enum {
    CTDM_SINGLE,
    CTDM_DOUBLE,
    CTDM_QUAD,
};

// The modes of the Xtransceiver, each the work of one file
enum {
    COMM_XTRANSCEIVER_MODE_NONE,
    COMM_XTRANSCEIVER_MODE_TALK,
    COMM_XTRANSCEIVER_MODE_CALL,
    COMM_XTRANSCEIVER_MODE_DRAW,
    COMM_XTRANSCEIVER_MODE_GAME,
    COMM_XTRANSCEIVER_MODE_EXIT,
    COMM_XTRANSCEIVER_MODE_EXIT_ERROR,
};

CtvtCamera *CommXtransceiver_GetCamera(CommTvtWork *sys);
CtvtComm *CommXtransceiver_GetComm(CommTvtWork *sys);
CtvtTalk *CommXtransceiver_GetTalk(CommTvtWork *sys);
CtvtMic *CommXtransceiver_GetMicrophone(CommTvtWork *sys);
DrawSystem *CommXtransceiver_GetDrawSystem(CommTvtWork *sys);
CtvtGame *CommXtransceiver_GetGame(CommTvtWork *sys);
CtvtCall *CommXtransceiver_GetCall(CommTvtWork *sys);
CommTvtParam *CommXtransceiver_GetParam(CommTvtWork *sys);
HeapID CommXtransceiver_GetHeapId(CommTvtWork *sys);
ArcTool *CommXtransceiver_GetArc(CommTvtWork *sys);
u32 CommXtransceiver_GetObjResource(CommTvtWork *sys, int index);
CellActorUnit *CommXtransceiver_GetCellActorUnit(CommTvtWork *sys);
BOOL CommXtransceiver_GetFadeInBoth(CommTvtWork *sys);
void CommXtransceiver_SetFadeInBoth(CommTvtWork *sys, BOOL value);
Font *CommXtransceiver_GetFont(CommTvtWork *sys);
MsgData *CommXtransceiver_GetMessageData(CommTvtWork *sys);
PrintQueue *CommXtransceiver_GetPrintQueue(CommTvtWork *sys);
AppTaskMenuRes *CommXtransceiver_GetTaskMenuResource(CommTvtWork *sys);
u8 CommXtransceiver_GetMode(CommTvtWork *sys);
u8 CommXtransceiver_GetNextMode(CommTvtWork *sys);
void CommXtransceiver_SetErrorShown(CommTvtWork *sys);
BOOL CommXtransceiver_IsErrorShown(CommTvtWork *sys);
u8 CommXtransceiver_GetMemberCount(CommTvtWork *sys);
void CommXtransceiver_SetMemberCount(CommTvtWork *sys, u8 count);
int CommXtransceiver_GetDisplayMode(CommTvtWork *sys);
BOOL CommXtransceiver_IsZoomed(CommTvtWork *sys);
void CommXtransceiver_SendZoom(CommTvtWork *sys, BOOL zoomed);
void CommXtransceiver_ToggleZoom(CommTvtWork *sys);
void CommXtransceiver_SetZoomed(CommTvtWork *sys, BOOL zoomed);
u8 CommXtransceiver_GetSelfIndex(CommTvtWork *sys);
void CommXtransceiver_SetSelfIndex(CommTvtWork *sys, u8 index);
BOOL CommXtransceiver_IsEnding(CommTvtWork *sys);
void CommXtransceiver_SetEnding(CommTvtWork *sys, BOOL value);
BOOL CommXtransceiver_GetViewSwapped(CommTvtWork *sys);
void CommXtransceiver_ToggleViewSwapped(CommTvtWork *sys);
BOOL CommXtransceiver_GetInputLocked(CommTvtWork *sys);
void CommXtransceiver_SetInputLocked(CommTvtWork *sys, BOOL value);
BOOL CommXtransceiver_GetEndRequested(CommTvtWork *sys);
void CommXtransceiver_SetEndRequested(CommTvtWork *sys, BOOL value);
BOOL CommXtransceiver_IsLaunchModeCall(CommTvtWork *sys);
BOOL CommXtransceiver_CanExchangePhotos(CommTvtWork *sys);
void CommXtransceiver_ClearCanExchangePhotos(CommTvtWork *sys);
BOOL CommXtransceiver_IsPictureLocked(CommTvtWork *sys);
void CommXtransceiver_SetPictureLocked(CommTvtWork *sys, BOOL value);
BOOL CommXtransceiver_IsCameraEnabled(void);
// The yes/no menus and the cancel button, at a corner in tiles
AppTaskMenu *CommXtransceiver_OpenConfirmMenu(CommTvtWork *sys);
AppTaskMenu *CommXtransceiver_OpenConfirmMenuAt(CommTvtWork *sys, u8 right, u8 bottom);
AppTaskMenu *CommXtransceiver_OpenCancelMenu(CommTvtWork *sys, u8 right, u8 bottom);
void CommXtransceiver_ClearNameWindows(CommTvtWork *sys);
void CommXtransceiver_ClearAndTransferNameWindows(CommTvtWork *sys);
void CommXtransceiver_PlaceSlotMarker(CommTvtWork *sys, u8 talker);
void CommXtransceiver_HideSlotMarker(CommTvtWork *sys);
void CommXtransceiver_SavePeerRecord(CommTvtWork *sys, const CtvtCommMemberInfo *info);
void CommXtransceiver_CreateTimeIcon(CommTvtWork *sys, BmpWin *window);
void CommXtransceiver_DeleteTimeIcon(CommTvtWork *sys);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_SYSTEM_H
