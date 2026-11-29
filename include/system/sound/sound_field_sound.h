#ifndef POKEBW2_SYSTEM_SOUND_SOUND_FIELD_SOUND_H
#define POKEBW2_SYSTEM_SOUND_SOUND_FIELD_SOUND_H

// The field's sound system (src/system/sound/sound_field_sound_system.c) and the zone BGM choice
// (src/system/sound/sound_field_sound.c). Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except
// FieldSound_IsBGMChanging, FieldSound_IsPopDone, FieldSound_RingRingtone, FieldSound_StopRingtone,
// FieldSound_DuckVolume and FieldSound_RestoreVolume

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// A request to the field's sound system
typedef enum {
    FIELD_SOUND_COMMAND_NULL = 0x0,
    FIELD_SOUND_FADE_IN = 0x1,
    FIELD_SOUND_FADE_OUT = 0x2,
    FIELD_SOUND_BGM_PUSH = 0x3,
    FIELD_SOUND_BGM_POP = 0x4,
    FIELD_SOUND_BGM_CHANGE = 0x5,
    FIELD_SOUND_BGM_PREPARE = 0x6,
    FIELD_SOUND_BGM_PLAY = 0x7,
} FieldSoundCommand;

// src/system/sound/sound_field_sound_system.c
FieldSound *FieldSound_Create(GameData *gameData, HeapID heapId);
void FieldSound_Free(FieldSound *fieldSound);
u32 FieldSound_BGMGetStackIndex(FieldSound *fieldSound);
u32 FieldSound_GetNowBGM(const FieldSound *fieldSound);
// Whether the BGM is changing, fading, being pushed or popped
BOOL FieldSound_IsBGMChanging(FieldSound *fieldSound);
BOOL FieldSound_IsBusy(FieldSound *fieldSound);
// Whether no pop is still running or queued
BOOL FieldSound_IsPopDone(FieldSound *fieldSound);
void FieldSound_SendRequest(FieldSound *fieldSound, FieldSoundCommand command, u32 bgm, u16 fadeOutFrames,
                            u16 fadeInFrames);
// Called every frame
void FieldSound_Update(FieldSound *fieldSound);
void FieldSound_Release(FieldSound *fieldSound, GameData *gameData);
void FieldSound_SetPlayerVolumeFade(FieldSound *fieldSound, u8 volume, u8 duration);
// Ring and stop the ringtone
void FieldSound_RingRingtone(FieldSound *fieldSound);
void FieldSound_StopRingtone(FieldSound *fieldSound);
// Ambient sound effects: a looped one is played again after a stop by any of the flags is lifted. volume is 0 to 127,
// or FIELD_SOUND_AMBIENCE_VOLUME_DEFAULT for the sequence's own
#define FIELD_SOUND_AMBIENCE_VOLUME_DEFAULT 0xffff
// The stop flag that the BGM push sets
#define FIELD_SOUND_AMBIENCE_STOP_BGM_PUSH 0x1
// The stop flag of the BGM that a script plays, which the script's map BGM and the end of its sub event lift
#define FIELD_SOUND_AMBIENCE_STOP_SCRIPT_BGM 0x2
void FieldSound_PlayAmbience(FieldSound *fieldSound, u32 se);
void FieldSound_PlayAmbienceEx(FieldSound *fieldSound, u32 se, u32 volume);
void FieldSound_SetAmbienceVolume(FieldSound *fieldSound, u32 se, u16 volume);
void FieldSound_StopAmbience(FieldSound *fieldSound, u32 se);
void FieldSound_StopAmbienceAll(FieldSound *fieldSound, u32 flags);
void FieldSound_ResumeAmbience(FieldSound *fieldSound, u32 flags);

// src/system/sound/sound_field_sound.c
// Changes to the zone's BGM, fading in only when the player is cycling
void FieldSound_ChangeZoneBGM(FieldSound *fieldSound, GameData *gameData, u16 zoneId);
// Prepares the zone's BGM, for FieldSound_FadeInImmediate to start
void FieldSound_SetZoneBGM(FieldSound *fieldSound, GameData *gameData, u16 zoneId, u8 season);
void FieldSound_FadeInImmediate(FieldSound *fieldSound, GameData *gameData);
// Changes to the BGM for the player's new state (walking, cycling or surfing)
void FieldSound_SetBGMOnPlayerExStateChange(FieldSound *fieldSound, GameData *gameData, u16 zoneId);
// Silences the 3D sound and lowers the BGM, such as for a menu over the field
void FieldSound_DuckVolume(FieldSound *fieldSound, INTERACTIVE_SOUND *interactiveSound);
void FieldSound_RestoreVolume(FieldSound *fieldSound, INTERACTIVE_SOUND *interactiveSound);
u32 GetMapBGMIDByPlayerState2(GameData *gameData, s32 zoneId, u8 season);
u32 GameData_GetNowBGM(GameData *gameData);
// Whether an event flag or the Funfest puts another BGM on the zone
BOOL GameData_IsZoneBGMOverriden(GameData *gameData, s32 zoneId);

#endif // POKEBW2_SYSTEM_SOUND_SOUND_FIELD_SOUND_H
