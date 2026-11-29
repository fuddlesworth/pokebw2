#ifndef POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_H
#define POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// Names and layouts from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
struct EncounterSystem {
    Field *field;
    GameSystem *gsys;
    GameData *gameData;
    EncounterData *encounterData;
    EffectEncounterState *effectEncounterState;
};

// Where a phenomenon (shaking grass, a dust cloud, rippling water or a flying shadow) is
typedef struct {
    u16 zoneId;
    s16 x;
    s16 y;
    s16 z;
    fx32 height;
    // The phenomenon, an ENCOUNT_EFFECT_ value that MapTile_GetEncounterEffectKind gives
    u8 kind;
    u8 active : 4;
    u8 suspended : 2;
    u8 triggered : 2;
} RareEncounterSpot;

struct EncounterState {
    s16 x;
    s16 y;
    s16 z;
    // The encounter rate climbs by its config's increase each time the block counter, which grows by the step
    // increment, reaches its threshold
    u8 rateBlockCounter;
    u8 rateStepIncrement;
    u32 rateStepCounter;
    u32 terrain;
    u16 encounterRate;
    u8 pad12[2];
    // The steps since the last phenomenon
    u32 phenomenonSteps;
    RareEncounterSpot rareSpot;
};

// How the encounter rate of a kind of encounter climbs while the player walks
typedef struct {
    u8 increase;
    u8 threshold;
    u8 max;
    u8 steps;
} EncounterRateConfig;

// Names and layouts from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
typedef struct {
    u16 species : 11;
    u16 form : 5;
    u8 minLevel;
    u8 maxLevel;
} WildEncounterSlot;

// A slot's form that picks one of the species' forms at random
#define WILD_ENCOUNTER_FORM_RANDOM 0x1f

// A zone's wild encounters for a season, 0xe8 bytes of archive 0x7f
struct EncounterData {
    // The encounter rate of each kind of encounter (ENCTYPE_*), 0 for none
    u8 userData[7];
    u8 flags : 7;
    u8 fishingEnable : 1;
    WildEncounterSlot grass[12];
    WildEncounterSlot grassRare[12];
    WildEncounterSlot grassShaking[12];
    WildEncounterSlot surf[5];
    WildEncounterSlot surfRare[5];
    WildEncounterSlot fishing[5];
    WildEncounterSlot fishingRare[5];
};

extern const char data_ov012_0216e240[];

BOOL EncounterData_Load(EncounterData *encounterData, ArcTool *arc, u16 zoneId, u8 season);
EncounterState *EncounterState_Create(HeapID heapId);
void EncounterState_Free(EncounterState *state);
void EncounterState_SetTerrain(EncounterState *state, u32 terrain);
// Loads the zone's effect encounters and the terrain under the player, after a seamless zone change
void GameData_LoadEncounterZone(GameData *gameData, Field *field);
void GameData_ResetPhenomenonSteps(GameData *gameData);
// Called when the zone changes seamlessly; a stub
void Encounter_OnZoneChange(GameData *gameData);
u16 EncounterSave_GetRoamingPkmZone(EncounterSave *save, u8 slot);
u16 getSwarmLevelRangeFromData(GameData *gameData);
u32 EncounterSave_HasActiveEntry(EncounterSave *save);
void EncounterSave_SpawnEntry(GameData *gameData, u8 slot);
void EncounterSave_SpawnPendingEntries(GameData *gameData);
// A weather that overrides the zone's, which is always WEATHER_NONE
u32 GetDefaultWeatherValue(GameData *gameData, u16 zoneId);
// Whether weathers 6 and 7 go back to the zone's own, which is always FALSE
BOOL EncounterSave_IsAnyEntryActive(GameData *gameData);
// The phenomena (shaking grass, dust clouds, rippling water and flying shadows) of effect_encount.c
EffectEncounterState *EffectEncounterState_Create(HeapID heapId);
void EffectEncounterState_Free(EffectEncounterState *state);
void PrepareFieldEncounterSystem(EncounterSystem *system, EffectEncounterState *state);
void EffectEncounter_Exit(EncounterSystem *system, EffectEncounterState *state);
void EffectEncounter_LoadSetting(EncounterSystem *system, EffectEncounterState *state);
void UpdatePhenomenon(EncounterSystem *system);
BOOL EncounterSystem_CancelPhenomenonIfActorHit(EncounterSystem *system);
GameEvent *CreateRandomPhenomenonEvent(EncounterSystem *system);
// The distance to the phenomenon, along the axis it is farther on, and whether there is one
BOOL EffectEncounter_GetSpotDistance(EncounterSystem *system, u16 *distance);
// Hides or shows the phenomenon's effect
void EffectEncounter_SetEffectHidden(EncounterSystem *system, u32 hidden);
// The item the phenomenon gave
u16 EffectEncounter_GetItemId(EncounterSystem *system);
// The wild encounters of field_encount.c
EncounterSystem *EncounterSystem_Create(Field *field);
void EncounterSystem_Free(EncounterSystem *system);
BOOL EncounterSystem_IsActive(EncounterSystem *system, u32 unused);
void EncounterSystem_Update(EncounterSystem *system, BOOL moved, BOOL turned);
// The flags of a static encounter that make its Pokémon: shiny, without its held item, with its hidden ability, never
// shiny, male or female. The others change the battle
#define STATIC_ENCOUNTER_FLAG_SHINY 0x2
#define STATIC_ENCOUNTER_FLAG_NO_ITEM 0x4
#define STATIC_ENCOUNTER_FLAG_HIDDEN_ABILITY 0x8
#define STATIC_ENCOUNTER_FLAG_NOT_SHINY 0x10
#define STATIC_ENCOUNTER_FLAG_MALE 0x20
#define STATIC_ENCOUNTER_FLAG_FEMALE 0x40

GameEvent *EventWildBattleCall_CreateStatic(EncounterSystem *system, u16 species, u8 level, u8 form, u16 flags);
u32 ConvFieldWeatherToBattle(Field *field);
void EffectEncounter_ConsumeSpot(EncounterSystem *system);
// Sets the setup up for a battle against the trainer, here
// The style is 0 to 3 for single, double, triple and rotation; a double battle is against two trainers with a
// partner, and a single one with a second trainer
void BattleSetup_SetTrainerLocal(EncounterSystem *encounterSystem, BattleSetup *setup, u32 style, u32 partnerId,
                                 u32 trainerId, u32 trainerId2, HeapID heapId);
// The battle's encounter effect and music, against the wild species or the trainer
void EventBattleCall_DecideEnvWild(s32 species, s32 form, s32 encounterMode, BOOL isDouble, Field *field,
                                   u32 *encounterEffect, u16 *bgm);
void EventBattleCall_DecideEnvTrainer(u32 trainerId, Field *field, u32 *encounterEffect, u16 *bgm);

void EncounterSystem_CancelPhenomenon(EncounterSystem *encounterSystem);
BOOL EncounterState_CheckSpecialEncounterPosition(EncounterSystem *encounter, const s16 *gridPosition);
// The setup of the wild battle on the fishing rod, or NULL for none; rare is for rippling water
BattleSetup *BattleSetup_CreateFishing(EncounterSystem *encounter, BOOL rare);

#endif // POKEBW2_FIELD_ENCOUNTER_H
