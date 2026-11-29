#ifndef POKEBW2_APP_DRESS_UP_FITTING_DRESS_UP_FITTING_H
#define POKEBW2_APP_DRESS_UP_FITTING_DRESS_UP_FITTING_H

// Overlay 208's dup_fitting.c (named after its string, which the file guessed from "dress up" and "fitting"): the
// musical's dressing room, where the player puts props on the Pokémon before the show. Overlay 12's
// musical_dressup_sys.c runs it, with a copy of its parameter

#include "types.h"
#include "gfl/heap/heap.h"
#include "musical/musical_dress_up_system.h"

// The dressing room's work, whose layout only dup_fitting.c needs
typedef struct DressUpFittingWork DressUpFittingWork;

DressUpFittingWork *DressUpFitting_Create(MusicalDressUpParam *param, HeapID heapId);
void DressUpFitting_Free(DressUpFittingWork *work);
// Runs a frame, and returns 2 once the player is done, else 0
u32 DressUpFitting_Main(DressUpFittingWork *work);

#endif // POKEBW2_APP_DRESS_UP_FITTING_DRESS_UP_FITTING_H
