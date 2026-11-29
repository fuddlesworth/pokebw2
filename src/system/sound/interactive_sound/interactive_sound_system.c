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
    ISSDungeonSys *dungeonSystem;
    ISSZoneSys *zoneSystem;
    ISSSwitchSys *switchSystem;
    ISS3DSoundSys *soundSystem3D;
};

// What enables and disables a subsystem
typedef struct {
    u8 subsystem;
    void (*enable)(ISS *interactiveSound);
    void (*disable)(ISS *interactiveSound);
} InteractiveSoundSubsystemFuncs;

static void InteractiveSound_Reset(ISS *interactiveSound);
static void InteractiveSound_LoadGameData(ISS *interactiveSound, GameData *gameData, HeapID heapId);
static void InteractiveSound_FreeSubsystems(ISS *interactiveSound);
static void InteractiveSound_InitRoadSystem(ISS *interactiveSound);
static void InteractiveSound_InitCitySystem(ISS *interactiveSound);
static void InteractiveSound_InitDungeonSystem(ISS *interactiveSound);
static void InteractiveSound_InitZoneSystem(ISS *interactiveSound);
static void InteractiveSound_InitSwitchSystem(ISS *interactiveSound);
static void InteractiveSound_Init3DSoundSystem(ISS *interactiveSound);
static void InteractiveSound_FreeRoadSystem(ISS *interactiveSound);
static void InteractiveSound_FreeCitySystem(ISS *interactiveSound);
static void InteractiveSound_FreeDungeonSystem(ISS *interactiveSound);
static void InteractiveSound_FreeZoneSystem(ISS *interactiveSound);
static void InteractiveSound_FreeSwitchSystem(ISS *interactiveSound);
static void InteractiveSound_Free3DSoundSystem(ISS *interactiveSound);
static void InteractiveSound_UpdateRoadSystem(ISS *interactiveSound);
static void InteractiveSound_UpdateCitySystem(ISS *interactiveSound);
static void InteractiveSound_UpdateDungeonSystem(ISS *interactiveSound);
static void InteractiveSound_UpdateZoneSystem(ISS *interactiveSound);
static void InteractiveSound_UpdateSwitchSystem(ISS *interactiveSound);
static void InteractiveSound_Update3DSoundSystem(ISS *interactiveSound);
static void InteractiveSound_EnableRoadSystem(ISS *interactiveSound);
static void InteractiveSound_EnableCitySystem(ISS *interactiveSound);
static void InteractiveSound_EnableDungeonSystem(ISS *interactiveSound);
static void InteractiveSound_EnableZoneSystem(ISS *interactiveSound);
static void InteractiveSound_EnableSwitchSystem(ISS *interactiveSound);
static void InteractiveSound_Enable3DSoundSystem(ISS *interactiveSound);
static void InteractiveSound_DisableRoadSystem(ISS *interactiveSound);
static void InteractiveSound_DisableCitySystem(ISS *interactiveSound);
static void InteractiveSound_DisableDungeonSystem(ISS *interactiveSound);
static void InteractiveSound_DisableZoneSystem(ISS *interactiveSound);
static void InteractiveSound_DisableSwitchSystem(ISS *interactiveSound);
static void InteractiveSound_Disable3DSoundSystem(ISS *interactiveSound);
static void InteractiveSound_ChangeRoadSystemZone(ISS *interactiveSound, u16 zoneId);
static void InteractiveSound_ChangeCitySystemZone(ISS *interactiveSound, u16 zoneId);
static void InteractiveSound_ChangeDungeonSystemZone(ISS *interactiveSound, u16 zoneId);
static void InteractiveSound_ChangeZoneSystemZone(ISS *interactiveSound, u16 zoneId);
static void InteractiveSound_ChangeSwitchSystemZone(ISS *interactiveSound, u16 zoneId);
static void InteractiveSound_Change3DSoundSystemZone(ISS *interactiveSound, u16 zoneId);
static PlayerState *InteractiveSound_GetPlayerState(ISS *interactiveSound);
static u16 InteractiveSound_GetZoneID(ISS *interactiveSound);
static u32 InteractiveSound_GetBGMID(void);
static u8 InteractiveSound_DecideUsedSubsystem(ISS *interactiveSound);
static BOOL InteractiveSound_CheckBGMDesync(ISS *interactiveSound);
static void InteractiveSound_SwitchSubsystem(ISS *interactiveSound);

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
    ISS *interactiveSound = GFL_HeapAllocate(heapId, sizeof(ISS), FALSE, "iss_sys.c", 164);

    InteractiveSound_Reset(interactiveSound);
    InteractiveSound_LoadGameData(interactiveSound, gameData, heapId);
    return interactiveSound;
}

