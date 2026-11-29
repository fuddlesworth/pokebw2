// The ROM names this file scrcmd_encount.c.
// The script commands of wild encounters: static and scripted wild battles, the capture demo, the phenomena's items,
// roaming Pokémon, the fishing challenge's random Pokémon and the Repel's rearming. The name is the ROM's own, from
// GFL_HeapAllocate's file argument. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/sound.h"
#include "constants/zones.h"
#include "field/encounter/encounter.h"
#include "field/encounter/encounter_pokemon_set.h"
#include "field/event/event_battle.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "field/script/script_command_encounter.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "pml/pml_item.h"
#include "system/game/game_data.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/net/net_game_beacon.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_encounter.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"

#define FISHING_CHALLENGE_ZONE_COUNT 6
#define FISHING_SLOT_COUNT 5

// The zones of the fishing challenge, whose fishing Pokémon it picks from
static const u16 CHALLENGE_FISHING_ZONES[FISHING_CHALLENGE_ZONE_COUNT] = {
    ZONE_VILLAGE_BRIDGE, ZONE_ROUTE_1, ZONE_ROUTE_3, ZONE_WELLSPRING_CAVE, ZONE_ROUTE_13, ZONE_ROUTE_17,
};

BOOL ScriptCommand_Encounter_CallWildBattle(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 species = ScriptReadAny(vm, env);
    u16 level = ScriptReadAny(vm, env);
    u16 flags = ScriptReadAny(vm, env);
    ScriptFieldWork *fieldWork;

    ScriptWork_GetGameSystem(work);
    fieldWork = ScriptWork_GetFieldWork(work);
    ScriptWork_CallEvent(
        work, EventWildBattleCall_CreateStatic(Field_GetEncounterSystem(fieldWork->field), species, level, 0, flags));
    return TRUE;
}

BOOL ScriptCommand_Encounter_CallWildBattleEx(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 species = ScriptReadAny(vm, env);
    u16 level = ScriptReadAny(vm, env);
    u16 form = ScriptReadAny(vm, env);
    u16 flags = ScriptReadAny(vm, env);
    ScriptFieldWork *fieldWork;

    ScriptWork_GetGameSystem(work);
    fieldWork = ScriptWork_GetFieldWork(work);
    ScriptWork_CallEvent(work, EventWildBattleCall_CreateStatic(Field_GetEncounterSystem(fieldWork->field), species,
                                                                level, form, flags));
    return TRUE;
}

BOOL ScriptCommand_Encounter_CallWildBattleEnd(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(
        work, CallFieldMapEntranceInTransition(gsys, GSYS_GetField(gsys), FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
    return TRUE;
}

BOOL ScriptCommand_Encounter_CallCaptureDemo(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(work, EventCaptureDemo_Create(gsys, GSYS_GetField(gsys), 4));
    return TRUE;
}

BOOL ScriptCommand_Encounter_PhenomenonGetItemID(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u16 *result = ScriptReadVar(vm, env);

    *result = EffectEncounter_GetItemId(Field_GetEncounterSystem(field));
    return FALSE;
}

BOOL ScriptCommand_Encounter_SpawnMovePokemonIfInactive(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    EncounterSave *save = SaveControl_GetEncounterSave(GameData_GetSaveControl(gameData));
    u8 slot = ScriptReadAny(vm, env);

    if (EncounterSave_GetRoamingPkmStatus(save, slot) == FALSE) {
        EncounterSave_SpawnEntry(gameData, slot);
    }
    return FALSE;
}

// Add the species to the list unless it is in it already; the new count
static u16 LoadEventEncounterPokemonToBuffer(u16 *list, u16 count, u16 species) {
    int i;

    for (i = 0; i < count; i++) {
        if (species == list[i]) {
            return count;
        }
    }
    list[count] = species;
    return count + 1;
}

// A random one of the Pokémon that can be fished in the fishing challenge's zones this season
BOOL ScriptCommand_Encounter_FishingChallengeGetRandomPkm(VM *vm, FieldScriptEnv *env) {
    EncounterData encounterData;
    u8 season;
    u16 i;
    u16 j;
    ArcTool *arc;
    u16 *result;
    u16 *species;
    u16 count = 0;
    GameData *gameData = FieldScriptEnv_GetGameData(env);

    result = ScriptReadVar(vm, env);
    season = GameData_GetSeason(gameData);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_ENCOUNTDATA, HEAPID_TAIL(HEAPID_FIELD_MAP));
    species = GFL_HeapAllocate(HEAPID_TAIL(HEAPID_FIELD_MAP), 120, TRUE, "scrcmd_encount.c", 261);
    for (i = 0; i < FISHING_CHALLENGE_ZONE_COUNT; i++) {
        if (EncounterData_Load(&encounterData, arc, CHALLENGE_FISHING_ZONES[i], season)) {
            if (encounterData.userData[ENCTYPE_FISHING] != 0) {
                for (j = 0; j < FISHING_SLOT_COUNT; j++) {
                    count = LoadEventEncounterPokemonToBuffer(species, count, encounterData.fishing[j].species);
                }
            }
            if (encounterData.userData[ENCTYPE_FISHING_RARE] != 0) {
                for (j = 0; j < FISHING_SLOT_COUNT; j++) {
                    count = LoadEventEncounterPokemonToBuffer(species, count, encounterData.fishingRare[j].species);
                }
            }
        }
    }
    *result = species[GFL_RandomLCAlt(count)];
    GFL_HeapFree(species);
    GFL_ArcToolFree(arc);
    return FALSE;
}

// Use another of the Repel just used up, if the player has one
BOOL ScriptCommand_Encounter_RepelRearm(VM *vm, FieldScriptEnv *env) {
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    EncounterSave *save = SaveControl_GetEncounterSave(GameData_GetSaveControl(gameData));
    BagSave *bag = GameData_GetBag(gameData);
    u16 repel = EncounterSave_GetUsedRepelItemID(save);
    u16 *result = ScriptReadVar(vm, env);

    if (repel != ITEM_MAX_REPEL && repel != ITEM_SUPER_REPEL && repel != ITEM_REPEL) {
        return FALSE;
    }
    if (EncounterSave_IsRepelDepleted(save)) {
        u8 steps = GetItemParam(repel, ITEM_PARAM_HOLD_PARAM, heapId);

        EncounterSave_SetRepelSteps(save, steps);
        BagSave_SubItem(bag, repel, 1, heapId);
        GameBeaconSystem_SendItemUse(repel);
        GFL_SoundSEPlay(SEQ_SE_SYS_92);
        *result = repel;
    }
    return FALSE;
}
