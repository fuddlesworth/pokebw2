#ifndef POKEBW2_FIELD_MENU_MENU_ELECTRONIC_SCOREBOARD_H
#define POKEBW2_FIELD_MENU_MENU_ELECTRONIC_SCOREBOARD_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

ElectronicScoreboard *ElectronicScoreboard_Create(G3DResource *texture, const char *texName, const char *plName,
                                                  const StringBuf *text, u16 x, u16 y, HeapID heapId);
void ElectronicScoreboard_Free(ElectronicScoreboard *board);
void ElectronicScoreboard_Update(ElectronicScoreboard *board);

#endif // POKEBW2_FIELD_MENU_MENU_ELECTRONIC_SCOREBOARD_H
