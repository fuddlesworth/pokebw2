// The ROM names this file scrcmd_proc_fld.c.
// The script commands that open other screens from the field: the PC Box, phrase inputs, the Hall of Fame after the
// game is cleared, the C-Gear, Geonet, the options, the Xtransceiver, the town map and name inputs. The name is the
// ROM's own, from GFL_HeapAllocate's file argument. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except our descriptive ones of commands 0x231, 0x265 and
// 0x28F and of the ScrcmdProcFld_ helpers.
#include "types.h"
#include "app/box/box.h"
#include "app/geonet/geonet.h"
#include "app/town_map/town_map.h"
#include "communication/xtransceiver/xtransceiver.h"
#include "field/event/event_c_gear_power_on.h"
#include "field/event/event_game_clear.h"
#include "field/event/event_game_manual.h"
#include "field/event/event_pc.h"
#include "field/event/event_phrase_input.h"
#include "field/event/event_proc_link.h"
#include "field/map/map.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "field/script/script_command_proc_field.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_c_gear.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/zone/zone_data.h"

// What the PC Box's callback stores its result from
typedef struct {
    GameData *gameData;
    u16 *result;
    Box2Param *param;
} PCCallWork;

// Where the town map's callback stores the place picked
typedef struct {
    u16 *picked;
    u16 *zoneId;
    TownMapParam *param;
} PlaceSelectWork;

static void ScriptCommandProcField_FinishPlaceSelect(void *work);
static void ScriptCommandProcField_FreeXTransceiverParam(void *work);

// Store the Battle Box's team when it was edited, and whether the player closed the PC Box rather than backed out
static void ScriptCommandProcField_FinishOv170Event(void *data) {
    PCCallWork *work = data;
    u16 closed;

    if (work->param->mode == BOX_MODE_BATTLE_BOX) {
        BattleBoxSave *battleBox = getBattleBox(GameData_GetSaveControl(work->gameData));

        copySelectedPkmToBattleBlk(battleBox, work->param->party);
    }
    if (work->param->mode == BOX_MODE_BATTLE_BOX) {
        GFL_HeapFree(work->param->party);
    }
    switch (work->param->closed) {
    case FALSE:
    default:
        closed = FALSE;
        break;
    case TRUE:
        closed = TRUE;
        break;
    }
    *work->result = closed;
    GFL_HeapFree(work->param);
}

BOOL ScriptCommand_ProcField_CallPC(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    SaveControl *save = GameData_GetSaveControl(gameData);
    PokemonDexSave *pokedex = GameData_GetPokedex(gameData);
    Field *field = GSYS_GetField(gsys);
    u16 *result = ScriptReadVar(vm, env);
    u16 mode = ScriptReadAny(vm, env);
    Box2Param *param = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(Box2Param), FALSE, "scrcmd_proc_fld.c", 130);
    PCCallWork *callWork;

    param->gameData = gameData;
    param->boxes = GameData_GetBoxSaveAccessor(gameData);
    param->party = GameData_GetParty(gameData);
    param->bag = GameData_GetBag(gameData);
    param->playerInfo = GetGameDataPlayerInfo(gameData);
    param->trainerData = getTrainerDataBlkAddress(save);
    param->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
    param->mode = mode;
    param->battleBoxLocked = FALSE;
    if (mode == BOX_MODE_BATTLE_BOX) {
        BattleBoxSave *battleBox = getBattleBox(save);

        param->party = convertBoxedPokemonSetToParty(battleBox, HEAPID_GAME_EVENT);
        param->battleBoxLocked = BattleBoxSave_CheckFlags(battleBox, 3);
    }
    callWork = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PCCallWork), FALSE, "scrcmd_proc_fld.c", 150);
    callWork->gameData = gameData;
    callWork->result = result;
    callWork->param = param;
    ScriptWork_CallEvent(
        work, EventFieldSubprocessCall_CreateWithCallback(gsys, field, OVERLAY_BOX, &BOX_PROC_FUNCTIONS, param,
                                                          ScriptCommandProcField_FinishOv170Event, callWork));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallGreetingPhraseInput(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);

    ScriptWork_CallEvent(work, EventPhraseInput_Create(gsys, field, NULL, NAME_ENTRY_GREETING, ScriptReadVar(vm, env)));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallThanksPhraseInput(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);

    ScriptWork_CallEvent(work, EventPhraseInput_Create(gsys, field, NULL, NAME_ENTRY_THANKS, ScriptReadVar(vm, env)));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallHappyPhraseInput(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);

    ScriptWork_CallEvent(work,
                         EventPhraseInput_Create(gsys, field, NULL, NAME_ENTRY_HAPPY_MESSAGE, ScriptReadVar(vm, env)));
    return TRUE;
}

// The game clear sequence takes over once the script ends
BOOL ScriptCommand_ProcField_CallGameClear(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    GSYS_GetField(gsys);
    ScriptWork_SetPostEvent(work, EventGameClear_Create(gsys, ScriptReadAny(vm, env)));
    VM_Halt(vm);
    return TRUE;
}

