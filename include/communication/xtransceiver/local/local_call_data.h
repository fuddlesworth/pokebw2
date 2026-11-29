#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_DATA_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_DATA_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_calldata.c: the table of the calls and the save data of the calls made

LocalTvtCallData *LocalXtransceiverCallData_Create(GameSystem *gsys, GameData *gameData, HeapID heapId);
void LocalXtransceiverCallData_Free(LocalTvtCallData *data);
// The background and the object of the face of a person the player calls, for the calls made so far
u32 LocalXtransceiverCallData_GetBackground(LocalTvtCallData *data, u16 person);
u32 LocalXtransceiverCallData_GetObject(LocalTvtCallData *data, u16 person);
u32 LocalXtransceiverCallData_GetBadgeCount(LocalTvtCallData *data);
GameData *LocalXtransceiverCallData_GetGameData(LocalTvtCallData *data);
// The messages of the call with a person, for the calls made so far
u16 LocalXtransceiverCallData_GetGreetingMessage(LocalTvtCallData *data, u16 person);
u16 LocalXtransceiverCallData_GetChatMessage(LocalTvtCallData *data, u16 person);
u16 LocalXtransceiverCallData_GetByeMessage(LocalTvtCallData *data, u16 person);
u16 LocalXtransceiverCallData_GetExtraMessage(LocalTvtCallData *data, u16 person);
BOOL LocalXtransceiverCallData_CanCall(LocalTvtCallData *data, u16 person);
BOOL LocalXtransceiverCallData_IsListed(LocalTvtCallData *data, u16 person);
// The background and the object of a face in a zone, by its battle background and weather
u32 LocalXtransceiverCallData_GetZoneBackground(LocalTvtCallData *data, u16 zoneId);
u32 LocalXtransceiverCallData_GetZoneObject(LocalTvtCallData *data, u16 zoneId);
// The calls made with a person, which count up to a maximum
u16 LocalXtransceiverCallData_GetCallCount(LocalTvtCallData *data, u16 person);
BOOL LocalXtransceiverCallData_IsPlayerMale(LocalTvtCallData *data);
void LocalXtransceiverCallData_AddCall(LocalTvtCallData *data, u16 person, u32 max);
void LocalXtransceiverCallData_SetMeeting(LocalTvtCallData *data, u32 value);
void LocalXtransceiverCallData_SetMeetingToday(LocalTvtCallData *data);
BOOL LocalXtransceiverCallData_IsMeetingToday(LocalTvtCallData *data);
void LocalXtransceiverCallData_ClearMeetingIfMet(LocalTvtCallData *data);
BOOL LocalXtransceiverCallData_IsSecretUnknown(LocalTvtCallData *data);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_DATA_H
