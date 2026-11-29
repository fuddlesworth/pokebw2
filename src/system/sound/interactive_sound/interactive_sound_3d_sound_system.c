// The ROM names this file iss_3ds_sys.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/sound/interactive_sound/interactive_sound_3d_sound_system.h"
#include "system/sound/sound_system.h"

// The interactive sound system's 3D sound. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

// No config is used: the BGM has no entry in the 3D sound archive
#define INTERACTIVE_SOUND_3DS_CONFIG_NONE 0xff
// How far a unit's volume and pan move toward their targets each update
#define INTERACTIVE_SOUND_3DS_VOLUME_STEP 16
#define INTERACTIVE_SOUND_3DS_PAN_STEP 32

// A BGM that plays in 3D, from the 3D sound archive
typedef struct {
    u32 bgm;
    // The tracks that the units play, which start muted
    u16 trackMask;
} InteractiveSound3DSoundConfig;

// A source of sound, which plays its track at a volume that falls with its distance from the listener
typedef struct {
    BOOL enabled;
    VecFx32 pos;
    // How far it can be heard
    fx32 range;
    // Its volume where it is
    s32 volume;
    u16 trackMask;
} InteractiveSound3DSoundUnit;

struct InteractiveSound3DSoundSystem {
    HeapID heapId;
    BOOL enabled;
    u8 targetMasterVolume;
    u8 masterVolume;
    // How far the master volume moves toward its target each update
    u8 masterVolumeStep;
    VecFx32 listenerPosition;
    VecFx32 listenerTarget;
    InteractiveSound3DSoundUnit units[INTERACTIVE_SOUND_3DS_UNIT_COUNT];
    s32 unitVolume[INTERACTIVE_SOUND_3DS_UNIT_COUNT];
    s32 unitPan[INTERACTIVE_SOUND_3DS_UNIT_COUNT];
    InteractiveSound3DSoundConfig *configs;
    u8 configCount;
    u8 usedConfigId;
};

static void InteractiveSound3DSoundSystem_Init(InteractiveSound3DSoundSystem *sys);
static void InteractiveSound3DSoundSystem_LoadArcData(InteractiveSound3DSoundSystem *sys);
static void InteractiveSound3DSoundSystem_FreeEntries(InteractiveSound3DSoundSystem *sys);
static void InteractiveSound3DSoundSystem_SetUsedConfigID(InteractiveSound3DSoundSystem *sys, u8 configId);
static u8 InteractiveSound3DSoundSystem_DecideUsedConfigID(InteractiveSound3DSoundSystem *sys, u32 bgm);
static void InteractiveSound3DSoundSystem_Reset(InteractiveSound3DSoundSystem *sys);
static void InteractiveSound3DSoundSystem_EnableUnitCore(InteractiveSound3DSoundSystem *sys,
                                                         InteractiveSound3DSoundUnitIndex unit, fx32 range, s32 volume);
static void InteractiveSound3DSoundSystem_SetUnitLocationCore(InteractiveSound3DSoundSystem *sys,
                                                              InteractiveSound3DSoundUnitIndex unit,
                                                              const VecFx32 *pos);
static void InteractiveSound3DSoundSystem_SetListenerCore(InteractiveSound3DSoundSystem *sys, const VecFx32 *pos,
                                                          const VecFx32 *target);
static void InteractiveSound3DSoundSystem_EnableCore(InteractiveSound3DSoundSystem *sys);
static void InteractiveSound3DSoundSystem_DisableCore(InteractiveSound3DSoundSystem *sys);
static void InteractiveSound3DSoundSystem_UpdateCore(InteractiveSound3DSoundSystem *sys);
static void InteractiveSound3DSoundSystem_ChangeZoneCore(InteractiveSound3DSoundSystem *sys, u16 zoneId);
static void InteractiveSound3DSoundSystem_MuteConfig(InteractiveSound3DSoundSystem *sys);
static void InteractiveSound3DSoundSystem_CalculationUnitVolume(InteractiveSound3DSoundSystem *sys,
                                                                InteractiveSound3DSoundUnitIndex unit);
static void InteractiveSound3DSoundSystem_CalculationUnitPan(InteractiveSound3DSoundSystem *sys,
                                                             InteractiveSound3DSoundUnitIndex unit);
static s32 InteractiveSound3DSoundUnit_CalculationVolume(const InteractiveSound3DSoundUnit *unit,
                                                         const VecFx32 *listenerPosition);
