// The script commands of menus: the yes/no window and the list menus. The ROM has no name for the file; scrcmd_menu.c
// is descriptive. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "field/map/map.h"
#include "field/menu/menu_message_bg.h"
#include "field/script/script.h"
#include "field/script/script_command_menu.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"

typedef struct {
    FieldScriptEnv *env;
    // Set to whether the player chose no
    u16 *result;
    ListMenuUI *window;
} YesNoEvent;

typedef struct {
    FieldScriptEnv *env;
    BOOL ex;
} ListMenuEvent;

// The yes/no event: wait a frame, open the menu, wait for the answer, and close it
enum {
    YES_NO_STATE_START,
    YES_NO_STATE_WAIT,
    YES_NO_STATE_SELECT,
    YES_NO_STATE_END,
};

// The list menu's event: wait a frame, show the menu, and wait for the choice
enum {
    LIST_MENU_STATE_START,
    LIST_MENU_STATE_WAIT,
    LIST_MENU_STATE_SELECT,
};

static GameEventReturnCode ScriptCommandMessageWindow_YesNoEventMain(GameEvent *event, u32 *state, void *data) {
    YesNoEvent *yesNumber = data;

    FieldScriptEnv_GetScriptWork(yesNumber->env);
    switch (*state) {
    case YES_NO_STATE_START:
        FieldScriptEnv_SetWaitCounter(yesNumber->env, 1);
        (*state)++;
    case YES_NO_STATE_WAIT:
        if (FieldScriptEnv_UpdateWaitCounter(yesNumber->env) == TRUE) {
            yesNumber->window = MessageBGPrinter_CreateYesNoMenu(
                Field_GetMessageBGSystem(GSYS_GetField(FieldScriptEnv_GetGameSystem(yesNumber->env))), 0);
            (*state)++;
        }
        break;
    case YES_NO_STATE_SELECT:
        switch (MessageBGPrinter_YesNoMenuMain(yesNumber->window)) {
        case MESSAGE_BG_YES_NO_YES:
            *yesNumber->result = FALSE;
            (*state)++;
            break;
        case MESSAGE_BG_YES_NO_WAITING:
            break;
        default:
            *yesNumber->result = TRUE;
            (*state)++;
            break;
        }
        break;
    case YES_NO_STATE_END:
        MessageBGPrinter_DeleteMenuFunction(yesNumber->window);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEvent *ScriptCommandMessageWindow_CreateYesNoEvent(GameSystem *gsys, FieldScriptEnv *env, u16 *result) {
    GameEvent *event = GameEvent_Create(gsys, NULL, ScriptCommandMessageWindow_YesNoEventMain, sizeof(YesNoEvent));
    YesNoEvent *yesNumber = GameEvent_GetData(event);

    yesNumber->env = env;
    yesNumber->result = result;
    return event;
}

BOOL ScriptCommand_Menu_YesNoWindow(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    ScriptWork_CallEvent(work,
                         ScriptCommandMessageWindow_CreateYesNoEvent(FieldScriptEnv_GetGameSystem(env), env, result));
    return TRUE;
}

static GameEventReturnCode ListMenuEvent_Callback(GameEvent *event, u32 *state, void *data) {
    ListMenuEvent *menu = data;
    BOOL done;

    switch (*state) {
    case LIST_MENU_STATE_START:
        FieldScriptEnv_SetWaitCounter(menu->env, 1);
        (*state)++;
    case LIST_MENU_STATE_WAIT:
        if (FieldScriptEnv_UpdateWaitCounter(menu->env) == TRUE) {
            FieldScriptEnv_ShowListMenu(menu->env);
            (*state)++;
        }
        break;
    case LIST_MENU_STATE_SELECT:
        if (menu->ex) {
            done = FieldScriptEnv_UpdateListMenuEx(menu->env);
        } else {
            done = FieldScriptEnv_UpdateListMenu(menu->env);
        }
        if (done == TRUE) {
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEvent *CreateListMenuCallEvent(GameSystem *gsys, FieldScriptEnv *env, BOOL ex) {
    GameEvent *event = GameEvent_Create(gsys, NULL, ListMenuEvent_Callback, sizeof(ListMenuEvent));
    ListMenuEvent *menu = GameEvent_GetData(event);

    menu->env = env;
    menu->ex = ex;
    return event;
}

BOOL ScriptCommand_Menu_ListMenuInitCommon(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u8 x = VM_Read8(vm);
    u8 y = VM_Read8(vm);
    u16 cursor = ScriptReadAny(vm, env);
    u8 flags = VM_Read8(vm);
    u16 *result = ScriptWork_GetWorkAddr(work, gameData, VM_Read16(vm));

    InitListMenu(env, x, y, cursor, flags, LIST_MENU_ANCHOR_TOP_LEFT, result, ScriptWork_GetWordSet(work), NULL);
    return TRUE;
}

BOOL ScriptCommand_Menu_ListMenuAnchorTopLeft(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u8 x = VM_Read8(vm);
    u8 y = VM_Read8(vm);
    u16 cursor = ScriptReadAny(vm, env);
    u8 flags = VM_Read8(vm);
    u16 *result = ScriptWork_GetWorkAddr(work, gameData, VM_Read16(vm));
    WordSet *wordSet = ScriptWork_GetWordSet(work);

    InitListMenu(env, x, y, cursor, flags, LIST_MENU_ANCHOR_TOP_LEFT, result, wordSet, GetFieldScriptMessageData(env));
    return TRUE;
}

BOOL ScriptCommand_Menu_ListMenuAnchorTopRight(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    u8 x = VM_Read8(vm);
    u8 y = VM_Read8(vm);
    u16 cursor = ScriptReadAny(vm, env);
    u8 flags = VM_Read8(vm);
    u16 *result = ScriptWork_GetWorkAddr(work, gameData, VM_Read16(vm));
    WordSet *wordSet = ScriptWork_GetWordSet(work);

    InitListMenu(env, x, y, cursor, flags, LIST_MENU_ANCHOR_TOP_RIGHT, result, wordSet, GetFieldScriptMessageData(env));
    return TRUE;
}

BOOL ScriptCommand_Menu_ListMenuAdd(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    u16 messageId = VM_Read16(vm);
    u16 descriptionId = VM_Read16(vm);
    u16 value = ScriptReadAny(vm, env);
    StringBuf *expanded = ScriptWork_GetMainStringBuf(work);

    AddItemToListMenu(env, messageId, descriptionId, value, expanded, ScriptWork_GetAltStringBuf(work));
    return FALSE;
}

BOOL ScriptCommand_Menu_ListMenuShow(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    ScriptWork_CallEvent(work, CreateListMenuCallEvent(FieldScriptEnv_GetGameSystem(env), env, FALSE));
    return TRUE;
}

BOOL ScriptCommand_Menu_ListMenuShow2(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);

    ScriptWork_CallEvent(work, CreateListMenuCallEvent(FieldScriptEnv_GetGameSystem(env), env, FALSE));
    return TRUE;
}
