// The script commands of the message windows: the system, money, info, sign and checker windows, the balloons over
// actors and Trainers, the numbered windows, and the loading and formatting of the script's messages. The ROM has no
// name for the file; scrcmd_msg.c is descriptive. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Additional helper and table names, and command 0x230's, are our descriptive guesses.
#include "types.h"
#include "constants/arc.h"
#include "constants/field_script.h"
#include "constants/script_text_banks.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/event/event_trainer_eye.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/menu/menu_talk_message_window.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "field/script/script_command_message.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/mi.h"
#include "nnsys/g3d.h"
#include "pml/pml_trainer_tool.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/system_link_festival.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "text/script/global_common.h"

// The rows of the system and info windows at the top and the bottom of the screen
#define MESSAGE_WINDOW_ROW_TOP 1
#define MESSAGE_WINDOW_ROW_BOTTOM 0x13

static StringBuf *setupFormattedTextBuffer(FieldScriptEnv *env, StringBuf *dest, u32 fileNo, u32 messageId);
static StringBuf *LoadFieldScriptMessage(FieldScriptEnv *env, u32 fileNo, u32 messageId);

// The up axis the balloon's offset is computed against
static const VecFx32 ACTOR_MESSAGE_WINDOW_CALCULATION_AXIS_Y = { 0, FX32_ONE, 0 };

// The offset of a balloon from its actor, by the half of the screen the actor is in and the column of the screen
// clang-format off
static const VecFx32 ACTOR_MESSAGE_WINDOW_ORIGIN_OFFSET_TABLE[2][4] = {
    {
        {0, FX32_CONST(16), FX32_CONST(-8)},
        {FX32_CONST(-8), FX32_CONST(12), FX32_CONST(-8)},
        {FX32_CONST(8), FX32_CONST(12), FX32_CONST(-8)},
        {0, FX32_CONST(16), FX32_CONST(-8)},
    },
    {
        {0, FX32_CONST(12), FX32_CONST(-8)},
        {FX32_CONST(-8), FX32_CONST(12), FX32_CONST(-8)},
        {FX32_CONST(8), FX32_CONST(12), FX32_CONST(-8)},
        {0, FX32_CONST(12), FX32_CONST(8)},
    },
};

// clang-format on

// Opens the system message window at the top or the bottom of the screen, or for MESSAGE_WINDOW_POSITION_AUTO on the
// side of the balloon over an actor
static void SystemMessageWindow_Open(FieldScriptEnv *env, u8 pos) {
    ScriptFieldWork *fieldWork;
    MessageData *messageData;
    FieldMessageWindow *window;
    u32 row = MESSAGE_WINDOW_ROW_TOP;

    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_SYSTEM_MESSAGE)) {
        MessageBGPrinter_ClearInfoSystemWindow(getMapDisplayInfoPtr(env));
        return;
    }
    fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    messageData = GetFieldScriptMessageData(env);
    if (pos != MESSAGE_WINDOW_POSITION_TOP) {
        if (pos == MESSAGE_WINDOW_POSITION_BOTTOM) {
            row = MESSAGE_WINDOW_ROW_BOTTOM;
        } else if (pos == MESSAGE_WINDOW_POSITION_AUTO) {
            switch (ActorMessageWindow_GetPositionActual(env)) {
            case MESSAGE_WINDOW_POSITION_TOP:
            case MESSAGE_WINDOW_POSITION_TOP_LEFT:
            case MESSAGE_WINDOW_POSITION_TOP_RIGHT:
                pos = MESSAGE_WINDOW_POSITION_TOP;
                break;
            case MESSAGE_WINDOW_POSITION_BOTTOM:
            case MESSAGE_WINDOW_POSITION_BOTTOM_LEFT:
            case MESSAGE_WINDOW_POSITION_BOTTOM_RIGHT:
                row = MESSAGE_WINDOW_ROW_BOTTOM;
                pos = MESSAGE_WINDOW_POSITION_BOTTOM;
                break;
            // A position past the balloons', at the bottom as any other
            case 7:
                row = MESSAGE_WINDOW_ROW_BOTTOM;
                pos = MESSAGE_WINDOW_POSITION_BOTTOM;
                break;
            default:
                row = MESSAGE_WINDOW_ROW_BOTTOM;
                pos = MESSAGE_WINDOW_POSITION_BOTTOM;
                break;
            }
        } else {
            row = MESSAGE_WINDOW_ROW_BOTTOM;
            pos = MESSAGE_WINDOW_POSITION_BOTTOM;
        }
    }
    window = MessageBGPrinter_CreateInfoSystemWindow(fieldWork->messageBGSystem, messageData, row);
    ActorMessageWindow_SetPositionActual(env, pos);
    setMapDisplayInfoPtr(env, window);
    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_SYSTEM_MESSAGE);
}

static void SystemMessageWindow_Close(FieldScriptEnv *env) {
    WaitIcon *icon;

    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_SYSTEM_MESSAGE)) {
        MessageBGPrinter_DeleteInfoSystemWindow(getMapDisplayInfoPtr(env));
        icon = GetSpecialMessageIconPtr(env);
        if (icon != NULL) {
            WaitIcon_Free(icon);
            SetSpecialMessageIconPtr(env, NULL);
        }
        setMapDisplayInfoPtr(env, NULL);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_SYSTEM_MESSAGE);
    }
}

