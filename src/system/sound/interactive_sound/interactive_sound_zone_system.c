// The ROM names this file iss_zone_sys.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "system/sound/interactive_sound/interactive_sound_zone_system.h"
#include "system/sound/sound_system.h"

// The interactive sound system's zone fades. Names and layouts from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except InteractiveSoundZoneSystem_Free,
// InteractiveSoundZoneSystem_Disable and InteractiveSoundZoneSystem_DisableCore

#define INTERACTIVE_SOUND_ZONE_NONE 0xff

// The tracks that a zone fades in and out when the player enters it, read from ARCID_ISS_ZONE
typedef struct {
    u16 zoneId;
    u16 trackMaskIn;
    u16 trackMaskOut;
    u16 fadeTime;
} InteractiveSoundZoneConfig;

struct InteractiveSoundZoneSystem {
    BOOL isEnabled;
    u8 zoneCount;
    InteractiveSoundZoneConfig *zones;
    // The index in zones of the zone the player is in
    u8 lastZoneDesc;
    // The tracks that fade in and out
    u16 trackMaskIn;
    u16 trackMaskOut;
    // The fade's length and the frames it has run, in frames
    u16 fadeTime;
    u16 counter;
};

static void InteractiveSoundZoneSystem_LoadArcData(InteractiveSoundZoneSystem *sys, HeapID heapId);
static void InteractiveSoundZoneSystem_EnableCore(InteractiveSoundZoneSystem *sys, u16 zoneId);
static void InteractiveSoundZoneSystem_DisableCore(InteractiveSoundZoneSystem *sys);
static void InteractiveSoundZoneSystem_ChangeZoneCore(InteractiveSoundZoneSystem *sys, u16 zoneId);
static u8 InteractiveSoundZoneSystem_FindZoneDesc(const InteractiveSoundZoneSystem *sys, u16 zoneId);
static void InteractiveSoundZoneSystem_UpdateCore(InteractiveSoundZoneSystem *sys);

InteractiveSoundZoneSystem *InteractiveSoundZoneSystem_Create(HeapID heapId) {
    InteractiveSoundZoneSystem *sys =
        GFL_HeapAllocate(heapId, sizeof(InteractiveSoundZoneSystem), FALSE, "iss_zone_sys.c", 85);

    sys->isEnabled = FALSE;
    sys->zoneCount = 0;
    sys->zones = NULL;
    sys->lastZoneDesc = INTERACTIVE_SOUND_ZONE_NONE;
    sys->trackMaskIn = 0;
    sys->trackMaskOut = 0;
    sys->fadeTime = 0;
    sys->counter = 0;
    InteractiveSoundZoneSystem_LoadArcData(sys, heapId);
    return sys;
}

void InteractiveSoundZoneSystem_Free(InteractiveSoundZoneSystem *sys) {
    if (sys->zones != NULL) {
        GFL_HeapFree(sys->zones);
    }
    GFL_HeapFree(sys);
}

void InteractiveSoundZoneSystem_Update(InteractiveSoundZoneSystem *sys) {
    if (sys->isEnabled) {
        InteractiveSoundZoneSystem_UpdateCore(sys);
    }
}

void InteractiveSoundZoneSystem_ChangeZone(InteractiveSoundZoneSystem *sys, u16 zoneId) {
    if (sys->isEnabled) {
        InteractiveSoundZoneSystem_ChangeZoneCore(sys, zoneId);
    }
}

void InteractiveSoundZoneSystem_Enable(InteractiveSoundZoneSystem *sys, u16 zoneId) {
    InteractiveSoundZoneSystem_EnableCore(sys, zoneId);
}

void InteractiveSoundZoneSystem_Disable(InteractiveSoundZoneSystem *sys) {
    InteractiveSoundZoneSystem_DisableCore(sys);
}

static void InteractiveSoundZoneSystem_LoadArcData(InteractiveSoundZoneSystem *sys, HeapID heapId) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_ISS_ZONE, HEAPID_TAIL(heapId));
    int count = GFL_ArcToolGetDataMax(handle);
    int i;

    sys->zoneCount = count;
    sys->zones = GFL_HeapAllocate(heapId, count * sizeof(InteractiveSoundZoneConfig), FALSE, "iss_zone_sys.c", 210);
    for (i = 0; i < count; i++) {
        GFL_ArcToolReadRange(handle, i, 0, sizeof(InteractiveSoundZoneConfig), &sys->zones[i]);
    }
    GFL_ArcToolFree(handle);
}

static void InteractiveSoundZoneSystem_EnableCore(InteractiveSoundZoneSystem *sys, u16 zoneId) {
    u8 index;

    if (sys->isEnabled) {
        return;
    }
    index = InteractiveSoundZoneSystem_FindZoneDesc(sys, zoneId);
    if (index == INTERACTIVE_SOUND_ZONE_NONE) {
        return;
    }
    sys->lastZoneDesc = index;
    sys->isEnabled = TRUE;
    sys->trackMaskIn = sys->zones[index].trackMaskIn;
    sys->trackMaskOut = sys->zones[index].trackMaskOut;
    sys->fadeTime = 1;
    sys->counter = 0;
}

static void InteractiveSoundZoneSystem_DisableCore(InteractiveSoundZoneSystem *sys) {
    if (sys->isEnabled) {
        sys->isEnabled = FALSE;
    }
}

static void InteractiveSoundZoneSystem_ChangeZoneCore(InteractiveSoundZoneSystem *sys, u16 zoneId) {
    u8 lastIndex = sys->lastZoneDesc;
    u8 index = InteractiveSoundZoneSystem_FindZoneDesc(sys, zoneId);
    InteractiveSoundZoneConfig *zones = sys->zones;

    if (index != INTERACTIVE_SOUND_ZONE_NONE) {
        // Fade in the tracks that the last zone faded out and this one fades in, and the other way around
        sys->trackMaskIn = zones[lastIndex].trackMaskOut & zones[index].trackMaskIn;
        sys->trackMaskOut = zones[lastIndex].trackMaskIn & zones[index].trackMaskOut;
        sys->fadeTime = zones[index].fadeTime;
        sys->counter = 0;
        sys->lastZoneDesc = index;
    }
}

static u8 InteractiveSoundZoneSystem_FindZoneDesc(const InteractiveSoundZoneSystem *sys, u16 zoneId) {
    u8 i;

    for (i = 0; i < sys->zoneCount; i++) {
        if (zoneId == sys->zones[i].zoneId) {
            return i;
        }
    }
    return INTERACTIVE_SOUND_ZONE_NONE;
}

static void InteractiveSoundZoneSystem_UpdateCore(InteractiveSoundZoneSystem *sys) {
    if (sys->fadeTime > sys->counter) {
        sys->counter++;
        if (sys->trackMaskIn != 0) {
            GFL_SoundBGMSetVolume(sys->trackMaskIn, SND_VOLUME_MAX * ((f32)sys->counter / sys->fadeTime));
        }
        if (sys->trackMaskOut != 0) {
            GFL_SoundBGMSetVolume(sys->trackMaskOut, SND_VOLUME_MAX * (1.0f - (f32)sys->counter / sys->fadeTime));
        }
    }
}
