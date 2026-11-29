#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_SELECT_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_SELECT_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_callselect.c: the list of the persons to call on the lower screen

#define LOCAL_TVT_SELECT_MAX 6

// The results of the list
enum {
    LOCAL_TVT_SELECT_NONE,
    LOCAL_TVT_SELECT_CALL,
    LOCAL_TVT_SELECT_EXIT,
};

struct LocalTvtCallSelectSetup {
    RivalDataSave *rival;
    LocalTvtMessage *message;
    CellActorUnit *unit;
    MsgData *msgData;
    // The messages of the names
    u32 names[LOCAL_TVT_SELECT_MAX];
    BOOL enabled[LOCAL_TVT_SELECT_MAX];
    int count;
};

LocalTvtCallSelect *LocalTvtCallSelect_Create(const LocalTvtCallSelectSetup *setup, HeapID heapId);
void LocalTvtCallSelect_Free(LocalTvtCallSelect *select);
void LocalTvtCallSelect_Main(LocalTvtCallSelect *select);
u32 LocalTvtCallSelect_GetResult(LocalTvtCallSelect *select);
int LocalTvtCallSelect_GetSelected(LocalTvtCallSelect *select);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_CALL_SELECT_H
