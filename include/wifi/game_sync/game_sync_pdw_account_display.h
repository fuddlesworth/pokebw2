#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_DISPLAY_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_DISPLAY_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Dream World account screens' display (pdwacc_disp.c): their BGs, with a palette cycle and a scrolling top screen

PdwAccDisp *PdwAccDisplay_Create(HeapID heapId);
void PdwAccDisplay_Main(PdwAccDisp *disp);
void PdwAccDisplay_Free(PdwAccDisp *disp);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_DISPLAY_H