static BOOL ScriptNative_SystemMessageWindowWait(VM *vm, void *env) {
    if (MessageBGPrinter_InfoSystemWindowMain(getMapDisplayInfoPtr(env)) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_Message_SystemMessage(VM *vm, FieldScriptEnv *env) {
    FieldScriptEnv_GetScriptWork(env);
    u16 messageId = ScriptReadAny(vm, env);
    StringBuf *stringBuffer;

    SystemMessageWindow_Open(env, VM_Read16(vm));
    stringBuffer = LoadFieldScriptMessage(env, MSGFILE_SCRIPT, messageId);
    MessageBGPrinter_InfoSystemWindowPrintString(getMapDisplayInfoPtr(env), 0, 0, stringBuffer);
    VM_SetNativeCallback(vm, ScriptNative_SystemMessageWindowWait);
    return TRUE;
}

BOOL ScriptCommand_Message_SystemMessageAsync(VM *vm, FieldScriptEnv *env) {
    StringBuf *stringBuffer = ScriptWork_GetMainStringBuf(FieldScriptEnv_GetScriptWork(env));
    u16 messageId = ScriptReadAny(vm, env);
    FieldMessageWindow *window;

    SystemMessageWindow_Open(env, VM_Read16(vm));
    LoadFieldScriptMessage(env, MSGFILE_SCRIPT, messageId);
    window = getMapDisplayInfoPtr(env);
    MessageBGPrinter_ClearInfoSystemWindow(window);
    MessageBGPrinter_InfoSystemWindowPrintStringNow(window, 0, 0, stringBuffer);
    return FALSE;
}

BOOL ScriptCommand_Message_MessageSetLoadingSpinner(VM *vm, FieldScriptEnv *env) {
    HeapID heapId = Field_GetHeapID(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    u16 hide = ScriptReadAny(vm, env);
    WaitIcon *icon;
    BmpWindow *window;

    if (!FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_SYSTEM_MESSAGE)) {
        return FALSE;
    }
    icon = GetSpecialMessageIconPtr(env);
    if (icon != NULL) {
        WaitIcon_Free(icon);
        SetSpecialMessageIconPtr(env, NULL);
    }
    if (hide == 0) {
        window = MessageBGPrinter_GetInfoSystemWindowBmpWindow(getMapDisplayInfoPtr(env));
        SetSpecialMessageIconPtr(env, WaitIcon_Create(GFL_VBlankGetTCBManager(), window, 0xf, 0x10, heapId));
    }
    return FALSE;
}

BOOL ScriptCommand_Message_SystemMessageClose(VM *vm, FieldScriptEnv *env) {
    SystemMessageWindow_Close(env);
    return FALSE;
}

BOOL FieldScriptSubEventFinish_SystemMessage(FinishScriptSubEventsWork *work, u32 *state) {
    SystemMessageWindow_Close(work->env);
    return TRUE;
}

BOOL ScriptCommand_Message_MoneyWindowDisplay(VM *vm, FieldScriptEnv *env) {
    u16 x = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    GameData_GetPlayerState(gameData);
    Field *field = GSYS_GetField(gsys);
    FieldMessageBG *messageBGSystem = Field_GetMessageBGSystem(field);
    MoneyWindow *moneyWindow = Field_GetMoneyWindow(field);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    StringBuf *text = ScriptWork_GetAltStringBuf(work);
    HeapID heapId = Field_GetHeapID(field);
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_COMMON, heapId);
    StringBuf *stringBuffer = GFL_StringBufCreate(0x80, heapId);
    u32 cash = getCash(getTrainerCardDataBlkAddress(gameData));

    if (moneyWindow != NULL) {
        MessageBGPrinter_DeleteMessageWindow(moneyWindow);
    }
    moneyWindow = FieldMessageBG_CreateMoneyWindow(messageBGSystem, messageData, x - 9, y, 9, 2);
    Field_SetMoneyWindow(field, moneyWindow);
    WordSetNumber(wordSet, 2, cash, 7, 1, TRUE);
    GFL_MessageDataLoadStringBuffer(messageData, GlobalCommon_Text_Empty_2, text);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, text);
    MessageBGPrinter_MessageWindowPrintString(moneyWindow, 0, 0, stringBuffer);
    GFL_StringBufFree(stringBuffer);
    GFL_MessageDataFree(messageData);
    return FALSE;
}

BOOL ScriptCommand_Message_MoneyWindowUpdate(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = GSYS_GetGameData(gsys);
    GameData_GetPlayerState(gameData);
    Field *field = GSYS_GetField(gsys);
    MoneyWindow *moneyWindow = Field_GetMoneyWindow(field);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    StringBuf *text = ScriptWork_GetAltStringBuf(work);
    HeapID heapId = Field_GetHeapID(field);
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_COMMON, heapId);
    StringBuf *stringBuffer = GFL_StringBufCreate(0x80, heapId);

    WordSetNumber(wordSet, 2, getCash(getTrainerCardDataBlkAddress(gameData)), 7, 1, TRUE);
    GFL_MessageDataLoadStringBuffer(messageData, GlobalCommon_Text_Empty_2, text);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, text);
    MessageBGPrinter_ClearMessageWindow(moneyWindow);
    MessageBGPrinter_MessageWindowPrintString(moneyWindow, 0, 0, stringBuffer);
    GFL_StringBufFree(stringBuffer);
    GFL_MessageDataFree(messageData);
    return FALSE;
}

