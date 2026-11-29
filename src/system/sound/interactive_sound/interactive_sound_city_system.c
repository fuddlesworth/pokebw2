// The ROM names this file iss_city_sys.c.
#include "types.h"
#include "constants/arc.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "system/sound/interactive_sound/interactive_sound_city_system.h"
#include "system/sound/interactive_sound/interactive_sound_city_unit.h"
#include "system/sound/sound_system.h"

// The interactive sound system's cities. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except
// InteractiveSoundCitySystem_Free, InteractiveSoundCitySystem_Init, InteractiveSoundCitySystem_UnloadUnits and
// InteractiveSoundCitySystem_UnloadUnitsCore

// The BGM's tracks that the city sets the volume of
#define INTERACTIVE_SOUND_CITY_TRACK_MASK ((1 << 8) | (1 << 9))
// The master volume's change per frame while it fades
#define INTERACTIVE_SOUND_CITY_FADE_STEP 2
// The unit index while the player's zone has no unit
#define INTERACTIVE_SOUND_CITY_UNIT_NONE 0xff

enum {
    // Follows the emitter volume at full master volume
    INTERACTIVE_SOUND_CITY_STATE_EMITTER_ONLY,
    // Fades the master volume in
    INTERACTIVE_SOUND_CITY_STATE_EMITTER_MASTER_UP,
    // Fades the master volume out
    INTERACTIVE_SOUND_CITY_STATE_EMITTER_MASTER_DOWN,
};

struct InteractiveSoundCitySystem {
    PlayerState *player;
    BOOL enabled;
    u32 state;
    // The volume at the player's position, from the unit
    int emitterVolume;
    int masterVolume;
    InteractiveSoundCityUnit **units;
    u8 unitCount;
    u8 nowUnitIndex;
};

