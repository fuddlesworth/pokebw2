// The Trial House's script commands, 0x1E6 to 0x1F5. Command names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0); the file's name is descriptive
#include "types.h"
#include "field/event/event_trial_house_work.h"
#include "field/script/script.h"
#include "field/script/script_command_trial_house.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_save_control.h"

BOOL ScriptCommand_TrialHouse_TrialHouseWorkInit(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    TrialHouseWork **workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));

    if (*workPtr == NULL) {
        *workPtr = CreateTrialHouseWork(gsys);
    }
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseWorkDelete(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    TrialHouseWorkDelete(gsys, GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys)));
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHousePrepareParty(VM *vm, FieldScriptEnv *env) {
    TrialHouseWork **workPtr;

    FieldScriptEnv_GetScriptWork(env);
    workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    TrialHouse_SetBattleMode(*workPtr, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseCallTeamSelect(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    TrialHouseWork **workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));
    u16 mode = ScriptReadAny(vm, env);
    u16 battleBox = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    ScriptWork_CallEvent(work, CallTrialHouseTeamSelect(gsys, *workPtr, mode, battleBox, result));
    return TRUE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseSetTrainer(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    TrialHouseWork **workPtr;
    u16 mode;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));
    mode = ScriptReadAny(vm, env);
    result = ScriptReadVar(vm, env);
    *result = TrialHouse_LoadTrainer(gsys, *workPtr, mode);
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseMessageDisplay(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    TrialHouseWork **workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));
    u16 index = ScriptReadAny(vm, env);
    u16 actorId = ScriptReadAny(vm, env);

    ScriptWork_CallEvent(work, TrialHouse_CreateTrainerMessageEvent(gsys, *workPtr, index, actorId));
    return TRUE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseStartBattle(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(work, CallTrialHouseBattle(gsys, *GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys))));
    return TRUE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseSetDownloadMode(VM *vm, FieldScriptEnv *env) {
    TrialHouseWork **workPtr;

    FieldScriptEnv_GetScriptWork(env);
    workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    TrialHouse_SetSelectionFlag(*workPtr, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseSetBattleTestRank(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    u16 rank;

    FieldScriptEnv_GetScriptWork(env);
    gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    rank = ScriptReadAny(vm, env);
    RecordSetTrialHouseRank(getTrainerCardInfoBlkAddress(GameData_GetSaveControl(gameData)), rank);
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseGetBattleTestRank(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    result = ScriptReadVar(vm, env);
    *result = RecordGetTrialHouseRank(getTrainerCardInfoBlkAddress(GameData_GetSaveControl(gameData)));
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseDownloadExamination(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    TrialHouseWork **workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));

    ScriptWork_CallEvent(work, TrialHouse_CreateDeliveryTask(gsys, *workPtr, ScriptReadVar(vm, env)));
    return TRUE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseCalculationPointsStars(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    TrialHouseWork **workPtr;
    u16 *rank;
    u16 *points;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));
    rank = ScriptReadVar(vm, env);
    points = ScriptReadVar(vm, env);
    TrialHouseCalculationPointScore(gsys, *workPtr, rank, points);
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseGetExaminationType(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    TrialHouseWork **workPtr;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));
    result = ScriptReadVar(vm, env);
    *result = TrialHouse_GetDeliveryState(gsys, *workPtr);
    return FALSE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseSaveData(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    TrialHouseWork **workPtr = GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));

    ScriptWork_CallEvent(work, TrialHouse_CreateSaveTask(gsys, *workPtr, ScriptReadAny(vm, env)));
    return TRUE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseCallResults(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 downloaded;
    u16 playJingle;

    GetTrialHouseWorkPPtr(GSYS_GetGameData(gsys));
    downloaded = ScriptReadAny(vm, env);
    playJingle = ScriptReadAny(vm, env);
    ScriptWork_CallEvent(work, CallTrialHouseResults(gsys, downloaded, playJingle));
    return TRUE;
}

BOOL ScriptCommand_TrialHouse_TrialHouseGetRecordMask(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    result = ScriptReadVar(vm, env);
    *result = TrialHouse_GetRecordSlotsState(gsys);
    return FALSE;
}