BOOL ScriptCommand_Message_MoneyWindowClose(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    MoneyWindow *moneyWindow = Field_GetMoneyWindow(field);

    if (moneyWindow != NULL) {
        MessageBGPrinter_DeleteMessageWindow(moneyWindow);
        Field_SetMoneyWindow(field, NULL);
    }
    return FALSE;
}

// The offset of a balloon over an actor at pos, by where on the screen the actor is. The field camera is passed along
// from GetAttachmentOffset but not used
static void ActorMessageWindow_CalculationAttachmentOffsetDynamic(const VecFx32 *pos, VecFx32 *offset,
                                                                  G3DCamera *g3dCamera, FieldCamera *camera) {
    VecFx32 world = *pos;
    VecFx32 dir;
    VecFx32 flatDirection;
    VecFx32 side;
    VecFx32 up;
    VecFx32 camPos;
    VecFx32 target;
    int x;
    int y;
    u32 tileX;
    u32 column;

    GFL_G3DCameraFlush(g3dCamera);
    GFL_G3DCameraGetLookatTarget(g3dCamera, &target);
    GFL_G3DCameraGetLookatPosition(g3dCamera, &camPos);
    VEC_Subtract(&target, &camPos, &dir);
    flatDirection = dir;
    flatDirection.y = 0;
    VEC_Normalize(&flatDirection, &flatDirection);
    VEC_CrossProduct(&flatDirection, &ACTOR_MESSAGE_WINDOW_CALCULATION_AXIS_Y, &side);
    VEC_CrossProduct(&dir, &side, &up);
    VEC_Normalize(&up, &up);
    world.x += up.x;
    world.y += up.y;
    world.z += up.z;
    NNS_G3dWorldPosToScrPos(&world, &x, &y);
    tileX = (u32)x / 8;
    if (tileX < 10) {
        column = 0;
    } else if (tileX >= 10 && tileX <= 15) {
        column = 1;
    } else if (tileX >= 16 && tileX < 22) {
        column = 2;
    } else {
        column = 3;
    }
    // y becomes the half of the screen, in rows of 12 tiles
    y = (u32)y / 8 / 12;
    if (column < 4 && (u32)y < 2) {
        *offset = ACTOR_MESSAGE_WINDOW_ORIGIN_OFFSET_TABLE[y][column];
    } else {
        VecFx32 zero = { 0, 0, 0 };

        *offset = zero;
    }
}

// Turns vec from the camera's space to the world's
static void ActorMessageWindow_MulVecInvCameraRot(VecFx32 *vec, G3DCamera *camera) {
    VecFx32 camPos;
    VecFx32 camUp;
    VecFx32 target;
    MtxFx43 lookAt;
    MtxFx33 rot;

    GFL_G3DCameraGetLookatPosition(camera, &camPos);
    GFL_G3DCameraGetLookatUpVector(camera, &camUp);
    GFL_G3DCameraGetLookatTarget(camera, &target);
    MTX_LookAt(&camPos, &camUp, &target, &lookAt);
    MI_Copy36B(&lookAt, &rot);
    MTX_Inverse33(&rot, &rot);
    MTX_MultVec33(vec, &rot, vec);
}

static void ActorMessageWindow_GetAttachmentOffset(const VecFx32 *pos, VecFx32 *offset, G3DCamera *g3dCamera,
                                                   FieldCamera *camera, u8 windowPosition) {
    u32 column = 0;
    u32 half = 0;

    switch (windowPosition) {
    case MESSAGE_WINDOW_POSITION_TOP_LEFT:
        column = 1;
        break;
    case MESSAGE_WINDOW_POSITION_BOTTOM_LEFT:
        column = 1;
        half = 1;
        break;
    case MESSAGE_WINDOW_POSITION_TOP_RIGHT:
        column = 2;
        break;
    case MESSAGE_WINDOW_POSITION_BOTTOM_RIGHT:
        column = 2;
        half = 1;
        break;
    case MESSAGE_WINDOW_POSITION_AUTO:
    case MESSAGE_WINDOW_POSITION_TOP:
    case MESSAGE_WINDOW_POSITION_BOTTOM:
        ActorMessageWindow_CalculationAttachmentOffsetDynamic(pos, offset, g3dCamera, camera);
        ActorMessageWindow_MulVecInvCameraRot(offset, g3dCamera);
        return;
    }
    *offset = ACTOR_MESSAGE_WINDOW_ORIGIN_OFFSET_TABLE[half][column];
    ActorMessageWindow_MulVecInvCameraRot(offset, g3dCamera);
}

void ActorMessageWindow_GetBalloonOffset(const VecFx32 *pos, VecFx32 *offset, G3DCamera *g3dCamera, FieldCamera *camera,
                                         u8 windowPosition) {
    ActorMessageWindow_GetAttachmentOffset(pos, offset, g3dCamera, camera, windowPosition);
}