void InteractiveSound_Free(ISS *interactiveSound) {
    InteractiveSound_FreeSubsystems(interactiveSound);
    GFL_HeapFree(interactiveSound);
}

void InteractiveSound_Update(ISS *interactiveSound) {
    if (InteractiveSound_CheckBGMDesync(interactiveSound) == TRUE) {
        InteractiveSound_SwitchSubsystem(interactiveSound);
        interactiveSound->bgm = InteractiveSound_GetBGMID();
    }
    InteractiveSound_UpdateRoadSystem(interactiveSound);
    InteractiveSound_UpdateCitySystem(interactiveSound);
    InteractiveSound_UpdateDungeonSystem(interactiveSound);
    InteractiveSound_UpdateZoneSystem(interactiveSound);
    InteractiveSound_UpdateSwitchSystem(interactiveSound);
    InteractiveSound_Update3DSoundSystem(interactiveSound);
    interactiveSound->frame++;
}

void InteractiveSound_ChangeZone(ISS *interactiveSound, u16 zoneId) {
    InteractiveSound_ChangeRoadSystemZone(interactiveSound, zoneId);
    InteractiveSound_ChangeCitySystemZone(interactiveSound, zoneId);
    InteractiveSound_ChangeDungeonSystemZone(interactiveSound, zoneId);
    InteractiveSound_ChangeZoneSystemZone(interactiveSound, zoneId);
    InteractiveSound_ChangeSwitchSystemZone(interactiveSound, zoneId);
    InteractiveSound_Change3DSoundSystemZone(interactiveSound, zoneId);
}

ISSSwitchSys *InteractiveSound_GetSwitchSystem(ISS *interactiveSound) {
    return interactiveSound->switchSystem;
}

ISS3DSoundSys *InteractiveSound_Get3DSoundSystem(ISS *interactiveSound) {
    return interactiveSound->soundSystem3D;
}

ISSDungeonSys *InteractiveSound_GetDungeonSystem(ISS *interactiveSound) {
    return interactiveSound->dungeonSystem;
}

static void InteractiveSound_Reset(ISS *interactiveSound) {
    interactiveSound->heapId = 0;
    interactiveSound->gameData = NULL;
    interactiveSound->bgm = 0;
    interactiveSound->frame = 0;
    interactiveSound->citySystem = NULL;
    interactiveSound->roadSystem = NULL;
    interactiveSound->dungeonSystem = NULL;
    interactiveSound->zoneSystem = NULL;
    interactiveSound->switchSystem = NULL;
    interactiveSound->soundSystem3D = NULL;
}

static void InteractiveSound_LoadGameData(ISS *interactiveSound, GameData *gameData, HeapID heapId) {
    interactiveSound->gameData = gameData;
    interactiveSound->bgm = -1;
    interactiveSound->heapId = heapId;
    interactiveSound->frame = 0;
    InteractiveSound_InitRoadSystem(interactiveSound);
    InteractiveSound_InitCitySystem(interactiveSound);
    InteractiveSound_InitDungeonSystem(interactiveSound);
    InteractiveSound_InitZoneSystem(interactiveSound);
    InteractiveSound_InitSwitchSystem(interactiveSound);
    InteractiveSound_Init3DSoundSystem(interactiveSound);
}

static void InteractiveSound_FreeSubsystems(ISS *interactiveSound) {
    InteractiveSound_FreeRoadSystem(interactiveSound);
    InteractiveSound_FreeCitySystem(interactiveSound);
    InteractiveSound_FreeDungeonSystem(interactiveSound);
    InteractiveSound_FreeZoneSystem(interactiveSound);
    InteractiveSound_FreeSwitchSystem(interactiveSound);
    InteractiveSound_Free3DSoundSystem(interactiveSound);
}

static void InteractiveSound_InitRoadSystem(ISS *interactiveSound) {
    interactiveSound->roadSystem =
        InteractiveSoundRoadSystem_Create(InteractiveSound_GetPlayerState(interactiveSound), interactiveSound->heapId);
}

