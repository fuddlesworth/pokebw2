#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_SECRET_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_SECRET_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

void LocalXtransceiverSecret_Setup(LocalXtransceiverPersonFuncs *funcs, MessageData *messageData, GameData *gameData,
                                   LocalXtransceiverCallData *callData, BOOL unk, HeapID heapId);
// The face of the person, which depends on the player's gender
u16 LocalXtransceiverSecret_GetFacePerson(LocalXtransceiverCallData *data);
// The message of the name of the person, whose name the player learns later
u16 LocalXtransceiverSecret_GetNameMessage(LocalXtransceiverCallData *data);
// How often the Xtransceiver rings before the person answers
u32 LocalXtransceiverSecret_GetRingCount(LocalXtransceiverCallData *data);
// The stage of the calls with the person for a count of calls, and what a stage has
u32 LocalXtransceiverSecret_GetStage(int callCount);
u32 LocalXtransceiverSecret_CanCallStage(u32 stage);
u32 LocalXtransceiverSecret_GetStageCount(u32 stage);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_SECRET_H
