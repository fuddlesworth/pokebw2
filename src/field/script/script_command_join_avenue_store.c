// Script commands from the end of overlay 12: swapping the Join Avenue's overlays for its store, the Pokéstar
// Studios' level and the lens flare. The name is a guess after the first commands;
// ScriptCommand_JoinAvenueStore_JoinAvenueStoreStart, ScriptCommand_JoinAvenueStore_JoinAvenueStoreEnd and
// ScriptCommand_JoinAvenueStore_LensFlareRequest are swan's names (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/script/script.h"
#include "field/script/script_command_join_avenue_store.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_pokestar.h"

BOOL ScriptCommand_JoinAvenueStore_JoinAvenueStoreStart(VM *vm, FieldScriptEnv *env) {
    GFL_OvlUnload(OVERLAY_ID(59));
    GFL_OvlLoad(OVERLAY_ID(60));
    return FALSE;
}

BOOL ScriptCommand_JoinAvenueStore_JoinAvenueStoreEnd(VM *vm, FieldScriptEnv *env) {
    GFL_OvlUnload(OVERLAY_ID(60));
    GFL_OvlLoad(OVERLAY_ID(59));
    return FALSE;
}

BOOL ScriptCommand_JoinAvenueStore_PokestarGetLevel(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u32 level =
        PokewoodSave_GetLevelOfPoints(PokewoodSave_GetLevelPoints(PokewoodSave_Get(FieldScriptEnv_GetGameData(env))));

    if (level >= 5) {
        level = 0;
    }
    *result = level;
    return FALSE;
}

BOOL ScriptCommand_JoinAvenueStore_LensFlareRequest(VM *vm, FieldScriptEnv *env) {
    GameData_SetLensFlareRequested(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)), TRUE);
    return FALSE;
}
