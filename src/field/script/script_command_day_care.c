// The ROM names this file scrcmd_sodateya.c.
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "field/event/event_day_care.h"
#include "field/script/script.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"

BOOL ScriptCommand_DayCare_DayCareCheckSpawnFlag(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    *result = DayCare_CheckSpawnFlag(dayCare);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareBreed(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    PokemonParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    DayCare_Breed(dayCare, party);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareResetSeed(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    DayCare_CheckResetSeed(dayCare);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareCallPokemonSelect(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 *result = ScriptReadVar(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    GameData_GetParty(gameData);
    getDaycareBlockAddress(GameData_GetSaveControl(gameData));
    ScriptWork_CallEvent(work, EventDayCarePokemonSelect_Create(gsys, field, result));
    return TRUE;
}

BOOL ScriptCommand_DayCare_DayCareDeposit(VM *vm, FieldScriptEnv *env) {
    u16 slot = ScriptReadAny(vm, env);
    PokemonParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    DayCare_AddPkm(dayCare, party, slot);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareWithdraw(VM *vm, FieldScriptEnv *env) {
    u16 slot = ScriptReadAny(vm, env);
    PokemonParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    DayCare_RemovePkm(dayCare, slot, party);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareGetPkmCount(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    *result = DayCare_GetPkmCount(dayCare);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareCalculationEggSpawnChance(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    *result = DayCare_CalculationEggSpawnChance(dayCare);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareGetSpecies(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    PartyPkm *pkm = DayCare_GetPkm(dayCare, slot);
    *result = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareGetForme(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    PartyPkm *pkm = DayCare_GetPkm(dayCare, slot);
    *result = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareGetSex(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    PartyPkm *pkm = DayCare_GetPkm(dayCare, slot);
    *result = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareCalculationNewLevel(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    *result = DayCare_CalculationNewLevel(dayCare, slot);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareCalculationLevelGain(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    DayCare_GetPkm(dayCare, slot);
    *result = DayCare_CalculationLevelGain(dayCare, slot);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareCalculationWithdrawCost(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    DayCare_GetPkm(dayCare, slot);
    *result = DayCare_CalculationWithdrawCost(dayCare, slot);
    return FALSE;
}

BOOL ScriptCommand_DayCare_DayCareGetSexForNamePrint(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    DayCare *dayCare = Field_GetDayCare(GSYS_GetField(gsys));
    u16 *result = ScriptReadVar(vm, env);
    u16 showSex = ScriptReadAny(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    PartyPkm *pkm = DayCare_GetPkm(dayCare, slot);
    if (showSex == 0) {
        *result = getNameGenderStatus(pkm);
    } else {
        *result = 0;
    }
    return FALSE;
}

u32 getNameGenderStatus(PartyPkm *pkm) {
    u32 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u32 sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
    if (species == SPECIES_NIDORAN_M || species == SPECIES_NIDORAN_F) {
        if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_NICKNAMED, NULL) == 0) {
            return 0;
        }
    }
    switch (sex) {
    case GENDER_UNKNOWN:
    default:
        return 0;
    case GENDER_MALE:
        return 1;
    case GENDER_FEMALE:
        return 2;
    }
}

// The steps of the Day Care's choice of a party Pokémon: the field closes for the party list, and opens again
enum {
    DAY_CARE_SELECT_STEP_FADE_OUT,
    DAY_CARE_SELECT_STEP_CLOSE_FIELD,
    DAY_CARE_SELECT_STEP_POKEMON_LIST,
    DAY_CARE_SELECT_STEP_OPEN_FIELD,
    DAY_CARE_SELECT_STEP_FADE_IN,
    DAY_CARE_SELECT_STEP_END,
};

GameEventReturnCode EventDayCarePokemonSelect_Callback(GameEvent *event, u32 *state, void *data) {
    DayCarePokemonSelectWork *work = data;
    GameSystem *gsys = work->gsys;

    switch (*state) {
    case DAY_CARE_SELECT_STEP_FADE_OUT:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceOutTransitionDefault(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0));
        *state = DAY_CARE_SELECT_STEP_CLOSE_FIELD;
        break;
    case DAY_CARE_SELECT_STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
        work->partyParam->index = work->summaryParam->partyIndex;
        *state = DAY_CARE_SELECT_STEP_POKEMON_LIST;
        break;
    case DAY_CARE_SELECT_STEP_POKEMON_LIST:
        GameEvent_ChainNext(event, EventPokemonList_Create(gsys, work->field, work->partyParam, work->summaryParam));
        *state = DAY_CARE_SELECT_STEP_OPEN_FIELD;
        break;
    case DAY_CARE_SELECT_STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        *state = DAY_CARE_SELECT_STEP_FADE_IN;
        break;
    case DAY_CARE_SELECT_STEP_FADE_IN:
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        *state = DAY_CARE_SELECT_STEP_END;
        break;
    case DAY_CARE_SELECT_STEP_END:
        *work->result = work->partyParam->index;
        GFL_HeapFree(work->partyParam);
        GFL_HeapFree(work->summaryParam);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventDayCarePokemonSelect_Create(GameSystem *gsys, Field *field, u16 *result) {
    GameData *gameData = GSYS_GetGameData(gsys);
    PokemonParty *party = GameData_GetParty(gameData);
    PokemonDexSave *pokedex = GameData_GetPokedex(gameData);
    PokemonListParam *partyParam = PokemonListParam_Create(gameData, 0x12, party, HEAPID_GAME_EVENT);
    PokemonStatusParam *summaryParam =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PokemonStatusParam), FALSE, "scrcmd_sodateya.c", 0x22e);
    GameEvent *event;
    DayCarePokemonSelectWork *work;

    summaryParam->party = partyParam->party;
    summaryParam->trainerData = partyParam->trainerData;
    summaryParam->gameData = gameData;
    summaryParam->dataType = PSTATUS_DATA_PARTY;
    summaryParam->partyCount = PokemonParty_GetPkmCount(party);
    summaryParam->mode = PSTATUS_MODE_NORMAL;
    summaryParam->page = PSTATUS_PAGE_INFO;
    summaryParam->partyIndex = 0;
    summaryParam->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
    event = GameEvent_Create(gsys, NULL, EventDayCarePokemonSelect_Callback, sizeof(DayCarePokemonSelectWork));
    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->field = field;
    work->partyParam = partyParam;
    work->summaryParam = summaryParam;
    work->result = result;
    return event;
}
