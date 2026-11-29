// field_fade.c: the field's screen fade, and the field events that fade or move the screen as the player goes through
// the world: sinking into quicksand, falling down a hole, a spin, an Escape Rope, Dig and Teleport. The name is the
// ROM's own, from GFL_HeapAllocate's file argument. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/directions.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/camera/camera.h"
#include "field/effect/effect.h"
#include "field/field_task.h"
#include "field/map/map.h"
#include "field/map/map_build_model.h"
#include "field/map/map_g3d_mapper.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_tcb.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/sound/sound_system.h"

typedef struct {
    GameSystem *gsys;
    Field *field;
    u32 white;
    u32 skipWait;
    u32 type;
    u32 stage;
} FieldFadeWork;

// The stages of the field's fade task: start the fade, then wait for it unless the caller skips the wait
enum {
    FIELD_FADE_STAGE_START,
    FIELD_FADE_STAGE_WAIT,
};

static void FieldFadeTCB_Callback(TCB *tcb, void *data);

void FieldFadeTCB_Start(GameSystem *gsys, Field *field, u32 type, u32 white, u32 skipWait) {
    FieldFadeWork *work;
    TCBManager *mgr = Field_GetTCBManager(field);

    work = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(FieldFadeWork), TRUE, "field_fade.c", 56);
    GFL_TCBManagerAddTask(mgr, FieldFadeTCB_Callback, work, 0);
    Field_SetFadeFlag(field, TRUE);
    work->stage = FIELD_FADE_STAGE_START;
    work->gsys = gsys;
    work->field = field;
    work->white = white;
    work->skipWait = skipWait;
    work->type = type;
}

static void FieldFadeTCB_Callback(TCB *tcb, void *data) {
    FieldFadeWork *work = data;

    switch (work->stage) {
    case FIELD_FADE_STAGE_START: {
        s32 speed;
        s32 start;
        s32 end;
        u32 mode;

        if (work->type <= FIELD_FADE_TYPE_OUT_QUICK) {
            speed = -1;
        } else {
            speed = 4;
        }
        if (work->type == FIELD_FADE_TYPE_IN_QUICK || work->type == FIELD_FADE_TYPE_IN) {
            u32 enabled;

            start = 16;
            end = 0;
            enabled = GFL_BGSystemGetEnabledBGsA();
            FieldG2D_SetLCDConfig();
            GFL_BGSystemSetEnabledBGsA(enabled);
            FieldG2D_Prepare3DSurface(work->field);
        } else {
            start = 0;
            end = 16;
        }
        if (work->white == FALSE) {
            mode = FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK;
        } else {
            mode = FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE;
        }
        GFL_FadeSet(mode, start, end, speed);
        work->stage++;
        break;
    }
    case FIELD_FADE_STAGE_WAIT: {
        BOOL done = FALSE;

        if (work->skipWait == TRUE) {
            done = TRUE;
        }
        if (!GFL_FadeIsRunning()) {
            done = TRUE;
        }
        if (done) {
            Field_SetFadeFlag(work->field, FALSE);
            GFL_TCBRemove(tcb);
            GFL_HeapFree(work);
        }
        break;
    }
    }
}

typedef struct {
    GameSystem *gsys;
    Field *field;
    u32 transformType;
} FallEventWork;

typedef struct {
    GameSystem *gsys;
    Field *field;
    u32 transformType;
    FieldCameraAnimation anim;
    FieldCameraAnimationController *controller;
    u32 hasWarp;
    u32 warpA;
    u32 warpB;
} SpinEventWork;

static GameEventReturnCode EventQuicksandArrive_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventQuicksandArrive_RunSpinZoom(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventQuicksandArrive_RunSpinZoomAlt(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventQuicksandArrive_RunSpinZoomSmoke(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventPlayerSpinDown_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventQuicksandArrive_RunMoveAnim(GameEvent *event, u32 *state, void *data);

GameEvent *EventQuicksandArrive_Create(GameEvent *parent, GameSystem *gsys, Field *field) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventQuicksandArrive_Callback, 0x68);
    FallEventWork *work = GameEvent_GetData(event);

    work->field = field;
    work->gsys = gsys;
    return event;
}

GameEvent *EventQuicksandArrive_CreateSpinZoom(GameEvent *parent, GameSystem *gsys, Field *field, BOOL seasonChanged,
                                               u32 previousSeason, u32 nextSeason) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventQuicksandArrive_RunSpinZoom, 0x68);
    SpinEventWork *work = GameEvent_GetData(event);

    work->field = field;
    work->gsys = gsys;
    work->hasWarp = seasonChanged;
    work->warpA = previousSeason;
    work->warpB = nextSeason;
    return event;
}

GameEvent *EventQuicksandArrive_CreateSpinZoomAlt(GameEvent *parent, GameSystem *gsys, Field *field, BOOL seasonChanged,
                                                  u32 previousSeason, u32 nextSeason) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventQuicksandArrive_RunSpinZoomAlt, 0x68);
    SpinEventWork *work = GameEvent_GetData(event);

    work->field = field;
    work->gsys = gsys;
    work->hasWarp = seasonChanged;
    work->warpA = previousSeason;
    work->warpB = nextSeason;
    return event;
}

