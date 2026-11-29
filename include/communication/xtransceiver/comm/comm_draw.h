#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_DRAW_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_DRAW_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Xtransceiver's drawing mode, over the video of the top screen

CtvtDraw *XtransceiverCommDraw_Create(CommTvtWork *sys, HeapID heapId);
void XtransceiverCommDraw_Delete(CommTvtWork *sys, CtvtDraw *draw);
void XtransceiverCommDraw_Enter(CommTvtWork *sys, CtvtDraw *draw);
void XtransceiverCommDraw_Leave(CommTvtWork *sys, CtvtDraw *draw);
// Returns the mode to go on to, COMM_XTRANSCEIVER_MODE_DRAW to stay
int XtransceiverCommDraw_Main(CommTvtWork *sys, CtvtDraw *draw);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_COMM_COMM_DRAW_H
