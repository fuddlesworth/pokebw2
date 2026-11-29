// The ROM names this file iss_sys.c.
#include "types.h"
#include "field/player/player_state.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"
#include "system/sound/interactive_sound/interactive_sound_3d_sound_system.h"
#include "system/sound/interactive_sound/interactive_sound_city_system.h"
#include "system/sound/interactive_sound/interactive_sound_dungeon_system.h"
#include "system/sound/interactive_sound/interactive_sound_road_system.h"
#include "system/sound/interactive_sound/interactive_sound_switch_system.h"
#include "system/sound/interactive_sound/interactive_sound_system.h"
#include "system/sound/interactive_sound/interactive_sound_zone_system.h"
#include "system/sound/sound_system.h"

// The interactive sound system. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except
// InteractiveSound_ChangeRoadSystemZone

struct ISS {
    HeapID heapId;
    GameData *gameData;
    // The BGM that the subsystems were last switched for
    u32 bgm;
    u32 frame;
    ISSCitySys *citySystem;
    ISSRoadSys *roadSystem;
    ISSDungeonSys *dungeonSys;
    ISSZoneSys *zoneSystem;
    ISSSwitchSys *switchSys;
    ISS3DSoundSys *soundSystem3D;
};

// What enables and disables a subsystem
typedef struct {
    u8 subsystem;
    void (*enable)(ISS *iss);
    void (*disable)(ISS *iss);
} InteractiveSoundSubsystemFuncs;

static void InteractiveSound_Reset(ISS *iss);
static void InteractiveSound_LoadGameData(ISS *iss, GameData *gameData, HeapID heapId);
static void InteractiveSound_FreeSubsystems(ISS *iss);
static void InteractiveSound_InitRoadSystem(ISS *iss);
static void InteractiveSound_InitCitySystem(ISS *iss);
static void InteractiveSound_InitDungeonSystem(ISS *iss);
static void InteractiveSound_InitZoneSystem(ISS *iss);
static void InteractiveSound_InitSwitchSystem(ISS *iss);
static void InteractiveSound_Init3DSoundSystem(ISS *iss);
static void InteractiveSound_FreeRoadSystem(ISS *iss);
static void InteractiveSound_FreeCitySystem(ISS *iss);
static void InteractiveSound_FreeDungeonSystem(ISS *iss);
static void InteractiveSound_FreeZoneSystem(ISS *iss);
static void InteractiveSound_FreeSwitchSystem(ISS *iss);
static void InteractiveSound_Free3DSoundSystem(ISS *iss);
static void InteractiveSound_UpdateRoadSystem(ISS *iss);
static void InteractiveSound_UpdateCitySystem(ISS *iss);
static void InteractiveSound_UpdateDungeonSystem(ISS *iss);
static void InteractiveSound_UpdateZoneSystem(ISS *iss);
static void InteractiveSound_UpdateSwitchSystem(ISS *iss);
static void InteractiveSound_Update3DSoundSystem(ISS *iss);
static void InteractiveSound_EnableRoadSystem(ISS *iss);
static void InteractiveSound_EnableCitySystem(ISS *iss);
static void InteractiveSound_EnableDungeonSystem(ISS *iss);
static void InteractiveSound_EnableZoneSystem(ISS *iss);
static void InteractiveSound_EnableSwitchSystem(ISS *iss);
static void InteractiveSound_Enable3DSoundSystem(ISS *iss);
static void InteractiveSound_DisableRoadSystem(ISS *iss);
static void InteractiveSound_DisableCitySystem(ISS *iss);
static void InteractiveSound_DisableDungeonSystem(ISS *iss);
static void InteractiveSound_DisableZoneSystem(ISS *iss);
static void InteractiveSound_DisableSwitchSystem(ISS *iss);
static void InteractiveSound_Disable3DSoundSystem(ISS *iss);
static void InteractiveSound_ChangeRoadSystemZone(ISS *iss, u16 zoneId);
static void InteractiveSound_ChangeCitySystemZone(ISS *iss, u16 zoneId);
static void InteractiveSound_ChangeDungeonSystemZone(ISS *iss, u16 zoneId);
static void InteractiveSound_ChangeZoneSystemZone(ISS *iss, u16 zoneId);
static void InteractiveSound_ChangeSwitchSystemZone(ISS *iss, u16 zoneId);
static void InteractiveSound_Change3DSoundSystemZone(ISS *iss, u16 zoneId);
static PlayerState *InteractiveSound_GetPlayerState(ISS *iss);
static u16 InteractiveSound_GetZoneID(ISS *iss);
static u32 InteractiveSound_GetBGMID(void);
static u8 InteractiveSound_DecideUsedSubsystem(ISS *iss);
static BOOL InteractiveSound_CheckBGMDesync(ISS *iss);
static void InteractiveSound_SwitchSubsystem(ISS *iss);