GameEvent *EventQuicksandArrive_CreateSpinZoomSmoke(GameEvent *parent, GameSystem *gsys, Field *field) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventQuicksandArrive_RunSpinZoomSmoke, 0x68);
    SpinEventWork *work = GameEvent_GetData(event);

    work->field = field;
    work->gsys = gsys;
    return event;
}

GameEvent *EventPlayerSpinDown_Create(GameEvent *parent, GameSystem *gsys, Field *field) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventPlayerSpinDown_Callback, 0x68);
    FallEventWork *work = GameEvent_GetData(event);

    work->field = field;
    work->gsys = gsys;
    return event;
}

GameEvent *EventQuicksandArrive_CreateMoveAnim(GameEvent *parent, GameSystem *gsys, Field *field) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventQuicksandArrive_RunMoveAnim, 0x68);
    FallEventWork *work = GameEvent_GetData(event);

    work->field = field;
    work->gsys = gsys;
    return event;
}

// The steps of the quicksand arrival's fall, its move animation and Dig's rising spin: switch the camera's transform
// and start the player's animation, wait for it, restore the camera's transform, end
enum {
    PLAYER_ANIM_START,
    PLAYER_ANIM_WAIT,
    PLAYER_ANIM_RESTORE_CAMERA,
    PLAYER_ANIM_END,
};

