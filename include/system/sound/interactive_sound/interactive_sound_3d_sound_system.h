#ifndef POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_3D_SOUND_SYSTEM_H
#define POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_3D_SOUND_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The interactive sound system's 3D sound: sets the volume and pan of a BGM's tracks from where each of up to 16 sound
// units is relative to a listener. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

// A sound unit, by its index
typedef enum {
    INTERACTIVE_SOUND_3DS_UNIT_COUNT = 16,
} InteractiveSound3DSoundUnitIndex;

InteractiveSound3DSoundSystem *InteractiveSound3DSoundSystem_Create(HeapID heapId);
void InteractiveSound3DSoundSystem_Free(InteractiveSound3DSoundSystem *sys);
void InteractiveSound3DSoundSystem_Update(InteractiveSound3DSoundSystem *sys);
void InteractiveSound3DSoundSystem_Enable(InteractiveSound3DSoundSystem *sys);
void InteractiveSound3DSoundSystem_Disable(InteractiveSound3DSoundSystem *sys);
void InteractiveSound3DSoundSystem_ChangeZone(InteractiveSound3DSoundSystem *sys, u16 zoneId);
// The master volume moves toward volume, at most 127, a few steps each update
void InteractiveSound3DSoundSystem_RequestChangeMasterVolume(InteractiveSound3DSoundSystem *sys, u8 volume);
// A unit plays its tracks at volume where it is, fading to silence at range from it
void InteractiveSound3DSoundSystem_EnableUnit(InteractiveSound3DSoundSystem *sys, InteractiveSound3DSoundUnitIndex unit,
                                              fx32 range, s32 volume);
BOOL InteractiveSound3DSoundSystem_IsUnitEnabled(InteractiveSound3DSoundSystem *sys,
                                                 InteractiveSound3DSoundUnitIndex unit);
void InteractiveSound3DSoundSystem_SetUnitLocation(InteractiveSound3DSoundSystem *sys,
                                                   InteractiveSound3DSoundUnitIndex unit, const VecFx32 *pos);
// The listener is at pos, facing target
void InteractiveSound3DSoundSystem_SetListener(InteractiveSound3DSoundSystem *sys, const VecFx32 *pos,
                                               const VecFx32 *target);

#endif // POKEBW2_SYSTEM_SOUND_INTERACTIVE_SOUND_INTERACTIVE_SOUND_3D_SOUND_SYSTEM_H
