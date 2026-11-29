#include "types.h"
#include "app/name_input/name_input_setup.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "field/gimmick/gimmick_plasma_frigate.h"
#include "field/gimmick/gimmick_plasma_frigate_lights.h"
#include "field/script/script.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_string_tool.h"

// The script plugin of the Plasma Frigate (plugin 12), commands from 1000. The first four drive the gimmick of zones
// 561 and 564 (overlay 117), the last three that of zones 553 and 563 (overlay 119)

// The frigate's passwords, one for each value of the player's ID modulo PASSWORD_COUNT
#define PASSWORD_COUNT 5u
#define PASSWORD_MAX_LENGTH 10

// The steps of the password event
enum {
    PASSWORD_STEP_NAME_ENTRY,
    PASSWORD_STEP_CHECK,
    PASSWORD_STEP_END,
};

typedef struct {
    GameSystem *gsys;
    GameData *gameData;
    TrainerGameInfoSave *gameInfo;
    PlayerInfo *playerInfo;
    Field *field;
    // Set to TRUE if the password entered is the player's
    u16 *result;
    NameEntryParam *nameEntry;
    u16 heapId;
} PlasmaFrigatePassword;

static GameEvent *PlasmaFrigate_CreatePasswordEvent(GameSystem *gsys, u16 *result);
static u8 PlasmaFrigate_GetPasswordIndex(PlayerInfo *playerInfo);

static BOOL ScriptCommand_PlasmaFrigate_PressSwitch(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameEvent *event = GimmickPlasmaFrigate_CallSwitchEvent(gsys, VM_Read16(vm));

    if (event == NULL) {
        return FALSE;
    }
    ScriptWork_CallEvent(data, event);
    return TRUE;
}

static BOOL ScriptCommand_PlasmaFrigate_SetLightsState(VM *vm, FieldScriptEnv *env) {
    u16 index;
    GameSystem *gsys;

    gsys = FieldScriptEnv_GetGameSystem(env);
    index = VM_Read16(vm);
    GimmickPlasmaFrigate_SetLightsState(gsys, index, ScriptReadAny(vm, env) != TRUE);
    return FALSE;
}

static BOOL ScriptCommand_PlasmaFrigate_PlayGroupASecond(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    GimmickPlasmaFrigate_CallPlayGroupASecond(gsys, VM_Read16(vm));
    return FALSE;
}

static BOOL ScriptCommand_PlasmaFrigate_PlayGroupBSecond(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    GimmickPlasmaFrigate_CallPlayGroupBSecond(gsys, VM_Read16(vm));
    return FALSE;
}

// Lets the player enter a password, and sets a variable to whether it is the player's
static BOOL ScriptCommand_PlasmaFrigate_EnterPassword(VM *vm, FieldScriptEnv *env) {
    ScriptWork *data = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameEvent *event = PlasmaFrigate_CreatePasswordEvent(gsys, ScriptReadVar(vm, env));

    if (event == NULL) {
        return FALSE;
    }
    ScriptWork_CallEvent(data, event);
    return TRUE;
}

// Sets a variable to which of the passwords is the player's
static BOOL ScriptCommand_PlasmaFrigate_GetPasswordIndex(VM *vm, FieldScriptEnv *env) {
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env)));
    u16 *var = ScriptReadVar(vm, env);

    *var = PlasmaFrigate_GetPasswordIndex(playerInfo);
    return FALSE;
}

static BOOL ScriptCommand_PlasmaFrigate_SetSwitchLightState(VM *vm, FieldScriptEnv *env) {
    u16 index;
    GameSystem *gsys;

    gsys = FieldScriptEnv_GetGameSystem(env);
    index = VM_Read16(vm);
    PlasmaFrigateLights_ShowSwitchState(gsys, index, ScriptReadAny(vm, env) != 0);
    return FALSE;
}

static BOOL ScriptCommand_PlasmaFrigate_PlaySwitchAnim(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    PlasmaFrigateLights_PlaySwitchAnim(gsys, VM_Read16(vm));
    return FALSE;
}

