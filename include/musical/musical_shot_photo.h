#ifndef POKEBW2_MUSICAL_MUSICAL_SHOT_PHOTO_H
#define POKEBW2_MUSICAL_MUSICAL_SHOT_PHOTO_H

// Overlay 209's mus_shot_photo.c: the photo of a musical's finale, drawn on the main screen with the stage's actors

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"

MusShotPhoto *MusicalShotPhoto_Create(MusicalShot *shot, HeapID heapId);
void MusicalShotPhoto_Delete(MusShotPhoto *photo);
void MusicalShotPhoto_Main(MusShotPhoto *photo);

#endif // POKEBW2_MUSICAL_MUSICAL_SHOT_PHOTO_H
