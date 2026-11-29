#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_MICROPHONE_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_MICROPHONE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's microphone: recording the voice, packing it with IMA ADPCM, and playing the other side's voice

CtvtMic *XtransceiverCommMicrophone_Create(HeapID heapId);
void XtransceiverCommMicrophone_Delete(CtvtMic *work);
void XtransceiverCommMicrophone_Update(CtvtMic *work);
void XtransceiverCommMicrophone_Draw(CtvtMic *work);
BOOL XtransceiverCommMicrophone_StartRecording(CtvtMic *work);
BOOL XtransceiverCommMicrophone_StopRecording(CtvtMic *work);
BOOL XtransceiverCommMicrophone_IsRecording(CtvtMic *work);
u32 XtransceiverCommMicrophone_GetRecordedSize(CtvtMic *work);
void *XtransceiverCommMicrophone_GetBuffer(CtvtMic *work);
u32 XtransceiverCommMicrophone_Encode(CtvtMic *work, const s16 *src, u8 *dst, u32 size);
u32 XtransceiverCommMicrophone_Decode(CtvtMic *work, const s8 *src, s16 *dst, u32 size);
void XtransceiverCommMicrophone_Debug(CtvtMic *work);
BOOL XtransceiverCommMicrophone_Play(CtvtMic *work, const void *data, u32 size, int volume, int speed);
void XtransceiverCommMicrophone_StopPlaying(CtvtMic *work);
BOOL XtransceiverCommMicrophone_IsPlaying(CtvtMic *work);
u32 XtransceiverCommMicrophone_GetPlaySize(CtvtMic *work);
u16 XtransceiverCommMicrophone_GetPlayFrames(CtvtMic *work);
u16 XtransceiverCommMicrophone_GetPlayLength(CtvtMic *work);
BOOL XtransceiverCommMicrophone_IsReady(CtvtMic *work);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_MICROPHONE_H
