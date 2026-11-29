#ifndef POKEBW2_MUSICAL_MUSICAL_SHOT_INFO_H
#define POKEBW2_MUSICAL_MUSICAL_SHOT_INFO_H

// Overlay 209's mus_shot_info.c: the touch screen that goes with a musical's photo

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"

MusShotInfo *MusicalShotInfo_Create(MusicalShot *shot, MusicalSave *save, BOOL askSave, MusCommWork *comm,
                                    HeapID heapId);
void MusicalShotInfo_Delete(MusShotInfo *info);
void MusicalShotInfo_Main(MusShotInfo *info);
BOOL MusicalShotInfo_IsFinished(MusShotInfo *info);

#endif // POKEBW2_MUSICAL_MUSICAL_SHOT_INFO_H