static GameEventReturnCode EventQuicksandArrive_Callback(GameEvent *event, u32 *state, void *data) {
    FallEventWork *work = data;
    FieldCamera *camera = Field_GetCameraSystem(work->field);

    switch (*state) {
    case PLAYER_ANIM_START:
        work->transformType = FieldCamera_GetTransformType(camera);
        FieldCamera_ChangeTransformType(camera, 0);
        {
            VecFx32 offset = { 0, FX32_CONST(250), 0 };
            FieldActor *actor;
            FieldTask *task;

            actor = FieldPlayer_GetActor(Field_GetPlayer(work->field));
            SetActorWPositionOffset(actor, &offset);
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_FACE + DIR_DOWN);
            GameEvent_ChainNext(event, CallFieldMapEntranceInTransition(work->gsys, work->field,
                                                                        FIELD_TRANSITION_FADE_BLACK, 1, 1, 0, 0));
            actor = FieldPlayer_GetActor(Field_GetPlayer(work->field));
            task = FieldActorFallTask_Create(work->field, actor, 0x28, 0xfa);
            FieldTaskManager_AddTask(Field_GetTaskManager(work->field), task, 0);
        }
        (*state)++;
        break;
    case PLAYER_ANIM_WAIT:
        if (FieldTaskManager_IsIdle(Field_GetTaskManager(work->field))) {
            (*state)++;
        }
        break;
    case PLAYER_ANIM_RESTORE_CAMERA:
        FieldCamera_ChangeTransformType(camera, work->transformType);
        (*state)++;
        break;
    case PLAYER_ANIM_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static void EventQuicksandArrive_StartPlayerSpin(SpinEventWork *work);
static void EventQuicksandArrive_StartZoomOut(SpinEventWork *work);
static GameEvent *EventQuicksandArrive_CreateFadeIn(SpinEventWork *work);
static void EventQuicksandArrive_EndZoomOut(SpinEventWork *work);

// The steps of the quicksand arrival's spins: finish the camera's delay and wait for it, start the player's spin and
// the camera's zoom out (the season banner's callback starts them when the season changes), chain the fade in, wait
// for the tasks, end the zoom
enum {
    SPIN_ZOOM_FINISH_DELAY,
    SPIN_ZOOM_WAIT_DELAY,
    SPIN_ZOOM_START,
    SPIN_ZOOM_FADE_IN,
    SPIN_ZOOM_WAIT,
    SPIN_ZOOM_END,
};

static GameEventReturnCode EventQuicksandArrive_RunSpinZoom(GameEvent *event, u32 *state, void *data) {
    SpinEventWork *work = data;
    Field *field = work->field;
    FieldCamera *camera = Field_GetCameraSystem(field);
    FieldTaskManager *taskManager = Field_GetTaskManager(field);

    switch (*state) {
    case SPIN_ZOOM_FINISH_DELAY:
        FieldCamera_FinishDelay(camera);
        (*state)++;
        break;
    case SPIN_ZOOM_WAIT_DELAY:
        if (!FieldCamera_IsDelayActive(camera)) {
            (*state)++;
        }
        break;
    case SPIN_ZOOM_START:
        if (work->hasWarp == 0) {
            EventQuicksandArrive_StartPlayerSpin(work);
            EventQuicksandArrive_StartZoomOut(work);
        }
        (*state)++;
        break;
    case SPIN_ZOOM_FADE_IN:
        GameEvent_ChainNext(event, EventQuicksandArrive_CreateFadeIn(work));
        (*state)++;
        break;
    case SPIN_ZOOM_WAIT:
        if (FieldTaskManager_IsIdle(taskManager)) {
            (*state)++;
        }
        break;
    case SPIN_ZOOM_END:
        EventQuicksandArrive_EndZoomOut(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static void EventQuicksandArrive_StartZoomOut(SpinEventWork *work) {
    FieldCamera *camera = Field_GetCameraSystem(work->field);
    FieldCameraAnimationController *controller = Field_CreateCameraAnimationController(work->field);

    work->anim.frames = 0x3c;
    work->anim.releaseBind = TRUE;
    work->anim.disableBoundary = TRUE;
    work->controller = controller;
    FieldCameraAnimationController_SetAnimation(controller, &work->anim);
    FieldCameraAnimationController_PrepareCamera(work->controller);
    FieldCamera_GetAnimationCoords(camera, &work->anim.dst);
    work->anim.src = work->anim.dst;
    work->anim.src.distance -= FX32_CONST(100);
    FieldCameraAnimationController_CommitSrcCoords(work->controller);
    FieldCameraAnimationController_StartAnimation(work->controller);
}

static void EventQuicksandArrive_EndZoomOut(SpinEventWork *work) {
    FieldCameraAnimationController_FinishCamera(work->controller);
    FieldCameraAnimationController_FreeAnimation(work->controller);
}

static void EventQuicksandArrive_StartPlayerSpin(SpinEventWork *work) {
    FieldTaskManager *taskManager = Field_GetTaskManager(work->field);
    FieldTask *task = FieldActorSpinTask_CreatePlayerDeaccel(work->field, 0x3c, 8, 1);

    FieldTaskManager_AddTask(taskManager, task, 0);
}

static void EventQuicksandArrive_OnScoreboardEnd(void *data);

static GameEvent *EventQuicksandArrive_CreateFadeIn(SpinEventWork *work) {
    GameSystem *gsys = work->gsys;
    Field *field = work->field;

    if (work->hasWarp != 0) {
        return EventGameTransition_CreateSeasonFadeInEventWithCallback(gsys, field, work->warpA, work->warpB,
                                                                       EventQuicksandArrive_OnScoreboardEnd, work);
    }
    return CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_WHITE, 1, 1, 0, 0);
}

static void EventQuicksandArrive_OnScoreboardEnd(void *data) {
    SpinEventWork *work = data;

    EventQuicksandArrive_StartPlayerSpin(work);
    EventQuicksandArrive_StartZoomOut(work);
}

static void EventQuicksandArrive_StartZoomOutAlt(SpinEventWork *work);
static GameEvent *EventQuicksandArrive_CreateFadeInAlt(SpinEventWork *work);
static void EventQuicksandArrive_EndZoomOutAlt(SpinEventWork *work);
static void EventQuicksandArrive_StartPlayerSpinAlt(SpinEventWork *work);

static GameEventReturnCode EventQuicksandArrive_RunSpinZoomAlt(GameEvent *event, u32 *state, void *data) {
    SpinEventWork *work = data;
    Field *field = work->field;
    FieldCamera *camera = Field_GetCameraSystem(field);
    FieldTaskManager *taskManager = Field_GetTaskManager(field);

    switch (*state) {
    case SPIN_ZOOM_FINISH_DELAY:
        FieldCamera_FinishDelay(camera);
        (*state)++;
        break;
    case SPIN_ZOOM_WAIT_DELAY:
        if (!FieldCamera_IsDelayActive(camera)) {
            (*state)++;
        }
        break;
    case SPIN_ZOOM_START:
        if (work->hasWarp == 0) {
            EventQuicksandArrive_StartPlayerSpinAlt(work);
            EventQuicksandArrive_StartZoomOutAlt(work);
        }
        (*state)++;
        break;
    case SPIN_ZOOM_FADE_IN:
        GameEvent_ChainNext(event, EventQuicksandArrive_CreateFadeInAlt(work));
        (*state)++;
        break;
    case SPIN_ZOOM_WAIT:
        if (FieldTaskManager_IsIdle(taskManager)) {
            (*state)++;
        }
        break;
    case SPIN_ZOOM_END:
        EventQuicksandArrive_EndZoomOutAlt(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static void EventQuicksandArrive_StartZoomOutAlt(SpinEventWork *work) {
    FieldCamera *camera = Field_GetCameraSystem(work->field);
    FieldCameraAnimationController *controller = Field_CreateCameraAnimationController(work->field);

    work->anim.frames = 0x3c;
    work->anim.releaseBind = TRUE;
    work->anim.disableBoundary = TRUE;
    work->controller = controller;
    FieldCameraAnimationController_SetAnimation(controller, &work->anim);
    FieldCameraAnimationController_PrepareCamera(work->controller);
    FieldCamera_GetAnimationCoords(camera, &work->anim.dst);
    work->anim.src = work->anim.dst;
    work->anim.src.distance -= FX32_CONST(100);
    FieldCameraAnimationController_CommitSrcCoords(work->controller);
    FieldCameraAnimationController_StartAnimation(work->controller);
}

static void EventQuicksandArrive_EndZoomOutAlt(SpinEventWork *work) {
    FieldCameraAnimationController_FinishCamera(work->controller);
    FieldCameraAnimationController_FreeAnimation(work->controller);
}

static void EventQuicksandArrive_StartPlayerSpinAlt(SpinEventWork *work) {
    FieldTaskManager *taskManager = Field_GetTaskManager(work->field);
    FieldTask *task = FieldActorSpinTask_CreatePlayerDeaccel(work->field, 0x3c, 8, 1);

    FieldTaskManager_AddTask(taskManager, task, 0);
}

static void EventQuicksandArrive_OnScoreboardEndAlt(void *data);

static GameEvent *EventQuicksandArrive_CreateFadeInAlt(SpinEventWork *work) {
    GameSystem *gsys = work->gsys;
    Field *field = work->field;

    if (work->hasWarp != 0) {
        return EventGameTransition_CreateSeasonFadeInEventWithCallback(gsys, field, work->warpA, work->warpB,
                                                                       EventQuicksandArrive_OnScoreboardEndAlt, work);
    }
    return CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_WHITE, 1, 1, 0, 0);
}

static void EventQuicksandArrive_OnScoreboardEndAlt(void *data) {
    SpinEventWork *work = data;

    EventQuicksandArrive_StartPlayerSpinAlt(work);
    EventQuicksandArrive_StartZoomOutAlt(work);
}

static GameEventReturnCode EventQuicksandArrive_RunSpinZoomSmoke(GameEvent *event, u32 *state, void *data) {
    SpinEventWork *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;
    FieldCamera *camera = Field_GetCameraSystem(field);
    FieldTaskManager *taskManager = Field_GetTaskManager(field);

    switch (*state) {
    case SPIN_ZOOM_FINISH_DELAY:
        FieldCamera_FinishDelay(camera);
        (*state)++;
        break;
    case SPIN_ZOOM_WAIT_DELAY:
        if (!FieldCamera_IsDelayActive(camera)) {
            (*state)++;
        }
        break;
    case SPIN_ZOOM_START: {
        FieldCameraAnimationController *controller;

        FieldTaskManager_AddTask(taskManager, FieldActorSpinTask_CreatePlayerDeaccel(field, 0x3c, 8, 1), 0);
        controller = Field_CreateCameraAnimationController(field);
        work->anim.frames = 0x3c;
        work->anim.releaseBind = TRUE;
        work->anim.disableBoundary = TRUE;
        work->controller = controller;
        FieldCameraAnimationController_SetAnimation(controller, &work->anim);
        FieldCameraAnimationController_PrepareCamera(work->controller);
        FieldCamera_GetAnimationCoords(camera, &work->anim.dst);
        work->anim.src = work->anim.dst;
        work->anim.src.distance -= FX32_CONST(100);
        FieldCameraAnimationController_CommitSrcCoords(work->controller);
        FieldCameraAnimationController_StartAnimation(work->controller);
        (*state)++;
        break;
    }
    case SPIN_ZOOM_FADE_IN:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_BLACK, 1, 1, 0, 0));
        (*state)++;
        break;
    case SPIN_ZOOM_WAIT:
        if (FieldTaskManager_IsIdle(taskManager)) {
            FieldEffectDust_Start(FieldPlayer_GetActor(Field_GetPlayer(field)), Field_GetFieldEffects(field));
            (*state)++;
        }
        break;
    case SPIN_ZOOM_END:
        FieldCameraAnimationController_FinishCamera(work->controller);
        FieldCameraAnimationController_FreeAnimation(work->controller);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// The steps of the player's spin down: start the spin and the drop, wait for them, land with dust and a sound, restore
// the camera's transform, end
enum {
    SPIN_DOWN_START,
    SPIN_DOWN_WAIT,
    SPIN_DOWN_LAND,
    SPIN_DOWN_RESTORE_CAMERA,
    SPIN_DOWN_END,
};

static GameEventReturnCode EventPlayerSpinDown_Callback(GameEvent *event, u32 *state, void *data) {
    FallEventWork *work = data;
    Field *field = work->field;
    FieldCamera *camera = Field_GetCameraSystem(field);

    switch (*state) {
    case SPIN_DOWN_START:
        work->transformType = FieldCamera_GetTransformType(camera);
        FieldCamera_ChangeTransformType(camera, 0);
        {
            VecFx32 offset;
            FieldActor *actor = FieldPlayer_GetActor(Field_GetPlayer(field));

            offset.y = FX32_CONST(10);
            offset.x = 0;
            offset.z = 0;
            SetActorWPositionOffset(actor, &offset);
        }
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(work->gsys, field, FIELD_TRANSITION_FADE_BLACK, 1, 1, 0, 0));
        {
            VecFx32 move;
            FieldTask *spin;
            FieldTask *moveTask;
            FieldTaskManager *taskManager;

            move.y = FX32_CONST(150);
            move.x = 0;
            move.z = 0;
            spin = FieldActorSpinTask_CreatePlayer(field, 0x18, 3);
            moveTask = FieldActorMoveTask_CreatePlayer(field, -0x18, &move);
            taskManager = Field_GetTaskManager(field);
            FieldTaskManager_AddTask(taskManager, spin, 0);
            FieldTaskManager_AddTask(taskManager, moveTask, 0);
        }
        (*state)++;
        break;
    case SPIN_DOWN_WAIT:
        if (FieldTaskManager_IsIdle(Field_GetTaskManager(field))) {
            (*state)++;
        }
        break;
    case SPIN_DOWN_LAND:
        FieldEffectDust_Start(FieldPlayer_GetActor(Field_GetPlayer(field)), Field_GetFieldEffects(work->field));
        GFL_SoundSEPlay(SEQ_SE_FLD_10);
        (*state)++;
        break;
    case SPIN_DOWN_RESTORE_CAMERA:
        FieldCamera_ChangeTransformType(camera, work->transformType);
        (*state)++;
        break;
    case SPIN_DOWN_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEventReturnCode EventQuicksandArrive_RunMoveAnim(GameEvent *event, u32 *state, void *data) {
    FallEventWork *work = data;
    FieldCamera *camera = Field_GetCameraSystem(work->field);
    FieldActor *actor = FieldPlayer_GetActor(Field_GetPlayer(work->field));

    switch (*state) {
    case PLAYER_ANIM_START:
        work->transformType = FieldCamera_GetTransformType(camera);
        FieldCamera_ChangeTransformType(camera, 0);
        FieldActor_SetActionCommand(actor, 0x44);
        GameEvent_ChainNext(
            event, CallFieldMapEntranceInTransition(work->gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 1, 1, 0, 0));
        (*state)++;
        break;
    case PLAYER_ANIM_WAIT:
        if (FieldActor_CheckActionCommandEnd(actor) == 1) {
            FieldActor_EndActionCommand(actor);
            (*state)++;
        }
        break;
    case PLAYER_ANIM_RESTORE_CAMERA:
        FieldCamera_ChangeTransformType(camera, work->transformType);
        (*state)++;
        break;
    case PLAYER_ANIM_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

typedef struct {
    GameSystem *gsys;
    Field *field;
    u32 transformType;
    s32 frame;
    BOOL teleportFlag;
    VecFx32 pos;
    FieldPropHandle *propHandle;
    FieldCameraAnimation anim;
    FieldCameraAnimationController *controller;
    s32 timer;
    BOOL seasonChanged;
} EffectEventWork;

static GameEventReturnCode EventQuicksandDrawIn_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventEscapeRope_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventDig_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventTeleportEffect_Callback(GameEvent *event, u32 *state, void *data);
static GameEventReturnCode EventDig_RunRisingSpin(GameEvent *event, u32 *state, void *data);

GameEvent *EventQuicksandDrawIn_Create(GameEvent *parent, GameSystem *gsys, Field *field, const VecFx32 *pos) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventQuicksandDrawIn_Callback, 0x7c);
    EffectEventWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = field;
    work->frame = 0;
    work->propHandle = NULL;
    VEC_Set(&work->pos, pos->x, pos->y, pos->z);
    return event;
}

GameEvent *EventEscapeRope_Create(GameEvent *parent, GameSystem *gsys, Field *field, BOOL seasonChanged) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventEscapeRope_Callback, 0x7c);
    EffectEventWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = field;
    work->frame = 0;
    work->timer = 0;
    work->seasonChanged = seasonChanged;
    return event;
}

GameEvent *EventDig_Create(GameEvent *parent, GameSystem *gsys, Field *field, BOOL seasonChanged) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventDig_Callback, 0x7c);
    EffectEventWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = field;
    work->frame = 0;
    work->timer = 0;
    work->seasonChanged = seasonChanged;
    return event;
}

GameEvent *EventTeleportEffect_Create(GameEvent *parent, GameSystem *gsys, Field *field, BOOL teleport) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventTeleportEffect_Callback, 0x7c);
    EffectEventWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = field;
    work->frame = 0;
    work->teleportFlag = teleport;
    return event;
}

