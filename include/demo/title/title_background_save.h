#ifndef POKEBW2_DEMO_TITLE_TITLE_BACKGROUND_SAVE_H
#define POKEBW2_DEMO_TITLE_TITLE_BACKGROUND_SAVE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Creates a new game's save data a step at a time while the intro runs, pausing around the name entries (ov162)

typedef struct SaveControlInterrupt SaveControlInterrupt;

SaveControlInterrupt *SaveControlInterrupt_Create(HeapID heapId, SaveControl *save);
void SaveControlInterrupt_Free(SaveControlInterrupt *interrupt);
void SaveControlInterrupt_Start(SaveControlInterrupt *interrupt);
// While saving, returns the save control's SAVE_RESULT_*. Idle/paused return CONTINUE;
// an already-finished or disabled task returns OK, even after an earlier NG.
u32 SaveControlInterrupt_Update(SaveControlInterrupt *interrupt);
void SaveControlInterrupt_Pause(SaveControlInterrupt *interrupt);
void SaveControlInterrupt_Resume(SaveControlInterrupt *interrupt);
BOOL SaveControlInterrupt_IsPausedOrDone(SaveControlInterrupt *interrupt);
void SaveControlInterrupt_Nop(SaveControlInterrupt *interrupt);
BOOL SaveControlInterrupt_IsDone(SaveControlInterrupt *interrupt);

#endif // POKEBW2_DEMO_TITLE_TITLE_BACKGROUND_SAVE_H