static void InteractiveSound3DSoundSystem_RaiseUnitVolume(InteractiveSound3DSoundSystem *sys,
                                                          InteractiveSound3DSoundUnitIndex unit, s32 volume);
static void InteractiveSound3DSoundSystem_LowerUnitVolume(InteractiveSound3DSoundSystem *sys,
                                                          InteractiveSound3DSoundUnitIndex unit, s32 volume);
static void InteractiveSound3DSoundSystem_CommitVolume(InteractiveSound3DSoundSystem *sys,
                                                       InteractiveSound3DSoundUnitIndex unit);
static s32 InteractiveSound3DSoundUnit_CalculationPan(const InteractiveSound3DSoundUnit *unit,
                                                      const VecFx32 *listenerPosition, const VecFx32 *listenerTarget);
static void InteractiveSound3DSoundSystem_LowerUnitPan(InteractiveSound3DSoundSystem *sys,
                                                       InteractiveSound3DSoundUnitIndex unit, s32 pan);
static void InteractiveSound3DSoundSystem_RaiseUnitPan(InteractiveSound3DSoundSystem *sys,
                                                       InteractiveSound3DSoundUnitIndex unit, s32 pan);
static void InteractiveSound3DSoundSystem_CommitPan(InteractiveSound3DSoundSystem *sys,
                                                    InteractiveSound3DSoundUnitIndex unit);
static void InteractiveSound3DSoundSystem_UpdateMasterVolume(InteractiveSound3DSoundSystem *sys);
static u8 InteractiveSound3DSoundSystem_AdjustVolume(InteractiveSound3DSoundSystem *sys, u8 volume);

InteractiveSound3DSoundSystem *InteractiveSound3DSoundSystem_Create(HeapID heapId) {
    InteractiveSound3DSoundSystem *sys =
        GFL_HeapAllocate(heapId, sizeof(InteractiveSound3DSoundSystem), FALSE, "iss_3ds_sys.c", 164);

    sys->heapId = heapId;
    sys->enabled = FALSE;
    sys->targetMasterVolume = SND_VOLUME_MAX;
    sys->masterVolume = SND_VOLUME_MAX;
    sys->masterVolumeStep = 4;
    sys->listenerPosition.x = 0;
    sys->listenerPosition.y = 0;
    sys->listenerPosition.z = 0;
    sys->listenerTarget.x = 0;
    sys->listenerTarget.y = 0;
    sys->listenerTarget.z = 0;
    InteractiveSound3DSoundSystem_Reset(sys);
    InteractiveSound3DSoundSystem_Init(sys);
    InteractiveSound3DSoundSystem_LoadArcData(sys);
    return sys;
}

void InteractiveSound3DSoundSystem_Free(InteractiveSound3DSoundSystem *sys) {
    InteractiveSound3DSoundSystem_FreeEntries(sys);
    GFL_HeapFree(sys);
}

void InteractiveSound3DSoundSystem_Update(InteractiveSound3DSoundSystem *sys) {
    InteractiveSound3DSoundSystem_UpdateCore(sys);
}

void InteractiveSound3DSoundSystem_Enable(InteractiveSound3DSoundSystem *sys) {
    InteractiveSound3DSoundSystem_EnableCore(sys);
}

void InteractiveSound3DSoundSystem_Disable(InteractiveSound3DSoundSystem *sys) {
    InteractiveSound3DSoundSystem_DisableCore(sys);
}

void InteractiveSound3DSoundSystem_ChangeZone(InteractiveSound3DSoundSystem *sys, u16 zoneId) {
    InteractiveSound3DSoundSystem_ChangeZoneCore(sys, zoneId);
}

void InteractiveSound3DSoundSystem_RequestChangeMasterVolume(InteractiveSound3DSoundSystem *sys, u8 volume) {
    if (volume > SND_VOLUME_MAX) {
        volume = SND_VOLUME_MAX;
    }
    sys->targetMasterVolume = volume;
}

void InteractiveSound3DSoundSystem_EnableUnit(InteractiveSound3DSoundSystem *sys, InteractiveSound3DSoundUnitIndex unit,
                                              fx32 range, s32 volume) {
    InteractiveSound3DSoundSystem_EnableUnitCore(sys, unit, range, volume);
}

BOOL InteractiveSound3DSoundSystem_IsUnitEnabled(InteractiveSound3DSoundSystem *sys,
                                                 InteractiveSound3DSoundUnitIndex unit) {
    return sys->units[unit].enabled;
}

