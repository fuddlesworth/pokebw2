#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_CHEREN_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_CHEREN_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

void LocalXtransceiverCheren_Setup(LocalXtransceiverPersonFuncs *funcs, MessageData *messageData, GameData *gameData,
                                   HeapID heapId);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_PERSON_CHEREN_H