static void InteractiveSound_InitCitySystem(ISS *interactiveSound) {
    interactiveSound->citySystem =
        InteractiveSoundCitySystem_Create(InteractiveSound_GetPlayerState(interactiveSound), interactiveSound->heapId);
}

static void InteractiveSound_InitDungeonSystem(ISS *interactiveSound) {
    interactiveSound->dungeonSystem = InteractiveSoundDungeonSystem_Create(
        interactiveSound->gameData, InteractiveSound_GetPlayerState(interactiveSound), interactiveSound->heapId);
}

static void InteractiveSound_InitZoneSystem(ISS *interactiveSound) {
    interactiveSound->zoneSystem = InteractiveSoundZoneSystem_Create(interactiveSound->heapId);
}

static void InteractiveSound_InitSwitchSystem(ISS *interactiveSound) {
    interactiveSound->switchSystem = InteractiveSoundSwitchSystem_Create(interactiveSound->heapId);
}

static void InteractiveSound_Init3DSoundSystem(ISS *interactiveSound) {
    interactiveSound->soundSystem3D = InteractiveSound3DSoundSystem_Create(interactiveSound->heapId);
}

static void InteractiveSound_FreeRoadSystem(ISS *interactiveSound) {
    InteractiveSoundRoadSystem_Free(interactiveSound->roadSystem);
    interactiveSound->roadSystem = NULL;
}

static void InteractiveSound_FreeCitySystem(ISS *interactiveSound) {
    InteractiveSoundCitySystem_Free(interactiveSound->citySystem);
    interactiveSound->citySystem = NULL;
}

static void InteractiveSound_FreeDungeonSystem(ISS *interactiveSound) {
    InteractiveSoundDungeonSystem_Free(interactiveSound->dungeonSystem);
    interactiveSound->dungeonSystem = NULL;
}

static void InteractiveSound_FreeZoneSystem(ISS *interactiveSound) {
    InteractiveSoundZoneSystem_Free(interactiveSound->zoneSystem);
    interactiveSound->zoneSystem = NULL;
}

static void InteractiveSound_FreeSwitchSystem(ISS *interactiveSound) {
    InteractiveSoundSwitchSystem_Free(interactiveSound->switchSystem);
    interactiveSound->switchSystem = NULL;
}

static void InteractiveSound_Free3DSoundSystem(ISS *interactiveSound) {
    InteractiveSound3DSoundSystem_Free(interactiveSound->soundSystem3D);
    interactiveSound->soundSystem3D = NULL;
}

// The road, city and 3D sound subsystems update every other frame
static void InteractiveSound_UpdateRoadSystem(ISS *interactiveSound) {
    if (interactiveSound->frame % 2 == 0) {
        InteractiveSoundRoadSystem_Update(interactiveSound->roadSystem);
    }
}

static void InteractiveSound_UpdateCitySystem(ISS *interactiveSound) {
    if (interactiveSound->frame % 2 == 0) {
        InteractiveSoundCitySystem_Update(interactiveSound->citySystem);
    }
}

static void InteractiveSound_UpdateDungeonSystem(ISS *interactiveSound) {
    InteractiveSoundDungeonSystem_Update(interactiveSound->dungeonSystem);
}

static void InteractiveSound_UpdateZoneSystem(ISS *interactiveSound) {
    InteractiveSoundZoneSystem_Update(interactiveSound->zoneSystem);
}

static void InteractiveSound_UpdateSwitchSystem(ISS *interactiveSound) {
    InteractiveSoundSwitchSystem_Update(interactiveSound->switchSystem);
}

static void InteractiveSound_Update3DSoundSystem(ISS *interactiveSound) {
    if (interactiveSound->frame % 2 == 0) {
        InteractiveSound3DSoundSystem_Update(interactiveSound->soundSystem3D);
    }
}

static void InteractiveSound_EnableRoadSystem(ISS *interactiveSound) {
    InteractiveSoundRoadSystem_Enable(interactiveSound->roadSystem);
}

static void InteractiveSound_EnableCitySystem(ISS *interactiveSound) {
    InteractiveSoundCitySystem_Enable(interactiveSound->citySystem);
}

static void InteractiveSound_EnableDungeonSystem(ISS *interactiveSound) {
    InteractiveSoundDungeonSystem_Enable(interactiveSound->dungeonSystem);
}

static void InteractiveSound_EnableZoneSystem(ISS *interactiveSound) {
    InteractiveSoundZoneSystem_Enable(interactiveSound->zoneSystem, InteractiveSound_GetZoneID(interactiveSound));
}

