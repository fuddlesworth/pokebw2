#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CAMERA_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CAMERA_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "twl/camera.h"

// The Xtransceiver's video: the DSi camera's frames, and each member's picture in a window of the top screen

XtransceiverCommCamera *XtransceiverCommCamera_Create(CommXtransceiverWork *sys, HeapID heapId);
void XtransceiverCommCamera_Delete(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void XtransceiverCommCamera_Update(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void XtransceiverCommCamera_Draw(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void XtransceiverCommCamera_StopCamera(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
BOOL XtransceiverCommCamera_IsSoundDone(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void XtransceiverCommCamera_SetDirty(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member);
void XtransceiverCommCamera_ClearDirty(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member);
void XtransceiverCommCamera_Redraw(CommXtransceiverWork *sys, XtransceiverCommCamera *work, BOOL fadeIn,
                                   BOOL updateDisplay);
BOOL XtransceiverCommCamera_IsRedrawing(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
u16 XtransceiverCommCamera_GetWidth(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
u16 XtransceiverCommCamera_GetHeight(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void *XtransceiverCommCamera_GetOwnPicture(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void *XtransceiverCommCamera_GetPicture(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member);
u32 XtransceiverCommCamera_GetPictureSize(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void XtransceiverCommCamera_SetWindow(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member);
void XtransceiverCommCamera_MarkWindow(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member);
BOOL XtransceiverCommCamera_IsWindowMoving(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member);
void XtransceiverCommCamera_SetEffect(CommXtransceiverWork *sys, XtransceiverCommCamera *work, CAMERAEffect effect);
void XtransceiverCommCamera_StartRecording(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void XtransceiverCommCamera_EndRecording(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
CameraSystem *XtransceiverCommCamera_GetCameraSystem(CommXtransceiverWork *sys, XtransceiverCommCamera *work);
void XtransceiverCommCamera_Restart(CommXtransceiverWork *sys, XtransceiverCommCamera *work);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CAMERA_H
