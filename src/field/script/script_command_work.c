// The ROM names this file scrcmd_work.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/script_text_banks.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/menu/menu_message_bg.h"
#include "field/script/script.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"

ScriptSubwork *InitScriptSubwork(ScriptWork *work, HeapID heapId) {
    ScriptSubwork *subwork = GFL_HeapAllocate(heapId, sizeof(ScriptSubwork), TRUE, "scrcmd_work.c", 0x7b);

    subwork->work = work;
    subwork->gsys = ScriptWork_GetGameSystem(work);
    subwork->gameData = GSYS_GetGameData(subwork->gsys);
    subwork->mmSystem = GameData_GetMMSystem(subwork->gameData);
    subwork->actorMessagePositionActual = 7;
    return subwork;
}

void FreeScriptSubwork(ScriptSubwork *subwork) {
    GFL_HeapFree(subwork);
}

FieldScriptEnv *CreateFieldScriptEnv(const FieldScriptEnvArgs *args, HeapID heapId) {
    FieldScriptEnv *env = GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(FieldScriptEnv), TRUE, "scrcmd_work.c", 0x97);

    env->heapId = heapId;
    env->args = *args;
    env->subwork = ScriptWork_GetSubwork(args->work);
    return env;
}

void FreeFieldScriptEnv(FieldScriptEnv *env) {
    if (env->ownedHeap != NULL) {
        GFL_HeapFree(env->ownedHeap);
    }
    if (env->messageData != NULL) {
        GFL_MessageDataFree(env->messageData);
    }
    FieldScriptEnv_RemoveActionCommandTasks(env);
    GFL_HeapFree(env);
}

HeapID FieldScriptEnv_GetHeapID(FieldScriptEnv *env) {
    return env->heapId;
}

u16 GetScriptEnvZoneID(FieldScriptEnv *env) {
    return env->args.zoneId;
}

u32 FieldScriptEnv_IsReducedFeatureLevel(FieldScriptEnv *env) {
    return env->args.reducedFeatureLevel;
}

u32 FieldScriptEnv_GetFeatureLevel(FieldScriptEnv *env) {
    return env->args.featureLevel;
}

GameSystem *FieldScriptEnv_GetGameSystem(FieldScriptEnv *env) {
    return env->subwork->gsys;
}

GameData *FieldScriptEnv_GetGameData(FieldScriptEnv *env) {
    return env->subwork->gameData;
}

MMSystem *GetScriptEnvActorSystem(FieldScriptEnv *env) {
    return env->subwork->mmSystem;
}

ScriptWork *FieldScriptEnv_GetScriptWork(FieldScriptEnv *env) {
    return env->subwork->work;
}

FieldMessageBG *FieldScriptEnv_GetMessageBGSystem(FieldScriptEnv *env) {
    return ScriptWork_GetFieldWork(FieldScriptEnv_GetScriptWork(env))->messageBGSystem;
}

MessageData *GetFieldScriptMessageData(FieldScriptEnv *env) {
    return env->messageData;
}

u16 GetFieldScriptMessageFileNumber(FieldScriptEnv *env) {
    return env->messageFileNumber;
}

void setMapDisplayInfoPtr(FieldScriptEnv *env, void *info) {
    env->subwork->mapDisplayInfo = info;
}

void *getMapDisplayInfoPtr(FieldScriptEnv *env) {
    return env->subwork->mapDisplayInfo;
}

void SetSpecialMessageIconPtr(FieldScriptEnv *env, WaitIcon *icon) {
    env->subwork->specialMessageIcon = icon;
}

WaitIcon *GetSpecialMessageIconPtr(FieldScriptEnv *env) {
    return env->subwork->specialMessageIcon;
}

ScriptActorWork *GetFieldScriptActorWork(FieldScriptEnv *env) {
    return &env->subwork->actorWork;
}

void FieldScriptEnv_SetPlayerGridEventTCB(FieldScriptEnv *env, TCB *task) {
    env->subwork->playerGridEventTCB = task;
}

TCB *FieldScriptEnv_GetPlayerGridEventTCB(FieldScriptEnv *env) {
    return env->subwork->playerGridEventTCB;
}

u8 ActorMessageWindow_GetPositionActual(FieldScriptEnv *env) {
    return env->subwork->actorMessagePositionActual;
}

void ActorMessageWindow_SetPositionActual(FieldScriptEnv *env, u8 pos) {
    env->subwork->actorMessagePositionActual = pos;
}

u8 ActorMessageWindow_GetPosition(FieldScriptEnv *env) {
    return env->subwork->actorMessagePosition;
}