// The balloon (ACTOR_MSG_WIN_) and the side of its tail (TALKMSG_WIN_TAIL_) of a position
void ActorMessageWindow_GetBalloonTailParams(u32 windowPosition, u32 *type, u32 *tail) {
    *type = ACTOR_MESSAGE_WINDOW_TOP;
    *tail = TALKMSG_WINDOW_TAIL_NONE;
    switch (windowPosition) {
    case MESSAGE_WINDOW_POSITION_TOP_LEFT:
        *tail = TALKMSG_WINDOW_TAIL_BOTTOM_LEFT;
        break;
    case MESSAGE_WINDOW_POSITION_BOTTOM_LEFT:
        *type = ACTOR_MESSAGE_WINDOW_BOTTOM;
        *tail = TALKMSG_WINDOW_TAIL_TOP_LEFT;
        break;
    case MESSAGE_WINDOW_POSITION_TOP_RIGHT:
        *tail = TALKMSG_WINDOW_TAIL_BOTTOM_RIGHT;
        break;
    case MESSAGE_WINDOW_POSITION_BOTTOM_RIGHT:
        *type = ACTOR_MESSAGE_WINDOW_BOTTOM;
        *tail = TALKMSG_WINDOW_TAIL_TOP_RIGHT;
        break;
    case MESSAGE_WINDOW_POSITION_BOTTOM:
        *type = ACTOR_MESSAGE_WINDOW_BOTTOM;
        break;
    case MESSAGE_WINDOW_POSITION_AUTO:
        *type = ACTOR_MESSAGE_WINDOW_BOTTOM;
        *tail = TALKMSG_WINDOW_TAIL_BOTTOM;
        break;
    }
}

u8 ActorMessageWindow_CalculationWindowPositionAuto(FieldActor *player, const VecFx32 *pos) {
    VecFx32 playerPosition;
    u8 windowPosition = MESSAGE_WINDOW_POSITION_BOTTOM;

    CopyActorWPosition(player, &playerPosition);
    if (pos->z < playerPosition.z) {
        windowPosition = MESSAGE_WINDOW_POSITION_TOP;
    }
    return windowPosition;
}

static BOOL ScriptNative_ActorMessageWindowWaitClosed(VM *vm, void *env) {
    if (MessageBGPrinter_WaitTalkWindowClose(getMapDisplayInfoPtr(env)) == TRUE) {
        setMapDisplayInfoPtr(env, NULL);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_ACTOR_MESSAGE);
        return TRUE;
    }
    return FALSE;
}

static void ActorMessageWindow_CloseAsync(VM *vm, FieldScriptEnv *env) {
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_ACTOR_MESSAGE)) {
        MessageBGPrinter_DeleteTalkWindow(getMapDisplayInfoPtr(env));
        VM_SetNativeCallback(vm, ScriptNative_ActorMessageWindowWaitClosed);
    }
}

static void ActorMessageWindow_CloseImmediate(FieldScriptEnv *env) {
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_ACTOR_MESSAGE)) {
        MessageBGPrinter_ClearTalkWindow(getMapDisplayInfoPtr(env));
        setMapDisplayInfoPtr(env, NULL);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_ACTOR_MESSAGE);
    }
}

static void ActorMessageWindow_CreateWindow(FieldScriptEnv *env, FieldMessageBG *messageBGSystem, u32 type,
                                            const VecFx32 *pos, StringBuf *stringBuffer, u32 frameType, u32 tail) {
    setMapDisplayInfoPtr(env,
                         ActorMessageWindow_CheckAndCreate(messageBGSystem, type, pos, stringBuffer, frameType, tail));
    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_ACTOR_MESSAGE);
}

// Moves the balloon with its actor. force recomputes the offset even when the actor hasn't moved
static void ActorMessageWindow_CalculationAttachmentPosition(FieldScriptEnv *env, BOOL force) {
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    ScriptActorWork *actorWork = GetFieldScriptActorWork(env);
    FieldActor *actor = FindFieldActor(mmSystem, actorWork->actorId);
    VecFx32 pos;
    FieldCamera *camera;
    G3DCamera *g3dCamera;

    if (actor != NULL) {
        GetActorFaceDirection(actor);
        CopyActorWPosition(actor, &pos);
        if (force == TRUE || pos.x != actorWork->actorPosition.x || pos.y != actorWork->actorPosition.y ||
            pos.z != actorWork->actorPosition.z) {
            actorWork->actorPosition = pos;
            camera = Field_GetCameraSystem(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
            g3dCamera = FieldCamera_GetG3DCamera(camera);
            ActorMessageWindow_GetAttachmentOffset(&actorWork->actorPosition, &actorWork->offset, g3dCamera, camera,
                                                   ActorMessageWindow_GetPosition(env));
        }
        actorWork->pos.x = actorWork->actorPosition.x + actorWork->offset.x;
        actorWork->pos.y = actorWork->actorPosition.y + actorWork->offset.y;
        actorWork->pos.z = actorWork->actorPosition.z + actorWork->offset.z;
    }
}

// Shows strbuf in a balloon over the actor, at pos, or where CalcWinPosAuto puts it for MESSAGE_WINDOW_POSITION_AUTO
static BOOL SetupActorMessageWindow(FieldScriptEnv *env, StringBuf *stringBuffer, u16 actorId, u16 pos, u32 frameType) {
    u16 windowPosition = pos;
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    MMSystem *mmSystem = GetScriptEnvActorSystem(env);
    FieldActor *player = FindFieldActor(mmSystem, ACTOR_UID_PLAYER);
    FieldActor *actor = FindFieldActor(mmSystem, actorId);
    ScriptActorWork *actorWork;
    VecFx32 actorPosition;
    u32 type;
    u32 tail;

    if (actor == NULL) {
        return FALSE;
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_ACTOR_MESSAGE)) {
        MessageBGPrinter_TalkWindowPrintString(getMapDisplayInfoPtr(env), stringBuffer);
    } else {
        actorWork = GetFieldScriptActorWork(env);
        MI_CpuFill8(actorWork, 0, sizeof(ScriptActorWork));
        actorWork->actorId = actorId;
        if (pos == MESSAGE_WINDOW_POSITION_AUTO) {
            CopyActorWPosition(actor, &actorPosition);
            windowPosition = ActorMessageWindow_CalculationWindowPositionAuto(player, &actorPosition);
        }
        ActorMessageWindow_GetBalloonTailParams(windowPosition, &type, &tail);
        actorWork->windowType = type;
        ActorMessageWindow_SetPositionActual(env, windowPosition);
        ActorMessageWindow_SetPosition(env, pos);
        ActorMessageWindow_CalculationAttachmentPosition(env, TRUE);
        ActorMessageWindow_CreateWindow(env, fieldWork->messageBGSystem, type, &actorWork->pos, stringBuffer, frameType,
                                        tail);
    }
    return TRUE;
}

