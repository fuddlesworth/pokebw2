#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_MICROPHONE_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_MICROPHONE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's microphone: recording the voice, packing it with IMA ADPCM, and playing the other side's voice

XtransceiverCommMicrophone *XtransceiverCommMicrophone_Create(HeapID heapId);
void XtransceiverCommMicrophone_Delete(XtransceiverCommMicrophone *work);
void XtransceiverCommMicrophone_Update(XtransceiverCommMicrophone *work);
void XtransceiverCommMicrophone_Draw(XtransceiverCommMicrophone *work);
BOOL XtransceiverCommMicrophone_StartRecording(XtransceiverCommMicrophone *work);
BOOL XtransceiverCommMicrophone_StopRecording(XtransceiverCommMicrophone *work);
BOOL XtransceiverCommMicrophone_IsRecording(XtransceiverCommMicrophone *work);
u32 XtransceiverCommMicrophone_GetRecordedSize(XtransceiverCommMicrophone *work);
void *XtransceiverCommMicrophone_GetBuffer(XtransceiverCommMicrophone *work);
u32 XtransceiverCommMicrophone_Encode(XtransceiverCommMicrophone *work, const s16 *src, u8 *dst, u32 size);
u32 XtransceiverCommMicrophone_Decode(XtransceiverCommMicrophone *work, const s8 *src, s16 *dst, u32 size);
void XtransceiverCommMicrophone_Debug(XtransceiverCommMicrophone *work);
BOOL XtransceiverCommMicrophone_Play(XtransceiverCommMicrophone *work, const void *data, u32 size, int volume,
                                     int speed);
void XtransceiverCommMicrophone_StopPlaying(XtransceiverCommMicrophone *work);
BOOL XtransceiverCommMicrophone_IsPlaying(XtransceiverCommMicrophone *work);
u32 XtransceiverCommMicrophone_GetPlaySize(XtransceiverCommMicrophone *work);
u16 XtransceiverCommMicrophone_GetPlayFrames(XtransceiverCommMicrophone *work);
u16 XtransceiverCommMicrophone_GetPlayLength(XtransceiverCommMicrophone *work);
BOOL XtransceiverCommMicrophone_IsReady(XtransceiverCommMicrophone *work);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_MICROPHONE_H