void InteractiveSound3DSoundSystem_SetUnitLocation(InteractiveSound3DSoundSystem *sys,
                                                   InteractiveSound3DSoundUnitIndex unit, const VecFx32 *pos) {
    InteractiveSound3DSoundSystem_SetUnitLocationCore(sys, unit, pos);
}

void InteractiveSound3DSoundSystem_SetListener(InteractiveSound3DSoundSystem *sys, const VecFx32 *pos,
                                               const VecFx32 *target) {
    InteractiveSound3DSoundSystem_SetListenerCore(sys, pos, target);
}

static void InteractiveSound3DSoundSystem_Init(InteractiveSound3DSoundSystem *sys) {
    sys->configs = NULL;
    sys->configCount = 0;
    sys->usedConfigId = INTERACTIVE_SOUND_3DS_CONFIG_NONE;
}

static void InteractiveSound3DSoundSystem_LoadArcData(InteractiveSound3DSoundSystem *sys) {
    u32 i;
    HeapID heapId = sys->heapId;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_ISS_3D_SOUND, HEAPID_TAIL(heapId));
    u8 count = GFL_ArcToolGetDataMax(arc);

    sys->configCount = count;
    sys->configs = GFL_HeapAllocate(heapId, sizeof(InteractiveSound3DSoundConfig) * count, FALSE, "iss_3ds_sys.c", 377);
    for (i = 0; i < count; i++) {
        GFL_ArcToolRead(arc, i, &sys->configs[i]);
    }
    GFL_ArcToolFree(arc);
}

static void InteractiveSound3DSoundSystem_FreeEntries(InteractiveSound3DSoundSystem *sys) {
    GFL_HeapFree(sys->configs);
    InteractiveSound3DSoundSystem_Init(sys);
}

static void InteractiveSound3DSoundSystem_SetUsedConfigID(InteractiveSound3DSoundSystem *sys, u8 configId) {
    if (sys->usedConfigId != configId) {
        sys->usedConfigId = configId;
    }
}

static u8 InteractiveSound3DSoundSystem_DecideUsedConfigID(InteractiveSound3DSoundSystem *sys, u32 bgm) {
    u8 i;
    u8 count;

    if (sys->configs == NULL) {
        return INTERACTIVE_SOUND_3DS_CONFIG_NONE;
    }
    count = sys->configCount;
    for (i = 0; i < count; i++) {
        if (bgm == sys->configs[i].bgm) {
            return i;
        }
    }
    return INTERACTIVE_SOUND_3DS_CONFIG_NONE;
}

static void InteractiveSound3DSoundSystem_Reset(InteractiveSound3DSoundSystem *sys) {
    InteractiveSound3DSoundUnitIndex i;

    for (i = 0; i < INTERACTIVE_SOUND_3DS_UNIT_COUNT; i++) {
        sys->units[i].enabled = FALSE;
        sys->units[i].volume = SND_VOLUME_MAX;
        sys->units[i].trackMask = 1 << i;
        sys->unitVolume[i] = 0;
        sys->unitPan[i] = 0;
    }
}

static void InteractiveSound3DSoundSystem_EnableUnitCore(InteractiveSound3DSoundSystem *sys,
                                                         InteractiveSound3DSoundUnitIndex unit, fx32 range,
                                                         s32 volume) {
    InteractiveSound3DSoundUnit *u = &sys->units[unit];

    if (u->enabled != TRUE) {
        u->enabled = TRUE;
        u->range = range;
        u->volume = volume;
    }
}

static void InteractiveSound3DSoundSystem_SetUnitLocationCore(InteractiveSound3DSoundSystem *sys,
                                                              InteractiveSound3DSoundUnitIndex unit,
                                                              const VecFx32 *pos) {
    InteractiveSound3DSoundUnit *u = &sys->units[unit];

    if (u->enabled) {
        VEC_Set(&u->pos, pos->x, pos->y, pos->z);
    }
}

static void InteractiveSound3DSoundSystem_SetListenerCore(InteractiveSound3DSoundSystem *sys, const VecFx32 *pos,
                                                          const VecFx32 *target) {
    VEC_Set(&sys->listenerPosition, pos->x, pos->y, pos->z);
    VEC_Set(&sys->listenerTarget, target->x, target->y, target->z);
}

static void InteractiveSound3DSoundSystem_EnableCore(InteractiveSound3DSoundSystem *sys) {
    if (!sys->enabled) {
        sys->enabled = TRUE;
        InteractiveSound3DSoundSystem_SetUsedConfigID(
            sys, InteractiveSound3DSoundSystem_DecideUsedConfigID(sys, GFL_SoundBGMGetID()));
        InteractiveSound3DSoundSystem_MuteConfig(sys);
    }
}

