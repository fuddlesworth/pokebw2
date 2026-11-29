#include "types.h"
#include "field/gimmick/gimmick_special_pokemon_gimmick.h"
#include "field/gimmick/gimmick_underground_ruins.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"

// Script plugin 16 (overlay 68), commands from 1000. The first three drive zone 565's gimmick (overlay 114), the
// others the gimmick of zones 53 and 614 (overlay 129)

typedef struct {
    Field *field;
} Plugin16WaitData;

static BOOL ScriptCommand_Plugin16_ShowRuinsModel(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    UndergroundRuins_ShowModel(gsys, ScriptReadAny(vm, env));
    return FALSE;
}

static BOOL ScriptCommand_Plugin16_SetRuinsAnimFrame(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    UndergroundRuins_SetAnimEnd(gsys, ScriptReadAny(vm, env));
    return FALSE;
}

static BOOL ScriptCommand_Plugin16_PlayRuinsAnim(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    UndergroundRuins_PlayAnim(gsys, ScriptReadAny(vm, env));
    return FALSE;
}

static BOOL ScriptCommand_Plugin16_CallFormEvent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event = SpecialPokemonGimmick_CallFormEvent(FieldScriptEnv_GetGameSystem(env));

    if (event == NULL) {
        return FALSE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static BOOL ScriptCommand_Plugin16_HideActor2(VM *vm, FieldScriptEnv *env) {
    SpecialPokemonGimmick_HideActor2(FieldScriptEnv_GetGameSystem(env));
    return FALSE;
}

static BOOL ScriptCommand_Plugin16_StartChase(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    FieldPlayer *player = Field_GetPlayer(field);

    SpecialPokemonGimmick_StartChase(field, ScriptReadAny(vm, env));
    return FALSE;
}

// Waits for SpecialPokemonGimmick_IsChaseDone to return TRUE
static GameEventReturnCode Plugin16_WaitChaseEvent(GameEvent *event, u32 *state, void *data) {
    Plugin16WaitData *wait = data;

    if (SpecialPokemonGimmick_IsChaseDone(wait->field) == TRUE) {
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static BOOL ScriptCommand_Plugin16_WaitChase(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, Plugin16_WaitChaseEvent, sizeof(Plugin16WaitData));
    Plugin16WaitData *wait = GameEvent_GetData(event);

    wait->field = field;
    if (event == NULL) {
        return FALSE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static BOOL ScriptCommand_Plugin16_DropActor(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    SpecialPokemonGimmick_DropActor(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    return FALSE;
}

const FieldScriptCommand PLUGIN_16_SCRIPT_COMMANDS[] = {
    ScriptCommand_Plugin16_ShowRuinsModel, ScriptCommand_Plugin16_SetRuinsAnimFrame,
    ScriptCommand_Plugin16_PlayRuinsAnim,  ScriptCommand_Plugin16_CallFormEvent,
    ScriptCommand_Plugin16_HideActor2,     ScriptCommand_Plugin16_StartChase,
    ScriptCommand_Plugin16_WaitChase,      ScriptCommand_Plugin16_DropActor,
    (FieldScriptCommand)0xFFFFFFFF,
};
