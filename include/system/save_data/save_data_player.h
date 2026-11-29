#ifndef POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_PLAYER_H
#define POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_PLAYER_H

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/zone/zone_data.h"

// Where the player saved
typedef struct {
    u16 zoneId;
    VecFx32 pos;
    RailPosition railPosition;
    s16 rotation;
    u8 isRail;
    u8 exState;
} SaveLocation;

// The save block 0x1c (player_savedata.c, a guessed name). The names of the fields are guessed.
struct PlayerSave {
    ZoneSpawnInfo nowSpawn;
    // Never accessed: GameData points its outbound warp spawn at nowSpawn instead
    ZoneSpawnInfo padding1C;
    ZoneSpawnInfo nextSpawn;
    ZoneSpawnInfo escapeRopeSpawn;
    u16 returnZoneId;
    u8 flashUsed;
    u8 season;
    u8 weather;
    // Never accessed: the block is cleared and saved whole. Aletheia's PlayerLocationData calls it reserved75
    u8 padding75;
    u16 placeNameZoneId;
    u32 eggCycleSubsteps;
    u16 happinessStepCounter;
    u16 abyssalRuinsStepCounter;
    SaveLocation location;
    // What FieldFollowWork keeps of the follower
    u8 followIndex;
    u8 followOriginActorId;
    u16 followObjCode : 15;
    u16 followIsPersistent : 1;
    u16 followScriptId;
    u16 followTrainerId;
    // 0xffff when no step counter is running
    u16 stepCounter;
    // Never accessed: the block is cleared and saved whole
    u16 paddingA6;
};

u32 PlayerSave_GetBlockSize(void);
void PlayerSave_Init(PlayerSave *playerSave);
ZoneSpawnInfo *PlayerSave_GetNowSpawnZone(PlayerSave *playerSave);
ZoneSpawnInfo *PlayerSave_GetNextSpawnZone(PlayerSave *playerSave);
ZoneSpawnInfo *PlayerSave_GetEscapeRopeZone(PlayerSave *playerSave);
u16 *PlayerSave_GetReturnZoneIDPtr(PlayerSave *playerSave);
PlayerSave *SaveControl_GetPlayerSave(SaveControl *save);
void SaveControl_SavePlayerState(SaveControl *save, const PlayerState *state);
void SaveControl_LoadPlayerState(SaveControl *save, PlayerState *state);
void SaveControl_GetPlayerLocation(SaveControl *save, SaveLocation *location);
void PlayerSave_SaveFieldStatus(PlayerSave *playerSave, FieldStatus *status);
void PlayerSave_LoadFieldStatus(PlayerSave *playerSave, FieldStatus *status);
void PlayerSave_SaveSeason(PlayerSave *playerSave, u8 season);
void PlayerSave_LoadSeason(PlayerSave *playerSave, u8 *season);
void PlayerSave_SaveWeather(PlayerSave *playerSave, u8 weather);
void PlayerSave_LoadWeather(PlayerSave *playerSave, u8 *weather);
void PlayerSave_SaveFollowWork(PlayerSave *playerSave, const FieldFollowWork *work);
void PlayerSave_LoadFollowWork(PlayerSave *playerSave, FieldFollowWork *work);
void PlayerSave_SetEggCycleSubsteps(PlayerSave *playerSave, u32 substeps);
void PlayerSave_GetEggCycleSubsteps(PlayerSave *playerSave, u32 *substeps);
u16 PlayerSave_GetHappinesStepCounter(PlayerSave *playerSave);
void PlayerSave_SetHappinessStepCounter(PlayerSave *playerSave, u16 count);
void PlayerSave_SetAbyssalRuinsStepCounter(PlayerSave *playerSave, u16 count);
u16 PlayerSave_GetAbyssalRuinsStepCounter(PlayerSave *playerSave);
u16 PlayerSave_GetPlaceNameZoneID(PlayerSave *playerSave);
void PlayerSave_SetPlaceNameZoneID(PlayerSave *playerSave, u16 zoneId);
void PlayerSave_IncrementStepCounter(PlayerSave *playerSave);
u16 PlayerSave_GetStepCounter(PlayerSave *playerSave);
void PlayerSave_BeginStepCounter(PlayerSave *playerSave);
void PlayerSave_EndStepCounter(PlayerSave *playerSave);
BOOL PlayerSave_HasStepCounter(PlayerSave *playerSave);

#endif // POKEBW2_SYSTEM_SAVE_DATA_SAVE_DATA_PLAYER_H