static void InteractiveSound3DSoundSystem_DisableCore(InteractiveSound3DSoundSystem *sys) {
    if (sys->enabled) {
        sys->enabled = FALSE;
    }
}

static void InteractiveSound3DSoundSystem_UpdateCore(InteractiveSound3DSoundSystem *sys) {
    InteractiveSound3DSoundUnitIndex i;

    if (!sys->enabled) {
        return;
    }
    InteractiveSound3DSoundSystem_UpdateMasterVolume(sys);
    for (i = 0; i < INTERACTIVE_SOUND_3DS_UNIT_COUNT; i++) {
        if (sys->units[i].enabled) {
            InteractiveSound3DSoundSystem_CalculationUnitVolume(sys, i);
            InteractiveSound3DSoundSystem_CalculationUnitPan(sys, i);
            InteractiveSound3DSoundSystem_CommitVolume(sys, i);
            InteractiveSound3DSoundSystem_CommitPan(sys, i);
        }
    }
}

static void InteractiveSound3DSoundSystem_ChangeZoneCore(InteractiveSound3DSoundSystem *sys, u16 zoneId) {
    InteractiveSound3DSoundSystem_Reset(sys);
}

static void InteractiveSound3DSoundSystem_MuteConfig(InteractiveSound3DSoundSystem *sys) {
    if (sys->usedConfigId != INTERACTIVE_SOUND_3DS_CONFIG_NONE) {
        GFL_SoundBGMSetVolume(sys->configs[sys->usedConfigId].trackMask, 0);
    }
}

static void InteractiveSound3DSoundSystem_CalculationUnitVolume(InteractiveSound3DSoundSystem *sys,
                                                                InteractiveSound3DSoundUnitIndex unit) {
    s32 volume;
    InteractiveSound3DSoundUnit *u = &sys->units[unit];

    if (u->enabled) {
        volume = InteractiveSound3DSoundUnit_CalculationVolume(u, &sys->listenerPosition);
        if (sys->unitVolume[unit] < volume) {
            InteractiveSound3DSoundSystem_RaiseUnitVolume(sys, unit, volume);
        } else if (volume < sys->unitVolume[unit]) {
            InteractiveSound3DSoundSystem_LowerUnitVolume(sys, unit, volume);
        }
    }
}

static void InteractiveSound3DSoundSystem_CalculationUnitPan(InteractiveSound3DSoundSystem *sys,
                                                             InteractiveSound3DSoundUnitIndex unit) {
    s32 pan;
    InteractiveSound3DSoundUnit *u = &sys->units[unit];

    if (u->enabled) {
        pan = InteractiveSound3DSoundUnit_CalculationPan(u, &sys->listenerPosition, &sys->listenerTarget);
        if (pan < sys->unitPan[unit]) {
            InteractiveSound3DSoundSystem_LowerUnitPan(sys, unit, pan);
        } else if (sys->unitPan[unit] < pan) {
            InteractiveSound3DSoundSystem_RaiseUnitPan(sys, unit, pan);
        }
    }
}

static s32 InteractiveSound3DSoundUnit_CalculationVolume(const InteractiveSound3DSoundUnit *unit,
                                                         const VecFx32 *listenerPosition) {
    VecFx32 diff;
    fx32 distance;
    f32 ratio;

    VEC_Subtract(&unit->pos, listenerPosition, &diff);
    distance = VEC_Mag(&diff);
    if (unit->range < distance) {
        return 0;
    }
    ratio = FX_FX32_TO_F32(FX_Div(unit->range - distance, unit->range));
    return unit->volume * ratio;
}

static void InteractiveSound3DSoundSystem_RaiseUnitVolume(InteractiveSound3DSoundSystem *sys,
                                                          InteractiveSound3DSoundUnitIndex unit, s32 volume) {
    s32 newVolume = sys->unitVolume[unit] + INTERACTIVE_SOUND_3DS_VOLUME_STEP;

    if (volume < newVolume) {
        newVolume = volume;
    }
    sys->unitVolume[unit] = newVolume;
}

static void InteractiveSound3DSoundSystem_LowerUnitVolume(InteractiveSound3DSoundSystem *sys,
                                                          InteractiveSound3DSoundUnitIndex unit, s32 volume) {
    s32 newVolume = sys->unitVolume[unit] - INTERACTIVE_SOUND_3DS_VOLUME_STEP;

    if (newVolume < volume) {
        newVolume = volume;
    }
    sys->unitVolume[unit] = newVolume;
}

