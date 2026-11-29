#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_DRAW_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_DRAW_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's drawing mode, over the video of the top screen

XtransceiverCommDraw *XtransceiverCommDraw_Create(CommXtransceiverWork *sys, HeapID heapId);
void XtransceiverCommDraw_Delete(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
void XtransceiverCommDraw_Enter(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
void XtransceiverCommDraw_Leave(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
// Returns the mode to go on to, COMM_XTRANSCEIVER_MODE_DRAW to stay
int XtransceiverCommDraw_Main(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_DRAW_H