BOOL ScriptCommand_ProcField_CGearPowerOn(VM *vm, FieldScriptEnv *env) {
    CGearSettings *cgear = CGearSettings_GetFromSave(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)));
    u16 bootComm = ScriptReadAny(vm, env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    CGearSettings_SetOn(cgear, 1);
    ScriptWork_CallEvent(work, EventCGearPowerOn_Create(gsys, bootComm));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallGeonet(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    Field *field = GSYS_GetField(gsys);

    ScriptWork_CallEvent(work, EventFieldSubprocessTransition_Create(gsys, field, OVERLAY_GEONET,
                                                                     &GEONET_PROC_FUNCTIONS, GSYS_GetGameData(gsys)));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallRecordSystem(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 mode;
    u16 *result;
    u16 option;

    GameData_GetSaveControl(GSYS_GetGameData(gsys));
    GSYS_GetField(gsys);
    mode = ScriptReadAny(vm, env);
    result = ScriptReadVar(vm, env);
    switch (mode) {
    case 0:
    default:
        option = 0;
        break;
    case 1:
        option = 1;
        break;
    }
    ScriptWork_CallEvent(work, ScriptCommand_CreateSubProcEvent(gsys, option, result));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallGameManual(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    ScriptWork_CallEvent(work, EventGameManual_Create(gsys, ScriptReadVar(vm, env)));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallXTransceiver(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u16 scriptId = ScriptReadAny(vm, env);
    u16 swapPalette = VM_Read16(vm);
    LocalXtransceiverParam *param =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(LocalXtransceiverParam), TRUE, "scrcmd_proc_fld.c", 401);

    param->mode = LOCAL_XTRANSCEIVER_MODE_SCRIPT;
    param->swapPalette = swapPalette;
    param->scriptId = scriptId;
    param->gameData = FieldScriptEnv_GetGameData(env);
    param->gsys = gsys;
    ScriptWork_CallEvent(work, EventFieldSubprocessCall_CreateWithCallback(
                                   gsys, field, OVERLAY_XTRANSCEIVER, &XTRANSCEIVER_PROC_FUNCTIONS, param,
                                   ScriptCommandProcField_FreeXTransceiverParam, param));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallXTransceiverSecret(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u16 swapPalette;
    LocalXtransceiverParam *param;

    getHollow_RivalBlk(GameData_GetSaveControl(GSYS_GetGameData(gsys)));
    swapPalette = ScriptReadAny(vm, env);
    param = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(LocalXtransceiverParam), TRUE, "scrcmd_proc_fld.c", 437);
    param->mode = LOCAL_XTRANSCEIVER_MODE_CALL_SECRET;
    param->swapPalette = swapPalette;
    param->gameData = FieldScriptEnv_GetGameData(env);
    param->gsys = gsys;
    ScriptWork_CallEvent(work, EventFieldSubprocessCall_CreateWithCallback(
                                   gsys, field, OVERLAY_XTRANSCEIVER, &XTRANSCEIVER_PROC_FUNCTIONS, param,
                                   ScriptCommandProcField_FreeXTransceiverParam, param));
    return TRUE;
}

static void ScriptCommandProcField_FinishPlaceSelect(void *data) {
    PlaceSelectWork *work = data;

    if (work->param->result == TOWNMAP_RESULT_FLY) {
        *work->picked = TRUE;
        *work->zoneId = work->param->zoneId;
    } else {
        *work->picked = FALSE;
    }
    GFL_HeapFree(work->param);
}

// Pick a place on the town map
BOOL ScriptCommand_ProcField_CallPlaceSelect(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    PlayerState *playerState = GameData_GetPlayerState(gameData);
    u16 *picked = ScriptReadVar(vm, env);
    u16 *zoneId = ScriptReadVar(vm, env);
    TownMapParam *param = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(TownMapParam), TRUE, "scrcmd_proc_fld.c", 512);
    PlaceSelectWork *selectWork;

    param->mode = TOWNMAP_MODE_FLY;
    param->gsys = gsys;
    param->zoneId = PlayerState_GetZoneID(playerState);
    param->escapeZoneId = GameData_GetEscapeRopeZone(gameData)->zoneId;
    selectWork = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PlaceSelectWork), TRUE, "scrcmd_proc_fld.c", 519);
    selectWork->picked = picked;
    selectWork->zoneId = zoneId;
    selectWork->param = param;
    ScriptWork_CallEvent(
        work, EventFieldSubprocessCall_CreateWithCallback(gsys, field, OVERLAY_TOWNMAP, &TOWNMAP_PROC_FUNCTIONS, param,
                                                          ScriptCommandProcField_FinishPlaceSelect, selectWork));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallRivalNameInput(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(work, RivalNameEntry_Create(gsys, ScriptReadVar(vm, env)));
    return TRUE;
}

BOOL ScriptCommand_ProcField_CallWordSetPokemonNameInput(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u16 species = ScriptReadAny(vm, env);
    u16 form = ScriptReadAny(vm, env);

    ScriptWork_CallEvent(work,
                         EventPokemonNameWordSetInput_Create(gsys, species, form, ScriptReadVar(vm, env), wordSet));
    return TRUE;
}

static void ScriptCommandProcField_FreeXTransceiverParam(void *work) {
    GFL_HeapFree(work);
}
