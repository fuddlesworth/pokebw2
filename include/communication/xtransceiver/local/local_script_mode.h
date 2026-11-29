#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_SCRIPT_MODE_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_SCRIPT_MODE_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_scriptmode.c: plays a call's script

LocalXtransceiverScriptMode *LocalXtransceiverScriptMode_Create(HeapID heapId, GameSystem *gsys, GameData *gameData,
                                                                u16 scriptId, LocalXtransceiverCharacter *character);
void LocalXtransceiverScriptMode_Free(LocalXtransceiverScriptMode *mode);
BOOL LocalXtransceiverScriptMode_Main(LocalXtransceiverScriptMode *mode);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_SCRIPT_MODE_H