// By subsystem: a BGM's subsystem is enabled and all the others disabled
static const InteractiveSoundSubsystemFuncs INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[INTERACTIVE_SOUND_SUBSYSTEM_COUNT] = {
    { INTERACTIVE_SOUND_SUBSYSTEM_NONE, NULL, NULL },
    { INTERACTIVE_SOUND_SUBSYSTEM_UNUSED_1, NULL, NULL },
    { INTERACTIVE_SOUND_SUBSYSTEM_ROAD, InteractiveSound_EnableRoadSystem, InteractiveSound_DisableRoadSystem },
    { INTERACTIVE_SOUND_SUBSYSTEM_CITY, InteractiveSound_EnableCitySystem, InteractiveSound_DisableCitySystem },
    { INTERACTIVE_SOUND_SUBSYSTEM_3D_SOUND, InteractiveSound_Enable3DSoundSystem,
      InteractiveSound_Disable3DSoundSystem },
    { INTERACTIVE_SOUND_SUBSYSTEM_DUNGEON, InteractiveSound_EnableDungeonSystem,
      InteractiveSound_DisableDungeonSystem },
    { INTERACTIVE_SOUND_SUBSYSTEM_UNUSED_6, NULL, NULL },
    { INTERACTIVE_SOUND_SUBSYSTEM_SWITCH, InteractiveSound_EnableSwitchSystem, InteractiveSound_DisableSwitchSystem },
    { INTERACTIVE_SOUND_SUBSYSTEM_ZONE, InteractiveSound_EnableZoneSystem, InteractiveSound_DisableZoneSystem },
};

ISS *InteractiveSound_Create(GameData *gameData, HeapID heapId) {
    ISS *iss = GFL_HeapAllocate(heapId, sizeof(ISS), FALSE, "iss_sys.c", 164);

    InteractiveSound_Reset(iss);
    InteractiveSound_LoadGameData(iss, gameData, heapId);
    return iss;
}

void InteractiveSound_Free(ISS *iss) {
    InteractiveSound_FreeSubsystems(iss);
    GFL_HeapFree(iss);
}

void InteractiveSound_Update(ISS *iss) {
    if (InteractiveSound_CheckBGMDesync(iss) == TRUE) {
        InteractiveSound_SwitchSubsystem(iss);
        iss->bgm = InteractiveSound_GetBGMID();
    }
    InteractiveSound_UpdateRoadSystem(iss);
    InteractiveSound_UpdateCitySystem(iss);
    InteractiveSound_UpdateDungeonSystem(iss);
    InteractiveSound_UpdateZoneSystem(iss);
    InteractiveSound_UpdateSwitchSystem(iss);
    InteractiveSound_Update3DSoundSystem(iss);
    iss->frame++;
}

void ISS_ChangeZone(ISS *iss, u16 zoneId) {
    InteractiveSound_ChangeRoadSystemZone(iss, zoneId);
    InteractiveSound_ChangeCitySystemZone(iss, zoneId);
    InteractiveSound_ChangeDungeonSystemZone(iss, zoneId);
    InteractiveSound_ChangeZoneSystemZone(iss, zoneId);
    InteractiveSound_ChangeSwitchSystemZone(iss, zoneId);
    InteractiveSound_Change3DSoundSystemZone(iss, zoneId);
}

ISSSwitchSys *ISS_GetSwitchSys(ISS *iss) {
    return iss->switchSys;
}

ISS3DSoundSys *ISS_Get3DSoundSys(ISS *iss) {
    return iss->soundSystem3D;
}

ISSDungeonSys *ISS_GetDungeonSys(ISS *iss) {
    return iss->dungeonSys;
}

static void InteractiveSound_Reset(ISS *iss) {
    iss->heapId = 0;
    iss->gameData = NULL;
    iss->bgm = 0;
    iss->frame = 0;
    iss->citySystem = NULL;
    iss->roadSystem = NULL;
    iss->dungeonSys = NULL;
    iss->zoneSystem = NULL;
    iss->switchSys = NULL;
    iss->soundSystem3D = NULL;
}

