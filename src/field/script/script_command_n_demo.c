#include "types.h"
#include "field/gimmick/gimmick_face_up.h"
#include "field/script/script.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"

// The scenes with N, which overlay 155 plays (a descriptive name). Command names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

// EventNDemoEnd_Callback's steps: the face-up scene's end, and the overlay's unload
enum {
    N_DEMO_END_STEP_END_FACE_UP,
    N_DEMO_END_STEP_UNLOAD,
};

static GameEventReturnCode EventNDemoEnd_Callback(GameEvent *event, u32 *state, void *data);

BOOL ScriptCommand_NDemo_NDemoStart(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u8 type = VM_Read16(vm);
    u8 unused = VM_Read16(vm);
    u16 endBlack = VM_Read16(vm);
    GameEvent *event;

    FieldScriptSubEvent_Register(SCRIPT_SUB_EVENT_N_DEMO);
    GFL_OvlLoad(OVERLAY_ID(155));
    event = EventFaceUpStart_Create(type, unused, endBlack, gsys, env);
    if (event == NULL) {
        return TRUE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

BOOL ScriptCommand_NDemo_NDemoReadyTalkMotion(VM *vm, FieldScriptEnv *env) {
    FieldScriptEnv_GetScriptWork(env);
    FaceUp_StartTalk(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    return FALSE;
}

BOOL ScriptCommand_NDemo_NDemoEnd(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameEvent *event = GameEvent_Create(FieldScriptEnv_GetGameSystem(env), NULL, EventNDemoEnd_Callback, 0);

    if (event == NULL) {
        return TRUE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

BOOL FieldScriptSubEventFinish_NDemo(FinishScriptSubEventsWork *work, u32 *state) {
    FaceUp_FreeNow(GSYS_GetField(work->gsys));
    FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_N_DEMO);
    GFL_OvlUnload(OVERLAY_ID(155));
    return TRUE;
}

static GameEventReturnCode EventNDemoEnd_Callback(GameEvent *event, u32 *state, void *data) {
    GameSystem *gsys = GameEvent_GetGameSystem(event);

    switch (*state) {
    case N_DEMO_END_STEP_END_FACE_UP:
        GameEvent_ChainNext(event, EventFaceUpEnd_Create(gsys));
        (*state)++;
        break;
    case N_DEMO_END_STEP_UNLOAD:
        FieldScriptSubEvent_Unregister(SCRIPT_SUB_EVENT_N_DEMO);
        GFL_OvlUnload(OVERLAY_ID(155));
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