static BOOL ScriptNative_ActorMessageWindowWait(VM *vm, void *env) {
    ActorMessageWindow *messageWindow = getMapDisplayInfoPtr(env);

    ActorMessageWindow_CalculationAttachmentPosition(env, FALSE);
    return MessageBGPrinter_TalkWindowMain(messageWindow) == TRUE;
}

BOOL CallFieldActorMessageDisplayStringBuf(VM *vm, FieldScriptEnv *env, StringBuf *message, u16 actorId, u16 pos,
                                           u32 frameType) {
    if (SetupActorMessageWindow(env, message, actorId, pos, frameType) == TRUE) {
        VM_SetNativeCallback(vm, ScriptNative_ActorMessageWindowWait);
        return TRUE;
    }
    return FALSE;
}

static BOOL CallFieldActorMessageDisplay(VM *vm, FieldScriptEnv *env, u16 fileNo, u16 messageId, u16 actorId, u16 pos,
                                         u32 frameType) {
    if (SetupActorMessageWindow(env, LoadFieldScriptMessage(env, fileNo, messageId), actorId, pos, frameType) == TRUE) {
        VM_SetNativeCallback(vm, ScriptNative_ActorMessageWindowWait);
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_Message_ActorMessage(VM *vm, FieldScriptEnv *env) {
    u16 fileNo = ScriptReadAny(vm, env);
    u16 messageId = ScriptReadAny(vm, env);
    u16 actorId = ScriptReadAny(vm, env);
    u16 pos = ScriptReadAny(vm, env);
    u16 frameType = ScriptReadAny(vm, env);

    return CallFieldActorMessageDisplay(vm, env, fileNo, messageId, actorId, pos, frameType);
}

BOOL ScriptCommand_Message_ParentActorMessage(VM *vm, FieldScriptEnv *env) {
    FieldActor *actor = ScriptWork_GetParentActor(FieldScriptEnv_GetScriptWork(env));
    u16 fileNo = ScriptReadAny(vm, env);
    u16 messageId = ScriptReadAny(vm, env);
    u16 pos = ScriptReadAny(vm, env);
    u16 frameType = ScriptReadAny(vm, env);

    if (actor == NULL) {
        return TRUE;
    }
    return CallFieldActorMessageDisplay(vm, env, fileNo, messageId, (u8)GetActorUID(actor), pos, frameType);
}

// Shows the first or the second message
static BOOL CallFieldActorMessageDisplaySelect(VM *vm, FieldScriptEnv *env, u8 second) {
    // A message file, which the command ignores
    ScriptReadAny(vm, env);
    u16 messageId = ScriptReadAny(vm, env);
    u16 secondMessageId = ScriptReadAny(vm, env);
    u16 actorId = ScriptReadAny(vm, env);
    u16 pos = ScriptReadAny(vm, env);
    u16 frameType = ScriptReadAny(vm, env);

    if (second) {
        messageId = secondMessageId;
    }
    return CallFieldActorMessageDisplay(vm, env, MSGFILE_SCRIPT, messageId, actorId, pos, frameType);
}

BOOL ScriptCommand_Message_FunfestDisplaySalesmanMessage(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u32 count = FunfestGimmick_IsOnSale(Field_GetFunfestGimmick(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))));
    u16 actorId = ScriptWork_ResolveHybridValue(work, FieldScriptEnv_GetGameData(env), 0x8011);
    u16 messageId = ScriptReadAny(vm, env);
    u16 step = ScriptReadAny(vm, env);
    u16 pos = ScriptReadAny(vm, env);

    messageId += count * step;
    return CallFieldActorMessageDisplay(vm, env, MSGFILE_SCRIPT, messageId, actorId, pos, TALKMSG_WINDOW_FRAME_NORMAL);
}

BOOL ScriptCommand_Message_ActorMessageGendered(VM *vm, FieldScriptEnv *env) {
    PlayerState *playerState = GameData_GetPlayerState(FieldScriptEnv_GetGameData(env));

    return CallFieldActorMessageDisplaySelect(vm, env, getTrainerGender(&playerState->playerInfo) != 0);
}

