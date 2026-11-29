// The ROM names this file iss_dungeon_sys.c.
#include "types.h"
#include "constants/arc.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "nnsys/snd.h"
#include "system/game/game_data.h"
#include "system/sound/interactive_sound/interactive_sound_dungeon_system.h"
#include "system/sound/sound_system.h"
#include "system/zone/zone_season.h"

// The interactive sound system's dungeons. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

// The tracks whose pitch a dungeon changes: all but tracks 8 and 9
#define INTERACTIVE_SOUND_DUNGEON_PITCH_TRACKS 0xfcff

// A dungeon zone's BGM settings for each season, from the dungeon archive
typedef struct {
    u16 zoneId;
    u16 padding;
    // In 64ths of a semitone
    s16 pitch[SEASON_COUNT];
    // 256 is normal
    u16 tempo[SEASON_COUNT];
    // Zero in every entry, and never read
    s16 pan[SEASON_COUNT];
} InteractiveSoundDungeonData;

typedef struct {
    u8 count;
    InteractiveSoundDungeonData *data;
} InteractiveSoundDungeonList;

struct InteractiveSoundDungeonSystem {
    HeapID heapId;
    PlayerState *playerState;
    GameData *gameData;
    BOOL enabled;
    u16 zoneId;
    // The zone to change to on the next update
    u16 nextZoneId;
    InteractiveSoundDungeonList *list;
    // The current zone's settings, or NULL if it is not a dungeon
    InteractiveSoundDungeonData *current;
    // Neutral settings that Reset sets and nothing reads
    InteractiveSoundDungeonData defaultData;
};

static void InteractiveSoundDungeon_SetSeason(InteractiveSoundDungeonData *data, u8 season);
static InteractiveSoundDungeonList *InteractiveSoundDungeonSystem_LoadArcData(HeapID heapId);
static void InteractiveSoundDungeonList_Free(InteractiveSoundDungeonList *list);
static InteractiveSoundDungeonData *InteractiveSoundDungeonList_FindByZone(const InteractiveSoundDungeonList *list,
                                                                           u16 zoneId);
static void InteractiveSoundDungeonSystem_Reset(InteractiveSoundDungeonSystem *sys);
static void InteractiveSoundDungeonSystem_EnableCore(InteractiveSoundDungeonSystem *sys);
static void InteractiveSoundDungeonSystem_DisableCore(InteractiveSoundDungeonSystem *sys);
static void InteractiveSoundDungeonSystem_ChangeZone(InteractiveSoundDungeonSystem *sys, u16 zoneId);

static void InteractiveSoundDungeon_SetSeason(InteractiveSoundDungeonData *data, u8 season) {
    GFL_SoundBGMSetParams(SND_CHANNEL_MASK_ALL, data->tempo[season], -1, 0);
    NNS_SndPlayerSetTrackPitch(GFL_SoundBGMGetHandle(), INTERACTIVE_SOUND_DUNGEON_PITCH_TRACKS, data->pitch[season]);
}

static InteractiveSoundDungeonList *InteractiveSoundDungeonSystem_LoadArcData(HeapID heapId) {
    int i;
    InteractiveSoundDungeonList *list =
        GFL_HeapAllocate(heapId, sizeof(InteractiveSoundDungeonList), FALSE, "iss_dungeon_sys.c", 120);

    list->count = GFL_ArcSystemGetDataMax(ARCID_ISS_DUNGEON);
    list->data =
        GFL_HeapAllocate(heapId, sizeof(InteractiveSoundDungeonData) * list->count, FALSE, "iss_dungeon_sys.c", 122);
    for (i = 0; i < list->count; i++) {
        GFL_ArcSystemReadRange(&list->data[i], ARCID_ISS_DUNGEON, i, 0, sizeof(InteractiveSoundDungeonData));
    }
    return list;
}

static void InteractiveSoundDungeonList_Free(InteractiveSoundDungeonList *list) {
    GFL_HeapFree(list->data);
    GFL_HeapFree(list);
}

