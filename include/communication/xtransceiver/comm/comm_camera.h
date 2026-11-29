#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CAMERA_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CAMERA_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "twl/camera.h"

// The Xtransceiver's video: the DSi camera's frames, and each member's picture in a window of the top screen

CtvtCamera *XtransceiverCommCamera_Create(CommTvtWork *sys, HeapID heapId);
void XtransceiverCommCamera_Delete(CommTvtWork *sys, CtvtCamera *work);
void XtransceiverCommCamera_Update(CommTvtWork *sys, CtvtCamera *work);
void XtransceiverCommCamera_Draw(CommTvtWork *sys, CtvtCamera *work);
void XtransceiverCommCamera_StopCamera(CommTvtWork *sys, CtvtCamera *work);
BOOL XtransceiverCommCamera_IsSoundDone(CommTvtWork *sys, CtvtCamera *work);
void XtransceiverCommCamera_SetDirty(CommTvtWork *sys, CtvtCamera *work, u8 member);
void XtransceiverCommCamera_ClearDirty(CommTvtWork *sys, CtvtCamera *work, u8 member);
void XtransceiverCommCamera_Redraw(CommTvtWork *sys, CtvtCamera *work, BOOL fadeIn, BOOL updateDisplay);
BOOL XtransceiverCommCamera_IsRedrawing(CommTvtWork *sys, CtvtCamera *work);
u16 XtransceiverCommCamera_GetWidth(CommTvtWork *sys, CtvtCamera *work);
u16 XtransceiverCommCamera_GetHeight(CommTvtWork *sys, CtvtCamera *work);
void *XtransceiverCommCamera_GetOwnPicture(CommTvtWork *sys, CtvtCamera *work);
void *XtransceiverCommCamera_GetPicture(CommTvtWork *sys, CtvtCamera *work, u8 member);
u32 XtransceiverCommCamera_GetPictureSize(CommTvtWork *sys, CtvtCamera *work);
void XtransceiverCommCamera_SetWindow(CommTvtWork *sys, CtvtCamera *work, u8 member);
void XtransceiverCommCamera_MarkWindow(CommTvtWork *sys, CtvtCamera *work, u8 member);
BOOL XtransceiverCommCamera_IsWindowMoving(CommTvtWork *sys, CtvtCamera *work, u8 member);
void XtransceiverCommCamera_SetEffect(CommTvtWork *sys, CtvtCamera *work, CAMERAEffect effect);
void XtransceiverCommCamera_StartRecording(CommTvtWork *sys, CtvtCamera *work);
void XtransceiverCommCamera_EndRecording(CommTvtWork *sys, CtvtCamera *work);
CameraSystem *XtransceiverCommCamera_GetCameraSystem(CommTvtWork *sys, CtvtCamera *work);
void XtransceiverCommCamera_Restart(CommTvtWork *sys, CtvtCamera *work);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CAMERA_H
