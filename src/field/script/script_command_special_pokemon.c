// Script commands 0x23B to 0x23D, which drive overlay 133's gimmick (gimmick_nuvema.c). The name is a guess
#include "types.h"
#include "field/gimmick/gimmick_nuvema.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/script/script.h"
#include "field/script/script_command_special_pokemon.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"

static void NuvemaGimmick_SetVisible(GameSystem *gsys);

BOOL ScriptCommand_SpecialPokemon_NuvemaGimmickSetVisible(VM *vm, FieldScriptEnv *env) {
    NuvemaGimmick_SetVisible(FieldScriptEnv_GetGameSystem(env));
    return FALSE;
}

BOOL ScriptCommand_SpecialPokemon_NuvemaGimmickPlay(VM *vm, FieldScriptEnv *env) {
    GimmickNuvema_PlayModel(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    return FALSE;
}

BOOL ScriptCommand_SpecialPokemon_NuvemaGimmickWaitAnim(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    ScriptWork_CallEvent(work, GimmickNuvema_CreateWaitEvent(FieldScriptEnv_GetGameSystem(env)));
    return TRUE;
}

static void NuvemaGimmick_SetVisible(GameSystem *gsys) {
    u32 *state = GimmickState_GetUserData(GameData_GetGimmickState(GSYS_GetGameData(gsys)), GIMMICK_NUVEMA);

    *state = TRUE;
}