BOOL ScriptCommand_Message_ActorMessageVersioned(VM *vm, FieldScriptEnv *env) {
#ifdef BLACK2
    return CallFieldActorMessageDisplaySelect(vm, env, TRUE);
#else
    return CallFieldActorMessageDisplaySelect(vm, env, FALSE);
#endif
}

BOOL ScriptCommand_Message_ActorMessageClose(VM *vm, FieldScriptEnv *env) {
    ActorMessageWindow_CloseAsync(vm, env);
    return TRUE;
}

BOOL FieldScriptSubEventFinish_ActorMessage(FinishScriptSubEventsWork *work, u32 *state) {
    ActorMessageWindow_CloseImmediate(work->env);
    return TRUE;
}

BOOL ScriptCommand_Message_TrainerSayMessage(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);
    u16 trainerId = ScriptReadAny(vm, env);
    u16 messageType = ScriptReadAny(vm, env);
    u16 actorId = ScriptReadAny(vm, env);
    u16 scriptId = FieldActor_GetSCRID(ScriptWork_GetParentActor(work));
    StringBuf *stringBuffer = ScriptWork_GetMainStringBuf(work);
    ScriptActorWork *actorWork;
    FieldPlayer *player;
    MMSystem *mmSystem;
    FieldActor *playerActor;
    VecFx32 actorPosition;
    u8 windowPosition;
    u16 type;

    if (scriptId == SCRID_SPECIAL_TRAINER) {
        trainerId += 0x500;
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_ACTOR_MESSAGE)) {
        return TRUE;
    }
    TrainerMessage_Load(trainerId, messageType, stringBuffer, FieldScriptEnv_GetHeapID(env));
    if (FindFieldActor(GetScriptEnvActorSystem(env), actorId) == NULL) {
        actorId = ACTOR_UID_PLAYER;
    }
    actorWork = GetFieldScriptActorWork(env);
    type = ACTOR_MESSAGE_WINDOW_TOP;
    MI_CpuFill8(actorWork, 0, sizeof(ScriptActorWork));
    actorWork->actorId = actorId;
    player = Field_GetPlayer(fieldWork->field);
    mmSystem = GetScriptEnvActorSystem(env);
    playerActor = FieldPlayer_GetActor(player);
    CopyActorWPosition(FindFieldActor(mmSystem, actorWork->actorId), &actorPosition);
    windowPosition = ActorMessageWindow_CalculationWindowPositionAuto(playerActor, &actorPosition);
    if (windowPosition != MESSAGE_WINDOW_POSITION_TOP) {
        type = ACTOR_MESSAGE_WINDOW_BOTTOM;
    }
    actorWork->windowType = type;
    ActorMessageWindow_CalculationAttachmentPosition(env, TRUE);
    ActorMessageWindow_CreateWindow(env, fieldWork->messageBGSystem, type, &actorWork->pos, stringBuffer,
                                    TALKMSG_WINDOW_FRAME_NORMAL, TALKMSG_WINDOW_TAIL_NONE);
    ActorMessageWindow_SetPositionActual(env, windowPosition);
    VM_SetNativeCallback(vm, ScriptNative_ActorMessageWindowWait);
    return TRUE;
}

static BOOL ScriptNative_InfoMessageWindowWait(VM *vm, void *env) {
    if (MessageBGPrinter_PlainWindowMain(getMapDisplayInfoPtr(env)) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL displayText(VM *vm, FieldScriptEnv *env, u32 frameType) {
    ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    u16 messageId = ScriptReadAny(vm, env);
    u8 pos = VM_Read8(vm);

    return loadMessageBox(vm, env, LoadFieldScriptMessage(env, MSGFILE_SCRIPT, messageId), frameType, pos);
}

// Shows message in the info window at the top (MESSAGE_WINDOW_POSITION_TOP) or the bottom of the screen, framed in a
// TALKMSG_WIN_FRAME_ style
BOOL loadMessageBox(VM *vm, FieldScriptEnv *env, StringBuf *message, u32 frameType, u8 pos) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    InfoMessageWindow *window;
    u16 row = MESSAGE_WINDOW_ROW_TOP;

    if (pos != MESSAGE_WINDOW_POSITION_TOP) {
        row = MESSAGE_WINDOW_ROW_BOTTOM;
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_MESSAGE)) {
        window = getMapDisplayInfoPtr(env);
        MessageBGPrinter_ClearPlainWindow(window);
    } else {
        window = MessageBGPrinter_CreatePlainWindow(fieldWork->messageBGSystem, NULL, frameType, 1, row, 0x1e, 4);
        setMapDisplayInfoPtr(env, window);
    }
    MessageBGPrinter_PlainWindowPrintStream(window, 8, 0, message);
    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_MESSAGE);
    VM_SetNativeCallback(vm, ScriptNative_InfoMessageWindowWait);
    return TRUE;
}

static void InfoMessageWindow_Close(FieldScriptEnv *env) {
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_MESSAGE)) {
        MessageBGPrinter_DeletePlainWindow(getMapDisplayInfoPtr(env));
        setMapDisplayInfoPtr(env, NULL);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_MESSAGE);
    }
}

BOOL ScriptCommand_Message_InfoMessage(VM *vm, FieldScriptEnv *env) {
    return displayText(vm, env, TALKMSG_WINDOW_FRAME_NORMAL);
}

