#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_MODE_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_MODE_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_callmode.c: the calls the player makes

// Whether the player picks the person, or the call is with LOCAL_XTRANSCEIVER_CALL_SECRET at once
enum {
    LOCAL_XTRANSCEIVER_CALL_MODE_SELECT,
    LOCAL_XTRANSCEIVER_CALL_MODE_SECRET,
    LOCAL_XTRANSCEIVER_CALL_MODE_2,
};

struct LocalTvtCallModeSetup {
    GameSystem *gsys;
    GameData *gameData;
    LocalTvtChara *character;
    LocalTvtMessage *message;
    CellActorUnit *unit;
    // LOCAL_TVT_CALL_MODE_*
    u32 mode;
};

LocalTvtCallMode *LocalXtransceiverCallMode_Create(const LocalTvtCallModeSetup *setup, HeapID heapId);
void LocalXtransceiverCallMode_Free(LocalTvtCallMode *mode);
BOOL LocalXtransceiverCallMode_Main(LocalTvtCallMode *mode);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_MODE_H