static void InteractiveSound_EnableSwitchSystem(ISS *interactiveSound) {
    InteractiveSoundSwitchSystem_Enable(interactiveSound->switchSystem);
}

static void InteractiveSound_Enable3DSoundSystem(ISS *interactiveSound) {
    InteractiveSound3DSoundSystem_Enable(interactiveSound->soundSystem3D);
}

static void InteractiveSound_DisableRoadSystem(ISS *interactiveSound) {
    InteractiveSoundRoadSystem_Disable(interactiveSound->roadSystem);
}

static void InteractiveSound_DisableCitySystem(ISS *interactiveSound) {
    InteractiveSoundCitySystem_Disable(interactiveSound->citySystem);
}

static void InteractiveSound_DisableDungeonSystem(ISS *interactiveSound) {
    InteractiveSoundDungeonSystem_Disable(interactiveSound->dungeonSystem);
}

static void InteractiveSound_DisableZoneSystem(ISS *interactiveSound) {
    InteractiveSoundZoneSystem_Disable(interactiveSound->zoneSystem);
}

static void InteractiveSound_DisableSwitchSystem(ISS *interactiveSound) {
    InteractiveSoundSwitchSystem_Disable(interactiveSound->switchSystem);
}

static void InteractiveSound_Disable3DSoundSystem(ISS *interactiveSound) {
    InteractiveSound3DSoundSystem_Disable(interactiveSound->soundSystem3D);
}

// The road subsystem doesn't change with the zone
static void InteractiveSound_ChangeRoadSystemZone(ISS *interactiveSound, u16 zoneId) {
}

static void InteractiveSound_ChangeCitySystemZone(ISS *interactiveSound, u16 zoneId) {
    InteractiveSoundCitySystem_ChangeZone(interactiveSound->citySystem, zoneId);
}

static void InteractiveSound_ChangeDungeonSystemZone(ISS *interactiveSound, u16 zoneId) {
    InteractiveSoundDungeonSystem_RequestChangeZone(interactiveSound->dungeonSystem, zoneId);
}

static void InteractiveSound_ChangeZoneSystemZone(ISS *interactiveSound, u16 zoneId) {
    InteractiveSoundZoneSystem_ChangeZone(interactiveSound->zoneSystem, zoneId);
}

static void InteractiveSound_ChangeSwitchSystemZone(ISS *interactiveSound, u16 zoneId) {
    InteractiveSoundSwitchSystem_ChangeZone(interactiveSound->switchSystem, zoneId);
}

static void InteractiveSound_Change3DSoundSystemZone(ISS *interactiveSound, u16 zoneId) {
    InteractiveSound3DSoundSystem_ChangeZone(interactiveSound->soundSystem3D, zoneId);
}

static PlayerState *InteractiveSound_GetPlayerState(ISS *interactiveSound) {
    return GameData_GetPlayerState(interactiveSound->gameData);
}

static u16 InteractiveSound_GetZoneID(ISS *interactiveSound) {
    return PlayerState_GetZoneID(InteractiveSound_GetPlayerState(interactiveSound));
}

static u32 InteractiveSound_GetBGMID(void) {
    return GFL_SoundBGMGetID();
}

static u8 InteractiveSound_DecideUsedSubsystem(ISS *interactiveSound) {
    return BGMInfo_GetInteractiveSoundSubsystem(GameData_GetBGMInfo(interactiveSound->gameData),
                                                InteractiveSound_GetBGMID());
}

static BOOL InteractiveSound_CheckBGMDesync(ISS *interactiveSound) {
    if (interactiveSound->bgm != InteractiveSound_GetBGMID()) {
        return TRUE;
    }
    return FALSE;
}

static void InteractiveSound_SwitchSubsystem(ISS *interactiveSound) {
    u8 used = InteractiveSound_DecideUsedSubsystem(interactiveSound);
    int i;

    for (i = 0; i < INTERACTIVE_SOUND_SUBSYSTEM_COUNT; i++) {
        if (used != INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[i].subsystem &&
            INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[i].disable != NULL) {
            INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[i].disable(interactiveSound);
        }
    }
    if (INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[used].enable != NULL) {
        INTERACTIVE_SOUND_SUBSYSTEM_FUNCS[used].enable(interactiveSound);
    }
}
