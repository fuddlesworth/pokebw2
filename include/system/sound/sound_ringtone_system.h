#ifndef POKEBW2_SYSTEM_SOUND_SOUND_RINGTONE_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_SOUND_RINGTONE_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The field sound system's ringtone (ringtone_sys.c): rings SEQ_SE_SYS_35 for up to 900 frames with the other sound
// players silenced, and follows the lid: closing it while nothing rings sets the master volume to 0.
// RingtoneSystem_Create is swan's (https://github.com/ds-pokemon-hacking/swan, GPL-3.0); the other names are ours

RingtoneSystem *RingtoneSystem_Create(HeapID heapId, PlayerVolumeFader *fader);
void RingtoneSystem_Free(RingtoneSystem *sys);
// Called every frame: stops the ringtone once it has rung its time
void RingtoneSystem_Update(RingtoneSystem *sys);
void RingtoneSystem_Ring(RingtoneSystem *sys);
void RingtoneSystem_Stop(RingtoneSystem *sys);
// Sets the lid callbacks back to the ringtone's, after something else replaced them
void RingtoneSystem_RestoreLidCallbacks(void);

#endif // POKEBW2_SYSTEM_SOUND_SOUND_RINGTONE_SYSTEM_H
