// The ROM names this file iss_road_sys.c.
#include "types.h"
#include "field/player/player_state.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/sound/interactive_sound/interactive_sound_road_system.h"
#include "system/sound/sound_system.h"

// The interactive sound system's routes. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except
// InteractiveSoundRoadSystem_Free, InteractiveSoundRoadSystem_Disable and InteractiveSoundRoadSystem_DisableCore

// The BGM's tracks that the route sets the volume of
#define INTERACTIVE_SOUND_ROAD_TRACK_MASK ((1 << 8) | (1 << 9))
// The volume's change per frame
#define INTERACTIVE_SOUND_ROAD_FADE_STEP 8

struct InteractiveSoundRoadSystem {
    BOOL enabled;
    int volume;
    PlayerState *player;
    // The player's position on the last update
    VecFx32 lastPos;
};

static void InteractiveSoundRoadSystem_EnableCore(InteractiveSoundRoadSystem *sys);
static void InteractiveSoundRoadSystem_DisableCore(InteractiveSoundRoadSystem *sys);
static void InteractiveSoundRoadSystem_UpdateCore(InteractiveSoundRoadSystem *sys);
static BOOL InteractiveSoundRoadSystem_SyncPlayerPositionIsChange(InteractiveSoundRoadSystem *sys);
static void InteractiveSoundRoadSystem_RaiseVolume(InteractiveSoundRoadSystem *sys);
static void InteractiveSoundRoadSystem_LowerVolume(InteractiveSoundRoadSystem *sys);
static void InteractiveSoundRoadSystem_CommitVolume(InteractiveSoundRoadSystem *sys);

InteractiveSoundRoadSystem *InteractiveSoundRoadSystem_Create(PlayerState *player, HeapID heapId) {
    InteractiveSoundRoadSystem *sys =
        GFL_HeapAllocate(heapId, sizeof(InteractiveSoundRoadSystem), FALSE, "iss_road_sys.c", 75);

    sys->enabled = FALSE;
    sys->volume = 0;
    sys->player = player;
    sys->lastPos = *PlayerState_GetWPosition(player);
    return sys;
}

void InteractiveSoundRoadSystem_Free(InteractiveSoundRoadSystem *sys) {
    GFL_HeapFree(sys);
}

void InteractiveSoundRoadSystem_Update(InteractiveSoundRoadSystem *sys) {
    InteractiveSoundRoadSystem_UpdateCore(sys);
}

void InteractiveSoundRoadSystem_Enable(InteractiveSoundRoadSystem *sys) {
    InteractiveSoundRoadSystem_EnableCore(sys);
}

void InteractiveSoundRoadSystem_Disable(InteractiveSoundRoadSystem *sys) {
    InteractiveSoundRoadSystem_DisableCore(sys);
}

static void InteractiveSoundRoadSystem_EnableCore(InteractiveSoundRoadSystem *sys) {
    if (sys->enabled == FALSE) {
        sys->enabled = TRUE;
        sys->volume = 0;
        InteractiveSoundRoadSystem_CommitVolume(sys);
    }
}

static void InteractiveSoundRoadSystem_DisableCore(InteractiveSoundRoadSystem *sys) {
    if (sys->enabled) {
        sys->enabled = FALSE;
    }
}

static void InteractiveSoundRoadSystem_UpdateCore(InteractiveSoundRoadSystem *sys) {
    if (sys->enabled == FALSE) {
        return;
    }
    if (InteractiveSoundRoadSystem_SyncPlayerPositionIsChange(sys)) {
        InteractiveSoundRoadSystem_RaiseVolume(sys);
    } else {
        InteractiveSoundRoadSystem_LowerVolume(sys);
    }
}

// Whether the player moved since the last update
static BOOL InteractiveSoundRoadSystem_SyncPlayerPositionIsChange(InteractiveSoundRoadSystem *sys) {
    VecFx32 *pos = PlayerState_GetWPosition(sys->player);
    BOOL changed;

    if (pos->x == sys->lastPos.x && pos->y == sys->lastPos.y && pos->z == sys->lastPos.z) {
        changed = FALSE;
    } else {
        changed = TRUE;
    }
    sys->lastPos = *pos;
    return changed;
}

static void InteractiveSoundRoadSystem_RaiseVolume(InteractiveSoundRoadSystem *sys) {
    if (sys->volume < SND_VOLUME_MAX) {
        int volume = sys->volume + INTERACTIVE_SOUND_ROAD_FADE_STEP;
        if (volume > SND_VOLUME_MAX) {
            volume = SND_VOLUME_MAX;
        }
        sys->volume = volume;
        InteractiveSoundRoadSystem_CommitVolume(sys);
    }
}

static void InteractiveSoundRoadSystem_LowerVolume(InteractiveSoundRoadSystem *sys) {
    if (sys->volume > 0) {
        int volume = sys->volume - INTERACTIVE_SOUND_ROAD_FADE_STEP;
        if (volume < 0) {
            volume = 0;
        }
        sys->volume = volume;
        InteractiveSoundRoadSystem_CommitVolume(sys);
    }
}

static void InteractiveSoundRoadSystem_CommitVolume(InteractiveSoundRoadSystem *sys) {
    GFL_SoundBGMSetVolume(INTERACTIVE_SOUND_ROAD_TRACK_MASK, sys->volume);
}
