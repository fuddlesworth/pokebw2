#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_SELECT_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_SELECT_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_callselect.c: the list of the persons to call on the lower screen

#define LOCAL_XTRANSCEIVER_SELECT_MAX 6

// The results of the list
enum {
    LOCAL_XTRANSCEIVER_SELECT_NONE,
    LOCAL_XTRANSCEIVER_SELECT_CALL,
    LOCAL_XTRANSCEIVER_SELECT_EXIT,
};

struct LocalTvtCallSelectSetup {
    RivalDataSave *rival;
    LocalTvtMessage *message;
    CellActorUnit *unit;
    MsgData *messageData;
    // The messages of the names
    u32 names[LOCAL_XTRANSCEIVER_SELECT_MAX];
    BOOL enabled[LOCAL_XTRANSCEIVER_SELECT_MAX];
    int count;
};

LocalTvtCallSelect *LocalXtransceiverCallSelect_Create(const LocalTvtCallSelectSetup *setup, HeapID heapId);
void LocalXtransceiverCallSelect_Free(LocalTvtCallSelect *select);
void LocalXtransceiverCallSelect_Main(LocalTvtCallSelect *select);
u32 LocalXtransceiverCallSelect_GetResult(LocalTvtCallSelect *select);
int LocalXtransceiverCallSelect_GetSelected(LocalTvtCallSelect *select);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_SELECT_H
