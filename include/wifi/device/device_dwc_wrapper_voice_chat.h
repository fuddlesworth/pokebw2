#ifndef POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_VOICE_CHAT_H
#define POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_VOICE_CHAT_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/mic.h"

// dwc_rap_vchat.c, in overlay 29 ahead of Nintendo's voice chat library: the game's side of the Wi-Fi voice chat. The
// ROM names no file

// Runs the voice chat a frame; stalled is whether the connection is too slow to send the voice
void DWCWrapperVoiceChat_Update(BOOL stalled);
// Hands a packet that came from a machine to the library, returning whether it was the library's
BOOL DWCWrapperVoiceChat_ReceivePacket(int aid, u8 *data, int size);
// Starts the voice chat in a heap, coded as the library's codec number says, for some machines
void DWCWrapperVoiceChat_Start(HeapID heapId, int codec, int count);
void DWCWrapperVoiceChat_RequestEnd(void);
// Sets the function called once the voice chat has ended
void DWCWrapperVoiceChat_SetEndCallback(void (*callback)(void));
void DWCWrapperVoiceChat_End(void);
BOOL DWCWrapperVoiceChat_GetSpeaking(void);
BOOL DWCWrapperVoiceChat_AddHeard(u32 netIds, int myNetId);
BOOL DWCWrapperVoiceChat_RemoveHeard(int myNetId);
void DWCWrapperVoiceChat_SetMuted(BOOL muted);

#endif // POKEBW2_WIFI_DEVICE_DEVICE_DWC_WRAPPER_VOICE_CHAT_H
