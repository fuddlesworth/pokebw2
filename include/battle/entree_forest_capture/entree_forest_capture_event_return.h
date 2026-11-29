#ifndef POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_EVENT_RETURN_H
#define POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_EVENT_RETURN_H

// Overlay 330's event_pdc_return.c, after its embedded name: the return from the Entree Forest's capture (overlay
// 172's pdc.c). For a caught Pokémon it registers it in the Pokédex, shows the Pokédex entry (overlay 297), offers a
// nickname (overlay 280) and puts it in the party, or in a box when the party is full

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// How the capture ended
enum {
    ENTREE_FOREST_CAPTURE_RESULT_CAUGHT = 1,
    // The Pokémon was seen but not caught
    ENTREE_FOREST_CAPTURE_RESULT_SEEN,
};

typedef struct {
    GameData *gameData;
    // PDC_RESULT_*
    u32 result;
    PartyPkm *pkm;
} EventEntreeForestCaptureReturnParam;

EventEntreeForestCaptureReturnParam *EventEntreeForestCaptureReturn_CreateParam(GameData *gameData, u32 result,
                                                                                PartyPkm *pkm, HeapID heapId);
void EventEntreeForestCaptureReturn_FreeParam(EventEntreeForestCaptureReturnParam *param);

extern const GameProcFunctions EVENT_ENTREE_FOREST_CAPTURE_RETURN_PROC_FUNCTIONS;

#endif // POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_EVENT_RETURN_H