BOOL ScriptCommand_Message_ScreamMessage(VM *vm, FieldScriptEnv *env) {
    return displayText(vm, env, TALKMSG_WINDOW_FRAME_SPIKY);
}

BOOL ScriptCommand_Message_InfoMessageClose(VM *vm, FieldScriptEnv *env) {
    InfoMessageWindow_Close(env);
    return FALSE;
}

BOOL FieldScriptSubEventFinish_InfoMessage(FinishScriptSubEventsWork *work, u32 *state) {
    InfoMessageWindow_Close(work->env);
    return TRUE;
}

BOOL ScriptCommand_Message_MultiMessage(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));
    u16 messageId = ScriptReadAny(vm, env);
    u16 x = ScriptReadAny(vm, env);
    u16 y = ScriptReadAny(vm, env);
    u16 index = ScriptReadAny(vm, env);
    u8 width;
    u8 height = 2;
    StringBuf *stringBuffer = GFL_StringBufCreate(0x40, FieldScriptEnv_GetHeapID(env));

    setupFormattedTextBuffer(env, stringBuffer, MSGFILE_SCRIPT, messageId);
    CalculationMessageWindowDimensions(fieldWork->messageBGSystem, stringBuffer, &width, &height);
    if (x + width > 31) {
        x = 31 - width;
    }
    if (y + height > 24) {
        y = height = 4;
    }
    MessageBGPrinter_AddSubMessageWindowString(fieldWork->messageBGSystem, stringBuffer, index, x, y, width, height);
    GFL_StringBufFree(stringBuffer);
    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_MULTI_MESSAGE);
    return FALSE;
}

BOOL ScriptCommand_Message_MessageWindowCloseNumber(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));

    MessageBGPrinter_DeleteSubMessageWindow(fieldWork->messageBGSystem, VM_Read16(vm));
    if (!MessageBGPrinter_ExistsSubMessageWindow(fieldWork->messageBGSystem)) {
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_MULTI_MESSAGE);
    }
    return FALSE;
}

static void NumberedMessageWins_CloseAll(FieldScriptEnv *env) {
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_MULTI_MESSAGE)) {
        ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));

        MessageBGPrinter_DeleteAllSubMessageWindow(fieldWork->messageBGSystem);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_MULTI_MESSAGE);
    }
}

BOOL FieldScriptSubEventFinish_MultiMessage(FinishScriptSubEventsWork *work, u32 *state) {
    NumberedMessageWins_CloseAll(work->env);
    return TRUE;
}

static BOOL ScriptNative_SignMessageWindowWait(VM *vm, void *env) {
    StringBuf *stringBuffer = ScriptWork_GetMainStringBuf(FieldScriptEnv_GetScriptWork(env));

    if (MessageBGPrinter_BgWindowMain(getMapDisplayInfoPtr(env), stringBuffer) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static void SignMessageWindow_Close(FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    Font *font;

    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_SIGN)) {
        MessageBGPrinter_DeleteBgWindow(getMapDisplayInfoPtr(env));
        font = ScriptWork_GetSignFont(work);
        ScriptWork_SetSignFont(work, NULL);
        if (font != NULL) {
            GFL_FontFree(font);
        }
        setMapDisplayInfoPtr(env, NULL);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_SIGN);
    }
}

BOOL ScriptCommand_Message_MessagePlaceSign(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 messageId = ScriptReadAny(vm, env);
    u16 type = VM_Read16(vm);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);
    GetFieldScriptMessageData(env);

    setMapDisplayInfoPtr(env, MessageBGPrinter_CreateBgWindow(fieldWork->messageBGSystem, type));
    LoadFieldScriptMessage(env, MSGFILE_SCRIPT, messageId);
    VM_SetNativeCallback(vm, ScriptNative_SignMessageWindowWait);
    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_SIGN);
    return TRUE;
}

// A sign in font 4, which only the Abyssal Ruins' scripts use
BOOL ScriptCommand_Message_MessagePlaceSignFont4(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);
    u16 messageId = ScriptReadAny(vm, env);
    u16 type = VM_Read16(vm);
    HeapID heapId = Field_GetHeapID(fieldWork->field);
    ScriptFieldWork *fieldWork2 = ScriptWork_GetFieldWork(work);
    GetFieldScriptMessageData(env);
    Font *font = GFL_FontCreate(ARCID_FONT, 4, 0, FALSE, heapId);

    ScriptWork_SetSignFont(work, font);
    setMapDisplayInfoPtr(env, MessageBGPrinter_CreateBgWindowFont(fieldWork2->messageBGSystem, type, font));
    LoadFieldScriptMessage(env, MSGFILE_SCRIPT, messageId);
    VM_SetNativeCallback(vm, ScriptNative_SignMessageWindowWait);
    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_SIGN);
    return TRUE;
}

BOOL ScriptCommand_Message_MessagePlaceSignClose(VM *vm, FieldScriptEnv *env) {
    SignMessageWindow_Close(env);
    return FALSE;
}

BOOL FieldScriptSubEventFinish_Sign(FinishScriptSubEventsWork *work, u32 *state) {
    SignMessageWindow_Close(work->env);
    return TRUE;
}