void ActorMessageWindow_SetPosition(FieldScriptEnv *env, u8 pos) {
    env->subwork->actorMessagePosition = pos;
}

void FieldScriptEnv_SetWaitCounter(FieldScriptEnv *env, u16 frames) {
    env->subwork->waitCounter = frames;
}

BOOL FieldScriptEnv_UpdateWaitCounter(FieldScriptEnv *env) {
    if (env->subwork->waitCounter == 0) {
        return TRUE;
    }
    env->subwork->waitCounter--;
    return FALSE;
}

u32 GetScriptEnvNowPkmVoice(FieldScriptEnv *env) {
    return env->subwork->nowPkmVoice;
}

void SetScriptEnvNowPkmVoice(FieldScriptEnv *env, u32 voice) {
    env->subwork->nowPkmVoice = voice;
}

ElevatorFloor *FieldScriptEnv_GetElevatorTable(FieldScriptEnv *env) {
    return env->subwork->elevatorTable;
}

void FieldScriptEnv_SetElevatorTable(FieldScriptEnv *env, ElevatorFloor *table) {
    env->subwork->elevatorTable = table;
}

void FieldScriptEnv_AddActionCommandTask(FieldScriptEnv *env, FieldActionCommandTCB *task) {
    int i;

    for (i = 0; i < 8; i++) {
        if (env->subwork->actionCommandTasks[i] == NULL) {
            env->subwork->actionCommandTasks[i] = task;
            return;
        }
    }
}

BOOL FieldScriptEnv_CheckActionCommandQueueRunning(FieldScriptEnv *env) {
    int i;
    BOOL running = FALSE;

    for (i = 0; i < 8; i++) {
        if (env->subwork->actionCommandTasks[i] != NULL) {
            if (FieldActionCommandTCB_CheckEnded(env->subwork->actionCommandTasks[i]) == TRUE) {
                FieldActionCommandTCB_Remove(env->subwork->actionCommandTasks[i]);
                env->subwork->actionCommandTasks[i] = NULL;
            } else {
                running = TRUE;
            }
        }
    }

    return running;
}

void FieldScriptEnv_RemoveActionCommandTasks(FieldScriptEnv *env) {
    int i;

    for (i = 0; i < 8; i++) {
        if (env->subwork->actionCommandTasks[i] != NULL) {
            FieldActionCommandTCB_Remove(env->subwork->actionCommandTasks[i]);
            env->subwork->actionCommandTasks[i] = NULL;
        }
    }
}

void SetFieldScriptEnvMessageData(FieldScriptEnv *env, u32 arcId, u32 fileNo) {
    env->messageData = GFL_MessageSystemLoadData(FALSE, (u16)arcId, (u16)fileNo, env->heapId);
    env->messageFileNumber = (u16)fileNo;
}

// The list menu's window
static const ListMenuRequest sListMenuRequest = {
    1, 6, 0, 0xd, 0, 0, 1, 0xf, 2, 0, 1, 0, 1, 0xc, 0xd, 0, 0, 0, 0, NULL
};

void InitListMenu(FieldScriptEnv *env, u16 x, u16 y, u16 cursor, u16 flags, u32 align, u16 *result, WordSet *wordSet,
                  MessageData *messageData) {
    ScriptSubwork *subwork = env->subwork;
    ScriptListMenu *menu = &subwork->listMenu;

    MI_CpuFill8(menu, 0, sizeof(ScriptListMenu));
    subwork->listMenu.x = x;
    menu->y = y;
    menu->cursor = cursor;
    menu->flags = flags;
    menu->align = align;
    menu->result = result;
    menu->wordSet = wordSet;
    menu->messageData = messageData;
    MIi_CpuClear32(0, menu->descriptions, sizeof(menu->descriptions));
    if (menu->messageData == NULL) {
        menu->ownsMessageData = TRUE;
        menu->messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_SCRCMD_WORK, env->heapId);
    }
    menu->options = InitListMenuOptionHeap(32, env->heapId);
}

void AddItemToListMenu(FieldScriptEnv *env, u32 messageId, u32 descriptionId, u32 value, StringBuf *expanded,
                       StringBuf *temp) {
    ScriptListMenu *menu = &env->subwork->listMenu;
    u32 index;

    if (descriptionId != LIST_MENU_DESCRIPTION_NONE) {
        index = ListMenuCore_GetFirstFreeIndex(menu->options);
        if (index >= 32) {
            return;
        }
        GFL_MessageDataLoadStringBuffer(menu->messageData, descriptionId, temp);
        GFL_WordSetFormatStringBuffer(menu->wordSet, expanded, temp);
        menu->descriptions[index] = GFL_StringBufClone(expanded, env->heapId);
    }
    GFL_MessageDataLoadStringBuffer(menu->messageData, messageId, temp);
    GFL_WordSetFormatStringBuffer(menu->wordSet, expanded, temp);
    AppendListMenuOption(menu->options, expanded, value, env->heapId);
}

