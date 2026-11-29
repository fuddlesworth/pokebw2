#include "types.h"
#include "constants/items.h"
#include "constants/species.h"
#include "entralink/entralink_entree_scripts.h"
#include "entralink/funfest/funfest_event_funfest_mission.h"
#include "entralink/funfest/funfest_script_command_funfest.h"
#include "entralink/funfest_mission/funfest_mission_gimmick.h"
#include "field/actor/actor.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/event/event_map_change.h"
#include "field/script/script.h"
#include "struct_decls.h"
#include "system/game/game_data.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_event_sound.h"
#include "system/system_link_festival.h"

BOOL ScriptCommand_Funfest_FunfestBGMReturn(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    FunfestGimmick *gimmick = Field_GetFunfestGimmick(GSYS_GetField(gsys));
    LinkFestival *festival = GSYS_GetLinkFestival(gsys);
    u32 bgm;

    if (getStatusOfFunfestMission(festival) == 0) {
        return TRUE;
    }
    FunfestGimmick_EndMission(gimmick);
    bgm = LinkFestival_GetNormalChangeBGMID(festival);
    if (bgm != LINK_FESTIVAL_BGM_NO_CHANGE) {
        ScriptWork_CallEvent(scriptWork, EventBGMPlay_Create(gsys, bgm));
    }
    return TRUE;
}

BOOL ScriptCommand_Funfest_FunfestMissionBroadcast(VM *vm, FieldScriptEnv *env) {
    u8 type;
    u16 value;

    FieldScriptEnv_GetScriptWork(env);
    FieldScriptEnv_GetGameSystem(env);
    type = ScriptReadAny(vm, env);
    value = ScriptReadAny(vm, env);
    GameBeacon_BroadcastMission(type, value);
    return TRUE;
}

BOOL ScriptCommand_Funfest_FunfestActorDelete(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    u16 zoneId = GetScriptEnvZoneID(env);
    u8 actorIndex = GetActorUID(ScriptWork_GetParentActor(scriptWork)) - 0xec;
    FunfestGimmick *gimmick = Field_GetFunfestGimmick(field);

    if (!FunfestGimmick_IsCurrent(gimmick, 5)) {
        return TRUE;
    }
    DeleteFunfestActor(Field_GetFunfestGimmick(field), zoneId, actorIndex);
    return TRUE;
}

BOOL ScriptCommand_Funfest_FunfestGetGenericInfo(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    FunfestGimmick *gimmick = Field_GetFunfestGimmick(GSYS_GetField(gsys));
    u16 param = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    if (!FunfestGimmick_IsCurrent(gimmick, 5)) {
        *result = 0;
        return TRUE;
    }
    *result = GetActorUserParam(ScriptWork_GetParentActor(scriptWork), param);
    return TRUE;
}

BOOL ScriptCommand_Funfest_FunfestGetItemExchangeInfo(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    FunfestGimmick *gimmick = Field_GetFunfestGimmick(GSYS_GetField(gsys));
    u16 firstItemSlot = ScriptReadAny(vm, env);
    u16 secondItemSlot = ScriptReadAny(vm, env);
    u16 *out0 = ScriptReadVar(vm, env);
    u16 *out1 = ScriptReadVar(vm, env);

    if (!FunfestGimmick_IsCurrent(gimmick, 5)) {
        *out0 = *out1 = ITEM_POTION;
        return TRUE;
    }
    FunfestMissionGimmick_GetItemExchangeInfo(gimmick, ScriptWork_GetParentActor(scriptWork), firstItemSlot,
                                              secondItemSlot, out0, out1);
    return TRUE;
}

BOOL ScriptCommand_Funfest_FunfestGetItemSaleInfo(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    FunfestGimmick *gimmick = Field_GetFunfestGimmick(GSYS_GetField(gsys));
    u16 *out0 = ScriptReadVar(vm, env);
    u16 *out1 = ScriptReadVar(vm, env);

    if (!FunfestGimmick_IsCurrent(gimmick, 5)) {
        *out0 = ITEM_POTION;
        *out1 = 0x270f;
        return TRUE;
    }
    FunfestMissionGimmick_GetItemSaleInfo(gimmick, ScriptWork_GetParentActor(scriptWork), out0, out1);
    return TRUE;
}

BOOL ScriptCommand_Funfest_FunfestGetPokemonQuizInfo(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    FunfestGimmick *gimmick;
    u16 *out0;
    u16 *out1;
    u16 *out2;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gimmick = Field_GetFunfestGimmick(GSYS_GetField(gsys));
    out0 = ScriptReadVar(vm, env);
    out1 = ScriptReadVar(vm, env);
    out2 = ScriptReadVar(vm, env);

    if (!FunfestGimmick_IsCurrent(gimmick, 5)) {
        *out0 = 1;
        *out1 = *out2 = 0;
        return TRUE;
    }
    FunfestMissionGimmick_MakePokemonQuiz(gimmick, out0, out1, out2);
    return TRUE;
}

BOOL ScriptCommand_Funfest_FunfestGetPokemonQuizSpecies(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    FunfestGimmick *gimmick;
    u16 index;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gimmick = Field_GetFunfestGimmick(GSYS_GetField(gsys));
    index = ScriptReadAny(vm, env);
    result = ScriptReadVar(vm, env);

    if (!FunfestGimmick_IsCurrent(gimmick, 5)) {
        *result = SPECIES_PATRAT + index;
        return TRUE;
    }
    *result = FunfestMissionGimmick_GetQuizSpecies(gimmick, (u8)index);
    return TRUE;
}

BOOL ScriptCommand_Funfest_FunfestGetPokemonQuizBogusSpecies(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    FunfestGimmick *gimmick;
    u16 index;
    u16 *result;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gimmick = Field_GetFunfestGimmick(GSYS_GetField(gsys));
    index = ScriptReadAny(vm, env);
    result = ScriptReadVar(vm, env);

    if (!FunfestGimmick_IsCurrent(gimmick, 5)) {
        *result = SPECIES_PATRAT + index;
        return TRUE;
    }
    *result = FunfestMissionGimmick_GetQuizChoice(gimmick, (u8)index);
    return TRUE;
}

BOOL ScriptCommand_Funfest_IsFunfestMissionAvailable(VM *vm, FieldScriptEnv *env) {
    u16 *result;
    FunfestMissionConfig *missionCfg;

    result = ScriptReadVar(vm, env);
    missionCfg = GetFunfestMissionCfg(GSYS_GetLinkFestival(FieldScriptEnv_GetGameSystem(env)));
    if (isFunfestMissionAvailable(missionCfg)) {
        *result = 2;
    } else {
        *result = 0;
    }
    return FALSE;
}

BOOL ScriptCommand_Funfest_HasPassPower(VM *vm, FieldScriptEnv *env) {
    u16 *result;
    HighLinkSave *save;

    result = ScriptReadVar(vm, env);
    save = getHighLinkBlockAddress(GameData_GetSaveControl(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env))));
    if (HighLinkSave_GetPassPower(save, 0) != HIGH_LINK_POWER_NONE) {
        *result = 1;
    } else {
        *result = 0;
    }
    return FALSE;
}

BOOL ScriptCommand_Funfest_FunfestMissionStart(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(scriptWork, EventFunfestMission_Create(gsys));
    return TRUE;
}

BOOL ScriptCommand_Funfest_CallEntralinkWarpOut(VM *vm, FieldScriptEnv *env) {
    ScriptWork *scriptWork = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    ScriptWork_CallEvent(scriptWork, EventEntralinkWarp_CreateOut(gsys));
    return TRUE;
}