static InteractiveSoundDungeonData *InteractiveSoundDungeonList_FindByZone(const InteractiveSoundDungeonList *list,
                                                                           u16 zoneId) {
    int i;

    for (i = 0; i < list->count; i++) {
        if (list->data[i].zoneId == zoneId) {
            return &list->data[i];
        }
    }
    return NULL;
}

InteractiveSoundDungeonSystem *InteractiveSoundDungeonSystem_Create(GameData *gameData, PlayerState *playerState,
                                                                    HeapID heapId) {
    InteractiveSoundDungeonSystem *sys =
        GFL_HeapAllocate(heapId, sizeof(InteractiveSoundDungeonSystem), FALSE, "iss_dungeon_sys.c", 266);

    sys->heapId = heapId;
    sys->gameData = gameData;
    sys->playerState = playerState;
    sys->enabled = FALSE;
    sys->zoneId = 0xffff;
    sys->nextZoneId = 0xffff;
    sys->list = InteractiveSoundDungeonSystem_LoadArcData(heapId);
    sys->current = NULL;
    InteractiveSoundDungeonSystem_Reset(sys);
    return sys;
}

void InteractiveSoundDungeonSystem_Free(InteractiveSoundDungeonSystem *sys) {
    InteractiveSoundDungeonSystem_Disable(sys);
    InteractiveSoundDungeonList_Free(sys->list);
    GFL_HeapFree(sys);
}

void InteractiveSoundDungeonSystem_Update(InteractiveSoundDungeonSystem *sys) {
    if (sys->enabled && sys->zoneId != sys->nextZoneId) {
        sys->zoneId = sys->nextZoneId;
        InteractiveSoundDungeonSystem_ChangeZone(sys, sys->zoneId);
    }
}

void InteractiveSoundDungeonSystem_RequestChangeZone(InteractiveSoundDungeonSystem *sys, u16 zoneId) {
    sys->nextZoneId = zoneId;
}

void InteractiveSoundDungeonSystem_Enable(InteractiveSoundDungeonSystem *sys) {
    InteractiveSoundDungeonSystem_EnableCore(sys);
}

void InteractiveSoundDungeonSystem_Disable(InteractiveSoundDungeonSystem *sys) {
    InteractiveSoundDungeonSystem_DisableCore(sys);
}

BOOL InteractiveSoundDungeonSystem_IsEnabled(InteractiveSoundDungeonSystem *sys) {
    return sys->enabled;
}

BOOL InteractiveSoundDungeonSystem_IsZoneRegist(InteractiveSoundDungeonSystem *sys, u16 zoneId) {
    if (sys->list == NULL) {
        return FALSE;
    }
    if (InteractiveSoundDungeonList_FindByZone(sys->list, zoneId) != NULL) {
        return TRUE;
    }
    return FALSE;
}

static void InteractiveSoundDungeonSystem_Reset(InteractiveSoundDungeonSystem *sys) {
    int i;

    sys->defaultData.zoneId = 0xffff;
    for (i = 0; i < SEASON_COUNT; i++) {
        sys->defaultData.pitch[i] = 0;
        sys->defaultData.tempo[i] = 256;
        sys->defaultData.pan[i] = 0;
    }
}

static void InteractiveSoundDungeonSystem_EnableCore(InteractiveSoundDungeonSystem *sys) {
    if (!sys->enabled) {
        sys->enabled = TRUE;
        InteractiveSoundDungeonSystem_ChangeZone(sys, sys->zoneId);
    }
}

static void InteractiveSoundDungeonSystem_DisableCore(InteractiveSoundDungeonSystem *sys) {
    if (sys->enabled) {
        sys->enabled = FALSE;
    }
}

static void InteractiveSoundDungeonSystem_ChangeZone(InteractiveSoundDungeonSystem *sys, u16 zoneId) {
    sys->current = InteractiveSoundDungeonList_FindByZone(sys->list, zoneId);
    if (sys->current != NULL) {
        InteractiveSoundDungeon_SetSeason(sys->current, GameData_GetSeason(sys->gameData));
    }
}
