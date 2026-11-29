#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CALL_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CALL_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's calls: the list of the machines nearby, joining one's call or calling up to three, and waiting
// for an answer

CtvtCall *XtransceiverCommCall_Create(CommTvtWork *sys, HeapID heapId);
void XtransceiverCommCall_Delete(CommTvtWork *sys, CtvtCall *call);
void XtransceiverCommCall_Enter(CommTvtWork *sys, CtvtCall *call);
void XtransceiverCommCall_Leave(CommTvtWork *sys, CtvtCall *call);
// Returns the mode to go on to, COMM_XTRANSCEIVER_MODE_CALL to stay
int XtransceiverCommCall_Main(CommTvtWork *sys, CtvtCall *call);
// Whether mac is a machine of the list that runs Black or White
BOOL XtransceiverCommCall_IsBlackWhite(CommTvtWork *sys, CtvtCall *call, const u8 *mac);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CALL_H