GameEvent *EventDig_CreateRisingSpin(GameEvent *parent, GameSystem *gsys, Field *field) {
    GameEvent *event = GameEvent_Create(gsys, parent, EventDig_RunRisingSpin, 0x7c);
    EffectEventWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->field = field;
    work->frame = 0;
    return event;
}

// The steps of the quicksand's draw in: switch the camera's transform, find the quicksand's prop and play its
// animation, pull the player to the center if they are not on it, sink, wait for the sinking tasks, end
enum {
    QUICKSAND_DRAW_IN_START,
    QUICKSAND_DRAW_IN_FIND_PROP,
    QUICKSAND_DRAW_IN_CHECK_DISTANCE,
    QUICKSAND_DRAW_IN_PULL,
    QUICKSAND_DRAW_IN_SINK,
    QUICKSAND_DRAW_IN_WAIT,
    QUICKSAND_DRAW_IN_END,
};

static GameEventReturnCode EventQuicksandDrawIn_Callback(GameEvent *event, u32 *state, void *data) {
    EffectEventWork *work = data;
    FieldPlayer *player = Field_GetPlayer(work->field);
    FieldActor *actor = FieldPlayer_GetActor(player);
    FieldEffects *effects = Field_GetFieldEffects(work->field);
    FieldCamera *camera = Field_GetCameraSystem(work->field);

    switch (*state) {
    case QUICKSAND_DRAW_IN_START:
        work->transformType = FieldCamera_GetTransformType(camera);
        FieldCamera_ChangeTransformType(camera, 0);
        *state = QUICKSAND_DRAW_IN_FIND_PROP;
        break;
    case QUICKSAND_DRAW_IN_FIND_PROP: {
        FieldPropSystem *propSystem;
        FieldPropAreaBounds bounds;
        FieldChunkPropHolder **props;
        u32 count;

        GFL_SEPlayKeepVol(SEQ_SE_FLD_15, GFL_SoundSequenceGetPlayerIndex(SEQ_SE_FLD_15));
        propSystem = FieldG3DMapper_GetBMSystem(Field_GetG3DMapper(work->field));
        bounds.minX = work->pos.x - FX32_CONST(32);
        bounds.maxX = work->pos.x + FX32_CONST(32);
        bounds.minZ = work->pos.z - FX32_CONST(32);
        bounds.maxZ = work->pos.z + FX32_CONST(32);
        props = FieldPropSystem_FindPropsInArea(propSystem, &bounds, 2, &count);
        if (*props != NULL) {
            work->propHandle = FieldPropSystem_CreateHandleFromExisting(propSystem, *props);
            FieldPropHandle_CallAnimCommand(work->propHandle, 0, 0);
        } else {
            work->propHandle = NULL;
        }
        GFL_HeapFree(props);
        *state = QUICKSAND_DRAW_IN_CHECK_DISTANCE;
        break;
    }
    case QUICKSAND_DRAW_IN_CHECK_DISTANCE: {
        VecFx32 playerPosition;
        s32 dx;
        s32 dz;
        s32 duration;

        FieldPlayer_GetWPosition(player, &playerPosition);
        dx = (playerPosition.x >> 12) / 16 - (work->pos.x >> 12) / 16;
        dz = (playerPosition.z >> 12) / 16 - (work->pos.z >> 12) / 16;
        if (dx < 0) {
            dx = -dx;
        }
        if (dz < 0) {
            dz = -dz;
        }
        if (dx == 0 && dz == 0) {
            duration = 0;
        } else if (dx < 2 && dz < 2) {
            duration = 0x3c;
        } else {
            duration = 0x78;
        }
        if (duration > 0) {
            FieldTask *task = FieldPlayerMoveTask_Create(work->field, duration, &work->pos);

            FieldTaskManager_AddTask(Field_GetTaskManager(work->field), task, 0);
            *state = QUICKSAND_DRAW_IN_PULL;
        } else {
            *state = QUICKSAND_DRAW_IN_SINK;
        }
        work->frame = 0;
        break;
    }
    case QUICKSAND_DRAW_IN_PULL: {
        u32 keys;

        if (work->propHandle != NULL && FieldPropHandle_IsAnimIdle(work->propHandle, 0)) {
            FieldPropHandle_CallAnimCommand(work->propHandle, 0, 0);
        }
        keys = GCTX_HIDGetHeldKeys();
        if (keys & PAD_KEY_UP) {
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_STAY_WALK_4F + DIR_UP);
        }
        if (keys & PAD_KEY_DOWN) {
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_STAY_WALK_4F + DIR_DOWN);
        }
        if (keys & PAD_KEY_LEFT) {
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_STAY_WALK_4F + DIR_LEFT);
        }
        if (keys & PAD_KEY_RIGHT) {
            FieldActor_SetActionCommand(actor, ACTION_COMMAND_STAY_WALK_4F + DIR_RIGHT);
        }
        if (work->frame++ % 10 == 0) {
            FieldEffectDust_Start(actor, effects);
        }
        if (FieldTaskManager_IsIdle(Field_GetTaskManager(work->field))) {
            *state = QUICKSAND_DRAW_IN_SINK;
        }
        break;
    }
    case QUICKSAND_DRAW_IN_SINK: {
        VecFx32 move;
        FieldTask *moveTask;
        FieldTask *spin;
        FieldTask *zoom;
        FieldTask *fade;
        FieldTaskManager *taskManager;

        GFL_SoundSEPlay(SEQ_SE_FLD_147);
        SetActorMovementFlag(actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
        move.x = 0;
        move.y = FX32_CONST(-30);
        move.z = 0;
        moveTask = FieldActorMoveTask_CreatePlayer(work->field, 0x22, &move);
        spin = FieldActorSpinTask_CreatePlayer(work->field, 0x22, 5);
        zoom = FieldCameraMoveTaskZoom_Create(work->field, 0x1e, FX32_CONST(180));
        fade = FieldFadeTask_Create(work->field, FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
        taskManager = Field_GetTaskManager(work->field);
        FieldTaskManager_AddTask(taskManager, moveTask, 0);
        FieldTaskManager_AddTask(taskManager, spin, 0);
        FieldTaskManager_AddTask(taskManager, zoom, 0);
        FieldTaskManager_AddTask(taskManager, fade, zoom);
        work->frame = 0;
        *state = QUICKSAND_DRAW_IN_WAIT;
        break;
    }
    case QUICKSAND_DRAW_IN_WAIT:
        if (FieldTaskManager_IsIdle(Field_GetTaskManager(work->field))) {
            *state = QUICKSAND_DRAW_IN_END;
        }
        break;
    case QUICKSAND_DRAW_IN_END:
        GFL_SoundPlayerStop(GFL_SoundSequenceGetPlayerIndex(SEQ_SE_FLD_15));
        FieldCamera_ChangeTransformType(camera, work->transformType);
        if (work->propHandle != NULL) {
            FieldPropHandle_Free(work->propHandle);
        }
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static void EventEscapeRope_StartSpinTasks(EffectEventWork *work);
static void EventEscapeRope_StartCameraAnimation(EffectEventWork *work);
static void EventEscapeRope_FreeCameraAnimation(EffectEventWork *work);
static GameEvent *EventEscapeRope_CreateExitTransition(EffectEventWork *work);
static void EventDig_StartEffectTasks(EffectEventWork *work);
static void EventDig_StartCameraAnimation(EffectEventWork *work);
static void EventDig_FreeCameraAnimation(EffectEventWork *work);
static GameEvent *EventDig_CreateExitTransition(EffectEventWork *work);

// The steps of an Escape Rope and of Dig: start the spin and the camera, chain the exit after 36 frames (until then
// fall into the wait), wait for the tasks, end
enum {
    ESCAPE_START,
    ESCAPE_CHAIN_EXIT,
    ESCAPE_WAIT,
    ESCAPE_END,
};

static GameEventReturnCode EventEscapeRope_Callback(GameEvent *event, u32 *state, void *data) {
    EffectEventWork *work = data;
    FieldTaskManager *taskManager = Field_GetTaskManager(work->field);

    switch (*state) {
    case ESCAPE_START:
        EventEscapeRope_StartSpinTasks(work);
        EventEscapeRope_StartCameraAnimation(work);
        (*state)++;
        break;
    case ESCAPE_CHAIN_EXIT:
        if (work->timer++ > 0x23) {
            GameEvent_ChainNext(event, EventEscapeRope_CreateExitTransition(work));
            (*state)++;
            break;
        }
    case ESCAPE_WAIT:
        if (FieldTaskManager_IsIdle(taskManager)) {
            GFL_SoundSEPlay(SEQ_SE_KAIDAN);
            (*state)++;
        }
        break;
    case ESCAPE_END:
        EventEscapeRope_FreeCameraAnimation(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static void EventEscapeRope_StartSpinTasks(EffectEventWork *work) {
    Field *field = work->field;
    FieldTaskManager *taskManager = Field_GetTaskManager(field);
    FieldTask *accel = FieldActorSpinTask_CreatePlayerAccel(field, 0x14, 3);
    FieldTask *spin = FieldActorSpinTask_CreatePlayer(field, 0x14, 5);

    FieldTaskManager_AddTask(taskManager, accel, 0);
    FieldTaskManager_AddTask(taskManager, spin, accel);
}

static void EventEscapeRope_StartCameraAnimation(EffectEventWork *work) {
    FieldCamera *camera = Field_GetCameraSystem(work->field);
    FieldCameraAnimationController *controller = Field_CreateCameraAnimationController(work->field);

    work->anim.frames = 0x3c;
    work->anim.releaseBind = TRUE;
    work->anim.disableBoundary = TRUE;
    work->controller = controller;
    FieldCameraAnimationController_SetAnimation(controller, &work->anim);
    FieldCameraAnimationController_PrepareCamera(work->controller);
    FieldCamera_GetAnimationCoords(camera, &work->anim.src);
    work->anim.dst = work->anim.src;
    work->anim.dst.distance -= FX32_CONST(100);
    FieldCameraAnimationController_CommitSrcCoords(work->controller);
    FieldCameraAnimationController_StartAnimation(work->controller);
}

static void EventEscapeRope_FreeCameraAnimation(EffectEventWork *work) {
    FieldCameraAnimationController_FinishCamera(work->controller);
    FieldCameraAnimationController_FreeAnimation(work->controller);
}

static GameEvent *EventEscapeRope_CreateExitTransition(EffectEventWork *work) {
    GameSystem *gsys = work->gsys;
    Field *field = work->field;

    if (work->seasonChanged) {
        return CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0);
    }
    return CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_WHITE, 0);
}

static GameEventReturnCode EventDig_Callback(GameEvent *event, u32 *state, void *data) {
    EffectEventWork *work = data;
    FieldTaskManager *taskManager = Field_GetTaskManager(work->field);

    switch (*state) {
    case ESCAPE_START:
        EventDig_StartEffectTasks(work);
        EventDig_StartCameraAnimation(work);
        GFL_SoundSEPlay(SEQ_SE_FLD_80);
        (*state)++;
        break;
    case ESCAPE_CHAIN_EXIT:
        if (work->timer++ > 0x23) {
            GameEvent_ChainNext(event, EventDig_CreateExitTransition(work));
            (*state)++;
            break;
        }
    case ESCAPE_WAIT:
        if (FieldTaskManager_IsIdle(taskManager)) {
            GFL_SoundSEPlay(SEQ_SE_KAIDAN);
            (*state)++;
        }
        break;
    case ESCAPE_END:
        EventDig_FreeCameraAnimation(work);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static void EventDig_StartEffectTasks(EffectEventWork *work) {
    Field *field = work->field;
    FieldTaskManager *taskManager = Field_GetTaskManager(field);
    FieldTask *effect = FieldActorEffectTask_Create(field, FieldPlayer_GetActor(Field_GetPlayer(field)), 0x28, 6);
    FieldTask *accel = FieldActorSpinTask_CreatePlayerAccel(field, 0x14, 4);
    FieldTask *spin = FieldActorSpinTask_CreatePlayer(field, 0x14, 5);

    FieldTaskManager_AddTask(taskManager, effect, 0);
    FieldTaskManager_AddTask(taskManager, accel, 0);
    FieldTaskManager_AddTask(taskManager, spin, accel);
}

static void EventDig_StartCameraAnimation(EffectEventWork *work) {
    FieldCamera *camera = Field_GetCameraSystem(work->field);
    FieldCameraAnimationController *controller = Field_CreateCameraAnimationController(work->field);

    work->anim.frames = 0x3c;
    work->anim.releaseBind = TRUE;
    work->anim.disableBoundary = TRUE;
    work->controller = controller;
    FieldCameraAnimationController_SetAnimation(controller, &work->anim);
    FieldCameraAnimationController_PrepareCamera(work->controller);
    FieldCamera_GetAnimationCoords(camera, &work->anim.src);
    work->anim.dst = work->anim.src;
    work->anim.dst.distance -= FX32_CONST(100);
    FieldCameraAnimationController_CommitSrcCoords(work->controller);
    FieldCameraAnimationController_StartAnimation(work->controller);
}

static void EventDig_FreeCameraAnimation(EffectEventWork *work) {
    FieldCameraAnimationController_FinishCamera(work->controller);
    FieldCameraAnimationController_FreeAnimation(work->controller);
}

static GameEvent *EventDig_CreateExitTransition(EffectEventWork *work) {
    GameSystem *gsys = work->gsys;
    Field *field = work->field;

    if (work->seasonChanged) {
        return CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0);
    }
    return CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_WHITE, 0);
}

// The steps of Teleport's effect: start the spin, the fade and the camera, wait for them, end
enum {
    TELEPORT_START,
    TELEPORT_WAIT,
    TELEPORT_END,
};

static GameEventReturnCode EventTeleportEffect_Callback(GameEvent *event, u32 *state, void *data) {
    EffectEventWork *work = data;
    Field *field = work->field;
    FieldCamera *camera;
    FieldTaskManager *taskManager;

    Field_GetPlayer(field);
    camera = Field_GetCameraSystem(work->field);
    taskManager = Field_GetTaskManager(field);
    switch (*state) {
    case TELEPORT_START: {
        FieldTask *accel = FieldActorSpinTask_CreatePlayerAccel(field, 0x14, 3);
        FieldTask *spin = FieldActorSpinTask_CreatePlayer(field, 0x14, 5);
        FieldTask *wait = FieldWaitTask_Create(field, 0x1e);
        FieldTask *fade = FieldFadeTask_Create(field, FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 1);
        FieldCameraAnimationController *controller;

        FieldTaskManager_AddTask(taskManager, accel, 0);
        FieldTaskManager_AddTask(taskManager, spin, accel);
        FieldTaskManager_AddTask(taskManager, wait, 0);
        FieldTaskManager_AddTask(taskManager, fade, wait);
        if (work->teleportFlag) {
            GFL_SoundSEPlay(SEQ_SE_FLD_86);
        } else {
            GFL_SoundSEPlay(SEQ_SE_FLD_05);
        }
        controller = Field_CreateCameraAnimationController(field);
        work->anim.frames = 0x3c;
        work->anim.releaseBind = TRUE;
        work->anim.disableBoundary = TRUE;
        work->controller = controller;
        FieldCameraAnimationController_SetAnimation(controller, &work->anim);
        FieldCameraAnimationController_PrepareCamera(work->controller);
        FieldCamera_GetAnimationCoords(camera, &work->anim.src);
        work->anim.dst = work->anim.src;
        work->anim.dst.distance -= FX32_CONST(100);
        FieldCameraAnimationController_CommitSrcCoords(work->controller);
        FieldCameraAnimationController_StartAnimation(work->controller);
        (*state)++;
        break;
    }
    case TELEPORT_WAIT:
        if (FieldTaskManager_IsIdle(taskManager)) {
            (*state)++;
        }
        break;
    case TELEPORT_END:
        FieldCameraAnimationController_FinishCamera(work->controller);
        FieldCameraAnimationController_FreeAnimation(work->controller);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

static GameEventReturnCode EventDig_RunRisingSpin(GameEvent *event, u32 *state, void *data) {
    EffectEventWork *work = data;
    Field *field = work->field;
    FieldCamera *camera;

    Field_GetPlayer(field);
    camera = Field_GetCameraSystem(field);
    switch (*state) {
    case PLAYER_ANIM_START: {
        VecFx32 move;
        FieldTask *spin;
        FieldTask *fade;
        FieldTask *moveTask;
        FieldTaskManager *taskManager;

        work->transformType = FieldCamera_GetTransformType(camera);
        FieldCamera_ChangeTransformType(camera, 0);
        move.y = FX32_CONST(150);
        move.x = 0;
        move.z = 0;
        spin = FieldActorSpinTask_CreatePlayer(field, 0x18, 3);
        fade = FieldFadeTask_Create(field, FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 1);
        moveTask = FieldActorMoveTask_CreatePlayer(field, 0x18, &move);
        taskManager = Field_GetTaskManager(field);
        FieldTaskManager_AddTask(taskManager, spin, 0);
        FieldTaskManager_AddTask(taskManager, moveTask, 0);
        FieldTaskManager_AddTask(taskManager, fade, moveTask);
        GFL_SoundSEPlay(SEQ_SE_FLD_05);
        (*state)++;
        break;
    }
    case PLAYER_ANIM_WAIT:
        if (FieldTaskManager_IsIdle(Field_GetTaskManager(field)) && !GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case PLAYER_ANIM_RESTORE_CAMERA:
        FieldCamera_ChangeTransformType(camera, work->transformType);
        (*state)++;
        break;
    case PLAYER_ANIM_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

BOOL HeightEx_IsPointInArea(s32 x, s32 z, const HeightExEntry *rect) {
    s32 left;
    s32 width;
    s32 top;
    s32 height;
    s32 right;
    s32 bottom;

    if (rect->inUse == FALSE) {
        return FALSE;
    }
    left = rect->x;
    width = rect->width;
    top = rect->z;
    height = rect->depth;
    right = left + width - 1;
    bottom = top + height - 1;
    if (left <= x && x <= right && top <= z && z <= bottom) {
        return TRUE;
    }
    return FALSE;
}