static void InteractiveSound3DSoundSystem_CommitVolume(InteractiveSound3DSoundSystem *sys,
                                                       InteractiveSound3DSoundUnitIndex unit) {
    GFL_SoundBGMSetVolume(sys->units[unit].trackMask,
                          InteractiveSound3DSoundSystem_AdjustVolume(sys, sys->unitVolume[unit]));
}

// The pan of a unit: how far it is to the listener's right, from -128 to 127, along the ground
static s32 InteractiveSound3DSoundUnit_CalculationPan(const InteractiveSound3DSoundUnit *unit,
                                                      const VecFx32 *listenerPosition, const VecFx32 *listenerTarget) {
    VecFx32 toTarget;
    VecFx32 toUnit;
    VecFx32 toUnitFlat;
    VecFx32 up;
    VecFx32 toUnitVertical;
    VecFx32 right;
    VecFx32 vertical;
    VecFx32 forward;
    VecFx32 pos = *listenerPosition;
    VecFx32 target = *listenerTarget;
    VecFx32 unitPosition = unit->pos;
    fx32 height;
    s32 pan;

    VEC_Subtract(&target, &pos, &toTarget);
    VEC_Subtract(&unitPosition, &pos, &toUnit);
    VEC_Set(&up, 0, FX32_ONE, 0);
    VEC_Normalize(&toTarget, &forward);
    VEC_CrossProduct(&forward, &up, &right);
    VEC_Normalize(&right, &right);
    VEC_CrossProduct(&right, &forward, &vertical);
    // The original normalizes it twice
    VEC_Normalize(&vertical, &vertical);
    VEC_Normalize(&vertical, &vertical);
    height = VEC_DotProduct(&toUnit, &vertical);
    toUnitVertical.x = FX_Mul(vertical.x, height);
    toUnitVertical.y = FX_Mul(vertical.y, height);
    toUnitVertical.z = FX_Mul(vertical.z, height);
    VEC_Subtract(&toUnit, &toUnitVertical, &toUnitFlat);
    VEC_Normalize(&toUnitFlat, &toUnitFlat);
    pan = 128.0f * FX_FX32_TO_F32(VEC_DotProduct(&right, &toUnitFlat));
    if (pan < -128) {
        pan = -128;
    }
    if (pan > 127) {
        pan = 127;
    }
    return pan;
}

static void InteractiveSound3DSoundSystem_LowerUnitPan(InteractiveSound3DSoundSystem *sys,
                                                       InteractiveSound3DSoundUnitIndex unit, s32 pan) {
    s32 newPan = sys->unitPan[unit] - INTERACTIVE_SOUND_3DS_PAN_STEP;

    if (newPan < pan) {
        newPan = pan;
    }
    sys->unitPan[unit] = newPan;
}

static void InteractiveSound3DSoundSystem_RaiseUnitPan(InteractiveSound3DSoundSystem *sys,
                                                       InteractiveSound3DSoundUnitIndex unit, s32 pan) {
    s32 newPan = sys->unitPan[unit] + INTERACTIVE_SOUND_3DS_PAN_STEP;

    if (pan < newPan) {
        newPan = pan;
    }
    sys->unitPan[unit] = newPan;
}

static void InteractiveSound3DSoundSystem_CommitPan(InteractiveSound3DSoundSystem *sys,
                                                    InteractiveSound3DSoundUnitIndex unit) {
    GFL_SoundBGMSetParams(sys->units[unit].trackMask, 256, 0, sys->unitPan[unit]);
}

static void InteractiveSound3DSoundSystem_UpdateMasterVolume(InteractiveSound3DSoundSystem *sys) {
    int diff;

    if (sys->masterVolume != sys->targetMasterVolume) {
        diff = sys->targetMasterVolume - sys->masterVolume;
        if ((diff > 0 ? diff : -diff) >= sys->masterVolumeStep) {
            if (diff < 0) {
                diff = -sys->masterVolumeStep;
            } else {
                diff = sys->masterVolumeStep;
            }
        }
        sys->masterVolume += diff;
    }
}

static u8 InteractiveSound3DSoundSystem_AdjustVolume(InteractiveSound3DSoundSystem *sys, u8 volume) {
    return (u32)(sys->masterVolume * volume) / SND_VOLUME_MAX;
}