static void InteractiveSoundCitySystem_Init(InteractiveSoundCitySystem *sys, HeapID heapId, PlayerState *player);
static void InteractiveSoundCitySystem_LoadUnits(InteractiveSoundCitySystem *sys, HeapID heapId);
static void InteractiveSoundCitySystem_UnloadUnits(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_LoadUnitsCore(InteractiveSoundCitySystem *sys, HeapID heapId);
static void InteractiveSoundCitySystem_UnloadUnitsCore(InteractiveSoundCitySystem *sys);
static u32 InteractiveSoundCitySystem_GetState(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_SetState(InteractiveSoundCitySystem *sys, u32 state);
static void InteractiveSoundCitySystem_EnableCore(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_DisableCore(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_ChangeZoneCore(InteractiveSoundCitySystem *sys, u16 zoneId);
static u16 InteractiveSoundCitySystem_GetNowZoneID(InteractiveSoundCitySystem *sys);
static BOOL InteractiveSoundCitySystem_IsEnabled(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_UpdateCore(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_UpdateState_EmitterOnly(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_UpdateState_EmitterMasterUp(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_UpdateState_EmitterMasterDown(InteractiveSoundCitySystem *sys);
static InteractiveSoundCityUnit *InteractiveSoundCitySystem_GetNowUnit(InteractiveSoundCitySystem *sys);
static u8 InteractiveSoundCitySystem_GetNowUnitIndex(InteractiveSoundCitySystem *sys);
static BOOL InteractiveSoundCitySystem_IsUnitBound(InteractiveSoundCitySystem *sys);
static BOOL InteractiveSoundCitySystem_IsZoneRegist(InteractiveSoundCitySystem *sys, u16 zoneId);
static BOOL InteractiveSoundCitySystem_SetUnitByZone(InteractiveSoundCitySystem *sys, u16 zoneId);
static u8 InteractiveSoundCitySystem_FindUnitByZone(InteractiveSoundCitySystem *sys, u16 zoneId);
static int InteractiveSoundCitySystem_GetMasterVolume(InteractiveSoundCitySystem *sys);
static BOOL InteractiveSoundCitySystem_RaiseVolume(InteractiveSoundCitySystem *sys);
static BOOL InteractiveSoundCitySystem_LowerVolume(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_SetMasterVolume(InteractiveSoundCitySystem *sys, int volume);
static int InteractiveSoundCitySystem_GetNowEmitterVolume(InteractiveSoundCitySystem *sys);
static BOOL InteractiveSoundCitySystem_UpdateEmitter(InteractiveSoundCitySystem *sys);
static u8 InteractiveSoundCitySystem_CalculationEmitterVolume(InteractiveSoundCitySystem *sys);
static void InteractiveSoundCitySystem_SetNowEmitterVolume(InteractiveSoundCitySystem *sys, int volume);
static void InteractiveSoundCitySystem_CommitVolume(InteractiveSoundCitySystem *sys);
static int InteractiveSoundCitySystem_CalculationVolume(InteractiveSoundCitySystem *sys);

InteractiveSoundCitySystem *InteractiveSoundCitySystem_Create(PlayerState *player, HeapID heapId) {
    InteractiveSoundCitySystem *sys =
        GFL_HeapAllocate(heapId, sizeof(InteractiveSoundCitySystem), FALSE, "iss_city_sys.c", 147);
    InteractiveSoundCitySystem_Init(sys, heapId, player);
    InteractiveSoundCitySystem_LoadUnits(sys, heapId);
    return sys;
}

void InteractiveSoundCitySystem_Free(InteractiveSoundCitySystem *sys) {
    InteractiveSoundCitySystem_UnloadUnits(sys);
    GFL_HeapFree(sys);
}

void InteractiveSoundCitySystem_Update(InteractiveSoundCitySystem *sys) {
    if (InteractiveSoundCitySystem_IsEnabled(sys)) {
        InteractiveSoundCitySystem_UpdateCore(sys);
    }
}

void InteractiveSoundCitySystem_Enable(InteractiveSoundCitySystem *sys) {
    InteractiveSoundCitySystem_EnableCore(sys);
}

void InteractiveSoundCitySystem_Disable(InteractiveSoundCitySystem *sys) {
    InteractiveSoundCitySystem_DisableCore(sys);
}

void InteractiveSoundCitySystem_ChangeZone(InteractiveSoundCitySystem *sys, u16 zoneId) {
    InteractiveSoundCitySystem_ChangeZoneCore(sys, zoneId);
}

static void InteractiveSoundCitySystem_Init(InteractiveSoundCitySystem *sys, HeapID heapId, PlayerState *player) {
    sys->player = player;
    sys->enabled = FALSE;
    sys->state = INTERACTIVE_SOUND_CITY_STATE_EMITTER_ONLY;
    sys->emitterVolume = 0;
    sys->masterVolume = 0;
    sys->units = NULL;
    sys->unitCount = 0;
    sys->nowUnitIndex = INTERACTIVE_SOUND_CITY_UNIT_NONE;
}

static void InteractiveSoundCitySystem_LoadUnits(InteractiveSoundCitySystem *sys, HeapID heapId) {
    InteractiveSoundCitySystem_LoadUnitsCore(sys, heapId);
}

static void InteractiveSoundCitySystem_UnloadUnits(InteractiveSoundCitySystem *sys) {
    InteractiveSoundCitySystem_UnloadUnitsCore(sys);
}

static void InteractiveSoundCitySystem_LoadUnitsCore(InteractiveSoundCitySystem *sys, HeapID heapId) {
    int i;
    int count = GFL_ArcSystemGetDataMax(ARCID_ISS_CITY);

    sys->unitCount = count;
    sys->units = GFL_HeapAllocate(heapId, count * sizeof(InteractiveSoundCityUnit *), FALSE, "iss_city_sys.c", 334);
    for (i = 0; i < count; i++) {
        sys->units[i] = InteractiveSoundCityUnit_Create(heapId, i);
    }
}

static void InteractiveSoundCitySystem_UnloadUnitsCore(InteractiveSoundCitySystem *sys) {
    int i;
    int count = sys->unitCount;

    for (i = 0; i < count; i++) {
        InteractiveSoundCityUnit_Free(sys->units[i]);
    }
    GFL_HeapFree(sys->units);
    sys->units = NULL;
}

static u32 InteractiveSoundCitySystem_GetState(InteractiveSoundCitySystem *sys) {
    return sys->state;
}

static void InteractiveSoundCitySystem_SetState(InteractiveSoundCitySystem *sys, u32 state) {
    sys->state = state;
}

static void InteractiveSoundCitySystem_EnableCore(InteractiveSoundCitySystem *sys) {
    if (InteractiveSoundCitySystem_IsEnabled(sys)) {
        return;
    }
    sys->enabled = TRUE;
    InteractiveSoundCitySystem_SetNowEmitterVolume(sys, 0);
    InteractiveSoundCitySystem_CommitVolume(sys);
    InteractiveSoundCitySystem_SetUnitByZone(sys, InteractiveSoundCitySystem_GetNowZoneID(sys));
    if (InteractiveSoundCitySystem_IsUnitBound(sys) == TRUE) {
        InteractiveSoundCitySystem_SetState(sys, INTERACTIVE_SOUND_CITY_STATE_EMITTER_MASTER_UP);
    } else {
        InteractiveSoundCitySystem_SetState(sys, INTERACTIVE_SOUND_CITY_STATE_EMITTER_ONLY);
    }
}

static void InteractiveSoundCitySystem_DisableCore(InteractiveSoundCitySystem *sys) {
    if (InteractiveSoundCitySystem_IsEnabled(sys)) {
        sys->enabled = FALSE;
    }
}

static void InteractiveSoundCitySystem_ChangeZoneCore(InteractiveSoundCitySystem *sys, u16 zoneId) {
    if (!InteractiveSoundCitySystem_IsEnabled(sys)) {
        return;
    }
    // Going from one unit's zone straight into another's turns the system off
    if (InteractiveSoundCitySystem_IsUnitBound(sys) == TRUE &&
        InteractiveSoundCitySystem_IsZoneRegist(sys, zoneId) == TRUE) {
        InteractiveSoundCitySystem_DisableCore(sys);
        return;
    }
    InteractiveSoundCitySystem_SetUnitByZone(sys, zoneId);
    if (InteractiveSoundCitySystem_IsUnitBound(sys) == TRUE) {
        InteractiveSoundCitySystem_SetMasterVolume(sys, 0);
        InteractiveSoundCitySystem_SetState(sys, INTERACTIVE_SOUND_CITY_STATE_EMITTER_MASTER_UP);
    } else {
        InteractiveSoundCitySystem_SetState(sys, INTERACTIVE_SOUND_CITY_STATE_EMITTER_MASTER_DOWN);
    }
}

static u16 InteractiveSoundCitySystem_GetNowZoneID(InteractiveSoundCitySystem *sys) {
    return PlayerState_GetZoneID(sys->player);
}

static BOOL InteractiveSoundCitySystem_IsEnabled(InteractiveSoundCitySystem *sys) {
    return sys->enabled;
}

static void InteractiveSoundCitySystem_UpdateCore(InteractiveSoundCitySystem *sys) {
    switch (InteractiveSoundCitySystem_GetState(sys)) {
    case INTERACTIVE_SOUND_CITY_STATE_EMITTER_ONLY:
        InteractiveSoundCitySystem_UpdateState_EmitterOnly(sys);
        break;
    case INTERACTIVE_SOUND_CITY_STATE_EMITTER_MASTER_UP:
        InteractiveSoundCitySystem_UpdateState_EmitterMasterUp(sys);
        break;
    case INTERACTIVE_SOUND_CITY_STATE_EMITTER_MASTER_DOWN:
        InteractiveSoundCitySystem_UpdateState_EmitterMasterDown(sys);
        break;
    }
}

static void InteractiveSoundCitySystem_UpdateState_EmitterOnly(InteractiveSoundCitySystem *sys) {
    if (InteractiveSoundCitySystem_UpdateEmitter(sys)) {
        InteractiveSoundCitySystem_CommitVolume(sys);
    }
}

static void InteractiveSoundCitySystem_UpdateState_EmitterMasterUp(InteractiveSoundCitySystem *sys) {
    BOOL masterChanged = InteractiveSoundCitySystem_RaiseVolume(sys);
    BOOL emitterChanged = InteractiveSoundCitySystem_UpdateEmitter(sys);

    if (masterChanged || emitterChanged) {
        InteractiveSoundCitySystem_CommitVolume(sys);
    }
    if (InteractiveSoundCitySystem_GetMasterVolume(sys) >= SND_VOLUME_MAX) {
        InteractiveSoundCitySystem_SetState(sys, INTERACTIVE_SOUND_CITY_STATE_EMITTER_ONLY);
    }
}

static void InteractiveSoundCitySystem_UpdateState_EmitterMasterDown(InteractiveSoundCitySystem *sys) {
    BOOL masterChanged = InteractiveSoundCitySystem_LowerVolume(sys);
    BOOL emitterChanged = InteractiveSoundCitySystem_UpdateEmitter(sys);

    if (masterChanged || emitterChanged) {
        InteractiveSoundCitySystem_CommitVolume(sys);
    }
    if (InteractiveSoundCitySystem_GetMasterVolume(sys) <= 0) {
        InteractiveSoundCitySystem_SetState(sys, INTERACTIVE_SOUND_CITY_STATE_EMITTER_ONLY);
    }
}

static InteractiveSoundCityUnit *InteractiveSoundCitySystem_GetNowUnit(InteractiveSoundCitySystem *sys) {
    return sys->units[InteractiveSoundCitySystem_GetNowUnitIndex(sys)];
}

static u8 InteractiveSoundCitySystem_GetNowUnitIndex(InteractiveSoundCitySystem *sys) {
    return sys->nowUnitIndex;
}

static BOOL InteractiveSoundCitySystem_IsUnitBound(InteractiveSoundCitySystem *sys) {
    if (InteractiveSoundCitySystem_GetNowUnitIndex(sys) == INTERACTIVE_SOUND_CITY_UNIT_NONE) {
        return FALSE;
    }
    return TRUE;
}

static BOOL InteractiveSoundCitySystem_IsZoneRegist(InteractiveSoundCitySystem *sys, u16 zoneId) {
    if (InteractiveSoundCitySystem_FindUnitByZone(sys, zoneId) == INTERACTIVE_SOUND_CITY_UNIT_NONE) {
        return FALSE;
    }
    return TRUE;
}

static BOOL InteractiveSoundCitySystem_SetUnitByZone(InteractiveSoundCitySystem *sys, u16 zoneId) {
    u8 nowIndex = InteractiveSoundCitySystem_GetNowUnitIndex(sys);
    u8 index = InteractiveSoundCitySystem_FindUnitByZone(sys, zoneId);

    if (nowIndex == index) {
        return FALSE;
    }
    sys->nowUnitIndex = index;
    return TRUE;
}

static u8 InteractiveSoundCitySystem_FindUnitByZone(InteractiveSoundCitySystem *sys, u16 zoneId) {
    int i;
    int count = sys->unitCount;

    for (i = 0; i < count; i++) {
        if (zoneId == InteractiveSoundCityUnit_GetZoneID(sys->units[i])) {
            return i;
        }
    }
    return INTERACTIVE_SOUND_CITY_UNIT_NONE;
}

static int InteractiveSoundCitySystem_GetMasterVolume(InteractiveSoundCitySystem *sys) {
    return sys->masterVolume;
}

static BOOL InteractiveSoundCitySystem_RaiseVolume(InteractiveSoundCitySystem *sys) {
    int volume = InteractiveSoundCitySystem_GetMasterVolume(sys) + INTERACTIVE_SOUND_CITY_FADE_STEP;

    if (volume >= SND_VOLUME_MAX) {
        volume = SND_VOLUME_MAX;
    }
    if (volume == InteractiveSoundCitySystem_GetMasterVolume(sys)) {
        return FALSE;
    }
    InteractiveSoundCitySystem_SetMasterVolume(sys, volume);
    return TRUE;
}

static BOOL InteractiveSoundCitySystem_LowerVolume(InteractiveSoundCitySystem *sys) {
    int volume = InteractiveSoundCitySystem_GetMasterVolume(sys) - INTERACTIVE_SOUND_CITY_FADE_STEP;

    if (volume <= 0) {
        volume = 0;
    }
    if (volume == InteractiveSoundCitySystem_GetMasterVolume(sys)) {
        return FALSE;
    }
    InteractiveSoundCitySystem_SetMasterVolume(sys, volume);
    return TRUE;
}

static void InteractiveSoundCitySystem_SetMasterVolume(InteractiveSoundCitySystem *sys, int volume) {
    sys->masterVolume = volume;
}

static int InteractiveSoundCitySystem_GetNowEmitterVolume(InteractiveSoundCitySystem *sys) {
    return sys->emitterVolume;
}

static BOOL InteractiveSoundCitySystem_UpdateEmitter(InteractiveSoundCitySystem *sys) {
    int volume;

    if (InteractiveSoundCitySystem_IsUnitBound(sys) == FALSE) {
        return FALSE;
    }
    volume = InteractiveSoundCitySystem_CalculationEmitterVolume(sys);
    if (volume == InteractiveSoundCitySystem_GetNowEmitterVolume(sys)) {
        return FALSE;
    }
    InteractiveSoundCitySystem_SetNowEmitterVolume(sys, volume);
    return TRUE;
}

static u8 InteractiveSoundCitySystem_CalculationEmitterVolume(InteractiveSoundCitySystem *sys) {
    InteractiveSoundCityUnit *unit = InteractiveSoundCitySystem_GetNowUnit(sys);
    return InteractiveSoundCityUnit_CalculationEmitterVolume(unit, PlayerState_GetWPosition(sys->player));
}

static void InteractiveSoundCitySystem_SetNowEmitterVolume(InteractiveSoundCitySystem *sys, int volume) {
    sys->emitterVolume = volume;
}

static void InteractiveSoundCitySystem_CommitVolume(InteractiveSoundCitySystem *sys) {
    GFL_SoundBGMSetVolume(INTERACTIVE_SOUND_CITY_TRACK_MASK, InteractiveSoundCitySystem_CalculationVolume(sys));
}

static int InteractiveSoundCitySystem_CalculationVolume(InteractiveSoundCitySystem *sys) {
    return InteractiveSoundCitySystem_GetNowEmitterVolume(sys) * InteractiveSoundCitySystem_GetMasterVolume(sys) /
           SND_VOLUME_MAX;
}
