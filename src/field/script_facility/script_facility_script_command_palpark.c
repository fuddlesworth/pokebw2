// The ROM names this file scrcmd_palpark.c.
#include "types.h"
#include "app/multiboot_parent/multiboot_parent_data_convert_system.h"
#include "field/script/script.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_save_control.h"

// The script plugin of the Poké Transfer Lab (plugin 4), commands from 1000

enum {
    PALETTE_PARK_INFO_RESULT,
    PALETTE_PARK_INFO_HIGH_SCORE,
};

// Runs Poké Transfer, whose DS Download Play parent sends the game to the other system
static BOOL ScriptCommand_Palpark_CallMultibootParent(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    Field *field = GSYS_GetField(gsys);
    MBParentParam *param = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(MBParentParam), FALSE, "scrcmd_palpark.c", 68);

    param->startMenu = FALSE;
    param->gameData = gameData;
    ScriptWork_CallEvent(work, EventFieldSubprocessCall_CreateWithCallback(
                                   gsys, field, OVERLAY_ID(181), &MULTIBOOT_PARENT_PROC_FUNCTIONS, param, NULL, param));
    return TRUE;
}

// Sets a variable to the last Poké Transfer's result or the high score (PAL_PARK_INFO_*, a byte in the script)
static BOOL ScriptCommand_Palpark_GetInfo(VM *vm, FieldScriptEnv *env) {
    u8 info = VM_Read8(vm);
    u16 *var = ScriptReadVar(vm, env);
    TrainerGameInfoSave *gameInfo = getTrainerGameInfoAddress(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)));

    switch (info) {
    case PALETTE_PARK_INFO_RESULT:
        *var = TrainerGameInfo_GetPaletteParkResult(gameInfo);
        break;
    case PALETTE_PARK_INFO_HIGH_SCORE:
        *var = TrainerGameInfo_GetPaletteParkHighScore(gameInfo);
        break;
    }
    return FALSE;
}

const FieldScriptCommand PALETTE_PARK_SCRIPT_COMMANDS[] = {
    ScriptCommand_Palpark_CallMultibootParent,
    ScriptCommand_Palpark_GetInfo,
    (FieldScriptCommand)0xFFFFFFFF,
};
