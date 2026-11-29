#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CALL_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CALL_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's calls: the list of the machines nearby, joining one's call or calling up to three, and waiting
// for an answer

XtransceiverCommCall *XtransceiverCommCall_Create(CommXtransceiverWork *sys, HeapID heapId);
void XtransceiverCommCall_Delete(CommXtransceiverWork *sys, XtransceiverCommCall *call);
void XtransceiverCommCall_Enter(CommXtransceiverWork *sys, XtransceiverCommCall *call);
void XtransceiverCommCall_Leave(CommXtransceiverWork *sys, XtransceiverCommCall *call);
// Returns the mode to go on to, COMM_XTRANSCEIVER_MODE_CALL to stay
int XtransceiverCommCall_Main(CommXtransceiverWork *sys, XtransceiverCommCall *call);
// Whether mac is a machine of the list that runs Black or White
BOOL XtransceiverCommCall_IsBlackWhite(CommXtransceiverWork *sys, XtransceiverCommCall *call, const u8 *mac);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_CALL_H