static void InteractiveSound_LoadGameData(ISS *iss, GameData *gameData, HeapID heapId) {
    iss->gameData = gameData;
    iss->bgm = -1;
    iss->heapId = heapId;
    iss->frame = 0;
    InteractiveSound_InitRoadSystem(iss);
    InteractiveSound_InitCitySystem(iss);
    InteractiveSound_InitDungeonSystem(iss);
    InteractiveSound_InitZoneSystem(iss);
    InteractiveSound_InitSwitchSystem(iss);
    InteractiveSound_Init3DSoundSystem(iss);
}

static void InteractiveSound_FreeSubsystems(ISS *iss) {
    InteractiveSound_FreeRoadSystem(iss);
    InteractiveSound_FreeCitySystem(iss);
    InteractiveSound_FreeDungeonSystem(iss);
    InteractiveSound_FreeZoneSystem(iss);
    InteractiveSound_FreeSwitchSystem(iss);
    InteractiveSound_Free3DSoundSystem(iss);
}

static void InteractiveSound_InitRoadSystem(ISS *iss) {
    iss->roadSystem = InteractiveSoundRoadSystem_Create(InteractiveSound_GetPlayerState(iss), iss->heapId);
}

static void InteractiveSound_InitCitySystem(ISS *iss) {
    iss->citySystem = InteractiveSoundCitySystem_Create(InteractiveSound_GetPlayerState(iss), iss->heapId);
}

static void InteractiveSound_InitDungeonSystem(ISS *iss) {
    iss->dungeonSys =
        InteractiveSoundDungeonSystem_Create(iss->gameData, InteractiveSound_GetPlayerState(iss), iss->heapId);
}

static void InteractiveSound_InitZoneSystem(ISS *iss) {
    iss->zoneSystem = InteractiveSoundZoneSystem_Create(iss->heapId);
}

static void InteractiveSound_InitSwitchSystem(ISS *iss) {
    iss->switchSys = InteractiveSoundSwitchSystem_Create(iss->heapId);
}

static void InteractiveSound_Init3DSoundSystem(ISS *iss) {
    iss->soundSystem3D = InteractiveSound3DSoundSystem_Create(iss->heapId);
}

static void InteractiveSound_FreeRoadSystem(ISS *iss) {
    InteractiveSoundRoadSystem_Free(iss->roadSystem);
    iss->roadSystem = NULL;
}

static void InteractiveSound_FreeCitySystem(ISS *iss) {
    InteractiveSoundCitySystem_Free(iss->citySystem);
    iss->citySystem = NULL;
}

static void InteractiveSound_FreeDungeonSystem(ISS *iss) {
    InteractiveSoundDungeonSystem_Free(iss->dungeonSys);
    iss->dungeonSys = NULL;
}

static void InteractiveSound_FreeZoneSystem(ISS *iss) {
    InteractiveSoundZoneSystem_Free(iss->zoneSystem);
    iss->zoneSystem = NULL;
}

static void InteractiveSound_FreeSwitchSystem(ISS *iss) {
    InteractiveSoundSwitchSystem_Free(iss->switchSys);
    iss->switchSys = NULL;
}

static void InteractiveSound_Free3DSoundSystem(ISS *iss) {
    InteractiveSound3DSoundSystem_Free(iss->soundSystem3D);
    iss->soundSystem3D = NULL;
}

// The road, city and 3D sound subsystems update every other frame
static void InteractiveSound_UpdateRoadSystem(ISS *iss) {
    if (iss->frame % 2 == 0) {
        InteractiveSoundRoadSystem_Update(iss->roadSystem);
    }
}

static void InteractiveSound_UpdateCitySystem(ISS *iss) {
    if (iss->frame % 2 == 0) {
        InteractiveSoundCitySystem_Update(iss->citySystem);
    }
}

static void InteractiveSound_UpdateDungeonSystem(ISS *iss) {
    InteractiveSoundDungeonSystem_Update(iss->dungeonSys);
}

static void InteractiveSound_UpdateZoneSystem(ISS *iss) {
    InteractiveSoundZoneSystem_Update(iss->zoneSystem);
}

static void InteractiveSound_UpdateSwitchSystem(ISS *iss) {
    InteractiveSoundSwitchSystem_Update(iss->switchSys);
}

static void InteractiveSound_Update3DSoundSystem(ISS *iss) {
    if (iss->frame % 2 == 0) {
        InteractiveSound3DSoundSystem_Update(iss->soundSystem3D);
    }
}

