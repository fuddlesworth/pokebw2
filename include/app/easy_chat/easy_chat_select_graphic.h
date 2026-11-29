#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_SELECT_GRAPHIC_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_SELECT_GRAPHIC_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

// pms_select_graphic.c: the BGs and cell actors of the phrase select of overlay 185. The names are ours

typedef struct EasyChatSelectGraphic EasyChatSelectGraphic;

EasyChatSelectGraphic *EasyChatSelectGraphic_Create(u32 layout, HeapID heapId);
void EasyChatSelectGraphic_Delete(EasyChatSelectGraphic *graphic);
// Called every frame
void EasyChatSelectGraphic_Main(EasyChatSelectGraphic *graphic);
CellActorUnit *EasyChatSelectGraphic_GetCellActorUnit(EasyChatSelectGraphic *graphic);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_SELECT_GRAPHIC_H