static BOOL ScriptCommand_PlasmaFrigate_PlaySwitchLightAnim(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);

    PlasmaFrigateLights_PlayLightAnim(gsys, VM_Read16(vm));
    return FALSE;
}

static void PlasmaFrigate_CheckPassword(PlasmaFrigatePassword *work, NameEntryParam *nameEntry);
static GameEventReturnCode PlasmaFrigate_PasswordEvent(GameEvent *event, u32 *state, void *data);

static GameEvent *PlasmaFrigate_CreatePasswordEvent(GameSystem *gsys, u16 *result) {
    GameEvent *event = GameEvent_Create(gsys, NULL, PlasmaFrigate_PasswordEvent, sizeof(PlasmaFrigatePassword));
    PlasmaFrigatePassword *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->field = GSYS_GetField(gsys);
    work->result = result;
    work->heapId = HEAPID_GAME_EVENT;
    work->gameInfo = getTrainerGameInfoAddress(GameData_GetSaveControl(work->gameData));
    work->playerInfo = GetGameDataPlayerInfo(work->gameData);
    work->nameEntry =
        setupNameEntry(HEAPID_GAME_EVENT, NAME_ENTRY_PLASMA_PASSWORD, 0, 0, PASSWORD_MAX_LENGTH, NULL, work->gameInfo);
    return event;
}

static GameEventReturnCode PlasmaFrigate_PasswordEvent(GameEvent *event, u32 *state, void *data) {
    PlasmaFrigatePassword *work = data;

    switch (*state) {
    case PASSWORD_STEP_NAME_ENTRY:
        GameEvent_ChainNext(event, EventFieldSubprocessTransition_Create(work->gsys, work->field, OVERLAY_ID(280),
                                                                         &NAME_ENTRY_PROC_FUNCTIONS, work->nameEntry));
        (*state)++;
        break;
    case PASSWORD_STEP_CHECK:
        PlasmaFrigate_CheckPassword(work, work->nameEntry);
        NameEntryParam_Free(work->nameEntry);
        (*state)++;
        break;
    case PASSWORD_STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static void PlasmaFrigate_CheckPassword(PlasmaFrigatePassword *work, NameEntryParam *nameEntry) {
    StringBuf *password;
    MessageData *messageData;

    if (work->result == NULL) {
        return;
    }
    if (NameEntryParam_IsCanceled(nameEntry) == TRUE) {
        *work->result = FALSE;
        return;
    }
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PLASMA_FRIGATE, work->heapId);
    password = GFL_MessageDataLoadStringBufferNew(messageData, PlasmaFrigate_GetPasswordIndex(work->playerInfo));
    if (GFL_StringBufCmpIgnoreAccents(nameEntry->name, password) == TRUE) {
        *work->result = TRUE;
    } else {
        *work->result = FALSE;
    }
    GFL_StringBufFree(password);
    GFL_MessageDataFree(messageData);
}

static u8 PlasmaFrigate_GetPasswordIndex(PlayerInfo *playerInfo) {
    return (u8)getIDAsUInt(playerInfo) % PASSWORD_COUNT;
}

const FieldScriptCommand PLASMA_FRIGATE_SCRIPT_COMMANDS[] = {
    ScriptCommand_PlasmaFrigate_PressSwitch,         ScriptCommand_PlasmaFrigate_SetLightsState,
    ScriptCommand_PlasmaFrigate_PlayGroupASecond,    ScriptCommand_PlasmaFrigate_PlayGroupBSecond,
    ScriptCommand_PlasmaFrigate_EnterPassword,       ScriptCommand_PlasmaFrigate_GetPasswordIndex,
    ScriptCommand_PlasmaFrigate_SetSwitchLightState, ScriptCommand_PlasmaFrigate_PlaySwitchAnim,
    ScriptCommand_PlasmaFrigate_PlaySwitchLightAnim, (FieldScriptCommand)0xFFFFFFFF,
};