static void InteractiveSound_EnableRoadSystem(ISS *iss) {
    InteractiveSoundRoadSystem_Enable(iss->roadSystem);
}

static void InteractiveSound_EnableCitySystem(ISS *iss) {
    InteractiveSoundCitySystem_Enable(iss->citySystem);
}

static void InteractiveSound_EnableDungeonSystem(ISS *iss) {
    InteractiveSoundDungeonSystem_Enable(iss->dungeonSys);
}

static void InteractiveSound_EnableZoneSystem(ISS *iss) {
    InteractiveSoundZoneSystem_Enable(iss->zoneSystem, InteractiveSound_GetZoneID(iss));
}

static void InteractiveSound_EnableSwitchSystem(ISS *iss) {
    InteractiveSoundSwitchSystem_Enable(iss->switchSys);
}

static void InteractiveSound_Enable3DSoundSystem(ISS *iss) {
    InteractiveSound3DSoundSystem_Enable(iss->soundSystem3D);
}

static void InteractiveSound_DisableRoadSystem(ISS *iss) {
    InteractiveSoundRoadSystem_Disable(iss->roadSystem);
}

static void InteractiveSound_DisableCitySystem(ISS *iss) {
    InteractiveSoundCitySystem_Disable(iss->citySystem);
}

static void InteractiveSound_DisableDungeonSystem(ISS *iss) {
    InteractiveSoundDungeonSystem_Disable(iss->dungeonSys);
}

static void InteractiveSound_DisableZoneSystem(ISS *iss) {
    InteractiveSoundZoneSystem_Disable(iss->zoneSystem);
}

static void InteractiveSound_DisableSwitchSystem(ISS *iss) {
    InteractiveSoundSwitchSystem_Disable(iss->switchSys);
}

static void InteractiveSound_Disable3DSoundSystem(ISS *iss) {
    InteractiveSound3DSoundSystem_Disable(iss->soundSystem3D);
}

// The road subsystem doesn't change with the zone
static void InteractiveSound_ChangeRoadSystemZone(ISS *iss, u16 zoneId) {
}

static void InteractiveSound_ChangeCitySystemZone(ISS *iss, u16 zoneId) {
    InteractiveSoundCitySystem_ChangeZone(iss->citySystem, zoneId);
}

static void InteractiveSound_ChangeDungeonSystemZone(ISS *iss, u16 zoneId) {
    InteractiveSoundDungeonSystem_RequestChangeZone(iss->dungeonSys, zoneId);
}

static void InteractiveSound_ChangeZoneSystemZone(ISS *iss, u16 zoneId) {
    InteractiveSoundZoneSystem_ChangeZone(iss->zoneSystem, zoneId);
}

static void InteractiveSound_ChangeSwitchSystemZone(ISS *iss, u16 zoneId) {
    InteractiveSoundSwitchSystem_ChangeZone(iss->switchSys, zoneId);
}

static void InteractiveSound_Change3DSoundSystemZone(ISS *iss, u16 zoneId) {
    InteractiveSound3DSoundSystem_ChangeZone(iss->soundSystem3D, zoneId);
}

static PlayerState *InteractiveSound_GetPlayerState(ISS *iss) {
    return GameData_GetPlayerState(iss->gameData);
}

static u16 InteractiveSound_GetZoneID(ISS *iss) {
    return PlayerState_GetZoneID(InteractiveSound_GetPlayerState(iss));
}

static u32 InteractiveSound_GetBGMID(void) {
    return GFL_SndBGMGetID();
}

static u8 InteractiveSound_DecideUsedSubsystem(ISS *iss) {
    return BGMInfo_GetInteractiveSoundSubsystem(GameData_GetBGMInfo(iss->gameData), InteractiveSound_GetBGMID());
}

static BOOL InteractiveSound_CheckBGMDesync(ISS *iss) {
    if (iss->bgm != InteractiveSound_GetBGMID()) {
        return TRUE;
    }
    return FALSE;
}

static void InteractiveSound_SwitchSubsystem(ISS *iss) {
    u8 used = InteractiveSound_DecideUsedSubsystem(iss);
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SUBSYSTEM_COUNT; i++) {
        if (used != INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[i].subsystem &&
            INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[i].disable != NULL) {
            INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[i].disable(iss);
        }
    }
    if (INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[used].enable != NULL) {
        INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[used].enable(iss);
    }
}
