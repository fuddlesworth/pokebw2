#ifndef POKEBW2_MUSICAL_MUSICAL_DRESS_UP_SYSTEM_H
#define POKEBW2_MUSICAL_MUSICAL_DRESS_UP_SYSTEM_H

// Overlay 12's musical_dressup_sys.c: the proc that runs overlay 208's dressing room

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"
#include "system/save_data/save_data_musical.h"

typedef struct {
    // Overlay 211's communication work, or NULL
    MusicalCommFunctionWork *comm;
    MusicalPokemon *pokemon;
    MusicalSave *save;
} MusicalDressUpParam;

MusicalDressUpParam *MusicalDressUpParam_Create(HeapID heapId, MusicalPokemon *pokemon, SaveControl *save);
void MusicalDressUpParam_Free(MusicalDressUpParam *param);

extern GameProcFunctions MUSICAL_DRESS_UP_PROC_FUNCTIONS;

#endif // POKEBW2_MUSICAL_MUSICAL_DRESS_UP_SYSTEM_H