void FieldScriptEnv_ShowListMenu(FieldScriptEnv *env) {
    u32 width;
    ScriptListMenu *menu = &env->subwork->listMenu;
    ListMenuRequest request = sListMenuRequest;
    FieldMessageBG *messageBGSystem = FieldScriptEnv_GetMessageBGSystem(env);
    u32 count;
    u32 rows;
    BOOL scrolls;
    u32 height;

    if (menu->flags & 0x80) {
        menu->flags &= 0x7f;
        request.rowHeight = 14;
    }
    width = CalculationListMenuWidth(messageBGSystem, menu->options, request.fontSizeX, request.letterSpacing);
    if (menu->align == 1) {
        menu->x -= (u16)width;
    }
    count = ListMenuCore_GetOptionCount(menu->options);
    rows = count > 6 ? 6 : count;
    scrolls = count > 6 ? TRUE : FALSE;
    height = CalculationListMenuHeight(rows, request.rowHeight, request.lineSpacing, scrolls);
    ListMenuRequest_Set(&request, ListMenuCore_GetOptionCount(menu->options), menu->x, menu->y, width, height);
    menu->ui = ListMenuUI_Create(messageBGSystem, &request, menu->options, ListMenu_ShowDescription, env, 0,
                                 menu->cursor, menu->flags);
}

void FreeListMenuWork(ScriptListMenu *menu) {
    s32 i;

    MessageBGPrinter_DeleteMenuFunction(menu->ui);
    if (menu->ownsMessageData == TRUE) {
        GFL_MessageDataFree(menu->messageData);
    }
    for (i = 0; i < 32; i++) {
        if (menu->descriptions[i] != NULL) {
            GFL_StringBufFree(menu->descriptions[i]);
            menu->descriptions[i] = NULL;
        }
    }
}

BOOL FieldScriptEnv_UpdateListMenu(FieldScriptEnv *env) {
    ScriptListMenu *menu = &env->subwork->listMenu;
    s32 result = ListMenuUI_Update(menu->ui);

    if (result == BMP_MENU_LIST_NULL) {
        return FALSE;
    }
    FreeListMenuWork(menu);
    if (result != BMP_MENU_LIST_CANCEL) {
        *menu->result = result;
    } else {
        *menu->result = 0xfffe;
    }
    return TRUE;
}

BOOL FieldScriptEnv_UpdateListMenuEx(FieldScriptEnv *env) {
    BOOL done;
    ScriptListMenu *menu = &env->subwork->listMenu;

    done = FieldScriptEnv_UpdateListMenu(env);

    if (!done && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X)) {
        FreeListMenuWork(menu);
        *menu->result = 0xfffd;
        done = TRUE;
    }
    return done;
}

void ListMenu_ShowDescription(BmpMenuList *list, s32 value, u8 init) {
    u16 index = 0;
    FieldScriptEnv *env = BmpMenuList_GetWork(list);
    ScriptListMenu *menu = &env->subwork->listMenu;
    FieldMessageWindow *window;

    BmpMenuList_GetCursorIndex(list, &index);
    if (menu->descriptions[index] == NULL) {
        return;
    }
    if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_SYSTEM_MESSAGE)) {
        window = getMapDisplayInfoPtr(env);
        MessageBGPrinter_ClearInfoSystemWindow(window);
        MessageBGPrinter_InfoSystemWindowPrintStringNow(window, 0, 0, menu->descriptions[index]);
    } else if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_ACTOR_MESSAGE)) {
    } else if (FieldScriptSubEvent_IsRegistered(SCRIPT_SUB_EVENT_MESSAGE)) {
    }
}

void FieldScriptEnv_Save(FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    env->ownedHeap = ScriptWork_CreateVarCopy(work);
}

void FieldScriptEnv_Restore(FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptWork_RestoreVarCopy(work, env->ownedHeap);
    env->ownedHeap = NULL;
}

void SetScriptEnvVMIndex(FieldScriptEnv *env, u32 index) {
    env->vmIndex = index;
}

u8 FieldScriptEnv_GetVMIndex(FieldScriptEnv *env) {
    return env->vmIndex;
}
