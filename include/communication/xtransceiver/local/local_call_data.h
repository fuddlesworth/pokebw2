#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_DATA_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_DATA_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_calldata.c: the table of the calls and the save data of the calls made

LocalXtransceiverCallData *LocalXtransceiverCallData_Create(GameSystem *gsys, GameData *gameData, HeapID heapId);
void LocalXtransceiverCallData_Free(LocalXtransceiverCallData *data);
// The background and the object of the face of a person the player calls, for the calls made so far
u32 LocalXtransceiverCallData_GetBackground(LocalXtransceiverCallData *data, u16 person);
u32 LocalXtransceiverCallData_GetObject(LocalXtransceiverCallData *data, u16 person);
u32 LocalXtransceiverCallData_GetBadgeCount(LocalXtransceiverCallData *data);
GameData *LocalXtransceiverCallData_GetGameData(LocalXtransceiverCallData *data);
// The messages of the call with a person, for the calls made so far
u16 LocalXtransceiverCallData_GetGreetingMessage(LocalXtransceiverCallData *data, u16 person);
u16 LocalXtransceiverCallData_GetChatMessage(LocalXtransceiverCallData *data, u16 person);
u16 LocalXtransceiverCallData_GetByeMessage(LocalXtransceiverCallData *data, u16 person);
u16 LocalXtransceiverCallData_GetExtraMessage(LocalXtransceiverCallData *data, u16 person);
BOOL LocalXtransceiverCallData_CanCall(LocalXtransceiverCallData *data, u16 person);
BOOL LocalXtransceiverCallData_IsListed(LocalXtransceiverCallData *data, u16 person);
// The background and the object of a face in a zone, by its battle background and weather
u32 LocalXtransceiverCallData_GetZoneBackground(LocalXtransceiverCallData *data, u16 zoneId);
u32 LocalXtransceiverCallData_GetZoneObject(LocalXtransceiverCallData *data, u16 zoneId);
// The calls made with a person, which count up to a maximum
u16 LocalXtransceiverCallData_GetCallCount(LocalXtransceiverCallData *data, u16 person);
BOOL LocalXtransceiverCallData_IsPlayerMale(LocalXtransceiverCallData *data);
void LocalXtransceiverCallData_AddCall(LocalXtransceiverCallData *data, u16 person, u32 max);
void LocalXtransceiverCallData_SetMeeting(LocalXtransceiverCallData *data, u32 value);
void LocalXtransceiverCallData_SetMeetingToday(LocalXtransceiverCallData *data);
BOOL LocalXtransceiverCallData_IsMeetingToday(LocalXtransceiverCallData *data);
void LocalXtransceiverCallData_ClearMeetingIfMet(LocalXtransceiverCallData *data);
BOOL LocalXtransceiverCallData_IsSecretUnknown(LocalXtransceiverCallData *data);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_DATA_H
