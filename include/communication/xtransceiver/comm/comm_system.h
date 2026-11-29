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

XtransceiverCommCamera *CommXtransceiver_GetCamera(CommXtransceiverWork *sys);
XtransceiverCommComm *CommXtransceiver_GetComm(CommXtransceiverWork *sys);
XtransceiverCommTalk *CommXtransceiver_GetTalk(CommXtransceiverWork *sys);
XtransceiverCommMicrophone *CommXtransceiver_GetMicrophone(CommXtransceiverWork *sys);
DrawSystem *CommXtransceiver_GetDrawSystem(CommXtransceiverWork *sys);
XtransceiverCommGame *CommXtransceiver_GetGame(CommXtransceiverWork *sys);
XtransceiverCommCall *CommXtransceiver_GetCall(CommXtransceiverWork *sys);
CommXtransceiverParam *CommXtransceiver_GetParam(CommXtransceiverWork *sys);
HeapID CommXtransceiver_GetHeapId(CommXtransceiverWork *sys);
ArcTool *CommXtransceiver_GetArc(CommXtransceiverWork *sys);
u32 CommXtransceiver_GetObjResource(CommXtransceiverWork *sys, int index);
CellActorUnit *CommXtransceiver_GetCellActorUnit(CommXtransceiverWork *sys);
BOOL CommXtransceiver_GetFadeInBoth(CommXtransceiverWork *sys);
void CommXtransceiver_SetFadeInBoth(CommXtransceiverWork *sys, BOOL value);
Font *CommXtransceiver_GetFont(CommXtransceiverWork *sys);
MessageData *CommXtransceiver_GetMessageData(CommXtransceiverWork *sys);
PrintQueue *CommXtransceiver_GetPrintQueue(CommXtransceiverWork *sys);
AppTaskMenuResource *CommXtransceiver_GetTaskMenuResource(CommXtransceiverWork *sys);
u8 CommXtransceiver_GetMode(CommXtransceiverWork *sys);
u8 CommXtransceiver_GetNextMode(CommXtransceiverWork *sys);
void CommXtransceiver_SetErrorShown(CommXtransceiverWork *sys);
BOOL CommXtransceiver_IsErrorShown(CommXtransceiverWork *sys);
u8 CommXtransceiver_GetMemberCount(CommXtransceiverWork *sys);
void CommXtransceiver_SetMemberCount(CommXtransceiverWork *sys, u8 count);
int CommXtransceiver_GetDisplayMode(CommXtransceiverWork *sys);
BOOL CommXtransceiver_IsZoomed(CommXtransceiverWork *sys);
void CommXtransceiver_SendZoom(CommXtransceiverWork *sys, BOOL zoomed);
void CommXtransceiver_ToggleZoom(CommXtransceiverWork *sys);
void CommXtransceiver_SetZoomed(CommXtransceiverWork *sys, BOOL zoomed);
u8 CommXtransceiver_GetSelfIndex(CommXtransceiverWork *sys);
void CommXtransceiver_SetSelfIndex(CommXtransceiverWork *sys, u8 index);
BOOL CommXtransceiver_IsEnding(CommXtransceiverWork *sys);
void CommXtransceiver_SetEnding(CommXtransceiverWork *sys, BOOL value);
BOOL CommXtransceiver_GetViewSwapped(CommXtransceiverWork *sys);
void CommXtransceiver_ToggleViewSwapped(CommXtransceiverWork *sys);
BOOL CommXtransceiver_GetInputLocked(CommXtransceiverWork *sys);
void CommXtransceiver_SetInputLocked(CommXtransceiverWork *sys, BOOL value);
BOOL CommXtransceiver_GetEndRequested(CommXtransceiverWork *sys);
void CommXtransceiver_SetEndRequested(CommXtransceiverWork *sys, BOOL value);
BOOL CommXtransceiver_IsLaunchModeCall(CommXtransceiverWork *sys);
BOOL CommXtransceiver_CanExchangePhotos(CommXtransceiverWork *sys);
void CommXtransceiver_ClearCanExchangePhotos(CommXtransceiverWork *sys);
BOOL CommXtransceiver_IsPictureLocked(CommXtransceiverWork *sys);
void CommXtransceiver_SetPictureLocked(CommXtransceiverWork *sys, BOOL value);
BOOL CommXtransceiver_IsCameraEnabled(void);
// The yes/no menus and the cancel button, at a corner in tiles
AppTaskMenu *CommXtransceiver_OpenConfirmMenu(CommXtransceiverWork *sys);
AppTaskMenu *CommXtransceiver_OpenConfirmMenuAt(CommXtransceiverWork *sys, u8 right, u8 bottom);
AppTaskMenu *CommXtransceiver_OpenCancelMenu(CommXtransceiverWork *sys, u8 right, u8 bottom);
void CommXtransceiver_ClearNameWindows(CommXtransceiverWork *sys);
void CommXtransceiver_ClearAndTransferNameWindows(CommXtransceiverWork *sys);
void CommXtransceiver_PlaceSlotMarker(CommXtransceiverWork *sys, u8 talker);
void CommXtransceiver_HideSlotMarker(CommXtransceiverWork *sys);
void CommXtransceiver_SavePeerRecord(CommXtransceiverWork *sys, const XtransceiverCommCommMemberInfo *info);
void CommXtransceiver_CreateTimeIcon(CommXtransceiverWork *sys, BmpWindow *window);
void CommXtransceiver_DeleteTimeIcon(CommXtransceiverWork *sys);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_SYSTEM_H
