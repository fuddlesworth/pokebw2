#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_DISPLAY_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_DISPLAY_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Dream World account screens' display (pdwacc_disp.c): their BGs, with a palette cycle and a scrolling top screen

PdwAccDisplay *PdwAccDisplay_Create(HeapID heapId);
void PdwAccDisplay_Main(PdwAccDisplay *disp);
void PdwAccDisplay_Free(PdwAccDisplay *disp);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_DISPLAY_H