static void CheckerMessageWindow_Close(FieldScriptEnv *env) {
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_CHECKER_MESSAGE)) {
        CheckerMessageWindow_Free(getMapDisplayInfoPtr(env));
        setMapDisplayInfoPtr(env, NULL);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_CHECKER_MESSAGE);
    }
}

static BOOL ScriptNative_CheckerMessageWindowWait(VM *vm, void *env) {
    if (CheckerMessageWindow_Update(getMapDisplayInfoPtr(env)) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_Message_CheckerMessage(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 messageId = VM_Read16(vm);
    u8 x = VM_Read8(vm);
    u8 y = VM_Read8(vm);
    u16 type = VM_Read16(vm);
    StringBuf *stringBuffer = LoadFieldScriptMessage(env, MSGFILE_SCRIPT, messageId);
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work);
    u16 width = CheckerMessageWindow_CalculationWidth(fieldWork->messageBGSystem, stringBuffer, 4);
    u16 height = CheckerMessageWindow_CalculationHeight(fieldWork->messageBGSystem, stringBuffer, 4);
    CheckerMessageWindow *window = CheckerMessageWindow_Create(fieldWork->messageBGSystem, type, x, y, width, height);

    setMapDisplayInfoPtr(env, window);
    CheckerMessageWindow_PrintStringBuf(window, 4, 4, stringBuffer);
    VM_SetNativeCallback(vm, ScriptNative_CheckerMessageWindowWait);
    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_CHECKER_MESSAGE);
    return TRUE;
}

BOOL ScriptCommand_Message_CheckerMessageClose(VM *vm, FieldScriptEnv *env) {
    CheckerMessageWindow_Close(env);
    return FALSE;
}

BOOL FieldScriptSubEventFinish_CheckerMessage(FinishScriptSubEventsWork *work, u32 *state) {
    CheckerMessageWindow_Close(work->env);
    return TRUE;
}

BOOL ScriptCommand_Message_MessageWindowCloseAll(VM *vm, FieldScriptEnv *env) {
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_SYSTEM_MESSAGE)) {
        SystemMessageWindow_Close(env);
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_MESSAGE)) {
        InfoMessageWindow_Close(env);
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_SIGN)) {
        SignMessageWindow_Close(env);
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_CHECKER_MESSAGE)) {
        CheckerMessageWindow_Close(env);
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_ACTOR_MESSAGE)) {
        ActorMessageWindow_CloseAsync(vm, env);
    }
    return TRUE;
}

// Waits for A or B, and skips the open window's printing to the end
static BOOL ScriptNative_AdvanceMessages(VM *vm, void *env) {
    u32 keys = GCTX_HIDGetPressedKeys();
    void *window = getMapDisplayInfoPtr(env);

    if (keys & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        return TRUE;
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_SYSTEM_MESSAGE)) {
        MessageBGPrinter_SystemWindowDrawCursor(window);
    } else if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_MESSAGE)) {
        MessageBGPrinter_PlainWindowDrawCursor(window);
    } else if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_ACTOR_MESSAGE)) {
        MessageBGPrinter_TalkWindowDrawCursor(window);
    } else {
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_Message_MessageWaitAdvance(VM *vm, FieldScriptEnv *env) {
    VM_SetNativeCallback(vm, ScriptNative_AdvanceMessages);
    return TRUE;
}

BOOL ScriptCommand_Message_MessageSetAutoscrolls(VM *vm, FieldScriptEnv *env) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env));

    if (VM_Read16(vm)) {
        MessageBGPrinter_SetAutoMode(fieldWork->messageBGSystem, TRUE);
        FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_AUTOSCROLL);
    } else {
        MessageBGPrinter_SetAutoMode(fieldWork->messageBGSystem, FALSE);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_AUTOSCROLL);
    }
    return FALSE;
}

BOOL ActorMessageWindow_CleanupAutoMode(FinishScriptSubEventsWork *work, u32 *state) {
    ScriptFieldWork *fieldWork = ScriptWork_GetFieldWork(work->scriptWork);

    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_AUTOSCROLL)) {
        MessageBGPrinter_SetAutoMode(fieldWork->messageBGSystem, FALSE);
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_AUTOSCROLL);
    }
    return TRUE;
}

// Loads a message of the script's message data (MSGFILE_SCRIPT) or another file, and expands its words into dest
static StringBuf *setupFormattedTextBuffer(FieldScriptEnv *env, StringBuf *dest, u32 fileNo, u32 messageId) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    MessageData *messageData = GetFieldScriptMessageData(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    StringBuf *text = ScriptWork_GetAltStringBuf(work);
    MessageData *fileMessageData;

    if (fileNo == MSGFILE_SCRIPT) {
        GFL_MessageDataLoadStringBuffer(messageData, messageId, text);
    } else {
        fileMessageData = GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, fileNo, FieldScriptEnv_GetHeapID(env));
        GFL_MessageDataLoadStringBuffer(fileMessageData, messageId, text);
        GFL_MessageDataFree(fileMessageData);
    }
    GFL_WordSetFormatStringBuffer(wordSet, dest, text);
    return dest;
}

// The message in the script's main string buffer
static StringBuf *LoadFieldScriptMessage(FieldScriptEnv *env, u32 fileNo, u32 messageId) {
    return setupFormattedTextBuffer(env, ScriptWork_GetMainStringBuf(FieldScriptEnv_GetScriptWork(env)), fileNo,
                                    messageId);
}
