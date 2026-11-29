// The ROM names this file gimmick_obj_elboard.c.
#include "types.h"
#include "constants/directions.h"
#include "field/camera/camera.h"
#include "field/field_task.h"
#include "field/gimmick/gimmick_gate.h"
#include "field/gimmick/gimmick_obj_electronic_board.h"
#include "field/map/map.h"
#include "field/menu/menu_electronic_scoreboard.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "system/game/game_version.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/zone/zone_data.h"

struct ElectronicBoardMessage {
    u8 index;
    u8 padding[3];
    u32 active;
    u32 nextMessageTriggered;
    ElectronicScoreboard *scoreboard;
    G3DActor *actor;
    u16 animation;
    u16 padding16;
    fx32 elapsed;
    fx32 triggerTime;
    fx32 duration;
};

struct ElectronicBoard {
    u16 heapId;
    u8 count;
    u8 capacity;
    u8 textOffset;
    u8 messageGap;
    ElectronicBoardMessage **messages;
    u32 *startRequests;
    G3DActor *actor;
    Font *font;
    u32 elapsedTime;
};

// The event that turns the camera to the board and back
struct GimmickGateEventData {
    GameSystem *gameSystem;
    Field *field;
    u16 duration;
    // The camera to return to
    u16 pitch;
    u16 yaw;
    fx32 zoom;
    VecFx32 targetOffset;
};

ElectronicBoard *ElectronicBoard_Create(ElectronicBoardInit *init) {
    s32 i;
    ElectronicBoard *state =
        GFL_HeapAllocate(init->heapId, sizeof(ElectronicBoard), FALSE, "gimmick_obj_elboard.c", 0x5f);

    state->heapId = init->heapId;
    state->count = 0;
    state->capacity = init->capacity;
    state->textOffset = init->textOffset;
    state->messageGap = init->messageGap;
    state->actor = init->actor;
    state->elapsedTime = 0;
    state->messages = GFL_HeapAllocate(init->heapId, init->capacity * sizeof(ElectronicBoardMessage *), FALSE,
                                       "gimmick_obj_elboard.c", 0x6c);
    state->startRequests =
        GFL_HeapAllocate(init->heapId, init->capacity * sizeof(u32), FALSE, "gimmick_obj_elboard.c", 0x6e);
    for (i = 0; i < init->capacity; i++) {
        state->messages[i] = NULL;
        state->startRequests[i] = FALSE;
    }
    state->startRequests[0] = TRUE;
    state->font = GFL_FontCreate(0x17, 0, 0, 0, state->heapId);
    return state;
}

void ElectronicBoard_AddMessage(ElectronicBoard *state, const ElectronicBoardMessageArg *arg) {
    if (state->capacity > state->count) {
        state->messages[state->count] = ElectronicBoardMessage_Create(state, arg, state->count);
        state->count++;
    }
}

void ElectronicBoard_Free(ElectronicBoard *state) {
    s32 i;

    GFL_FontFree(state->font);
    for (i = 0; i < state->count; i++) {
        ElectronicBoardMessage_Free(state->messages[i]);
    }
    GFL_HeapFree(state->messages);
    GFL_HeapFree(state->startRequests);
    GFL_HeapFree(state);
}

void ElectronicBoard_Update(ElectronicBoard *state, u32 frameStep) {
    s32 i;

    for (i = 0; i < state->count; i++) {
        ElectronicBoard_UpdateMessage(state, state->messages[i], frameStep);
    }
    state->elapsedTime += frameStep;
}

s32 ElectronicBoard_GetTime(ElectronicBoard *state) {
    return state->elapsedTime;
}

u16 ElectronicBoard_GetHeapID(ElectronicBoard *state) {
    return state->heapId;
}

u8 ElectronicBoard_GetMessageCount(ElectronicBoard *state) {
    return state->count;
}

void ElectronicBoard_SetTime(ElectronicBoard *state, fx32 time) {
    s32 wholeFrames = FX_Whole(time);
    s32 *starts =
        GFL_HeapAllocate(HEAPID_TAIL(state->heapId), state->count * sizeof(s32), FALSE, "gimmick_obj_elboard.c", 0x119);
    s32 *frames =
        GFL_HeapAllocate(HEAPID_TAIL(state->heapId), state->count * sizeof(s32), FALSE, "gimmick_obj_elboard.c", 0x11b);
    s32 total = 0;
    s32 offset;
    s32 i;
    s32 next;
    ElectronicBoardMessage *message;

    state->elapsedTime = time;
    for (i = 0; i < state->count; i++) {
        state->startRequests[i] = FALSE;
        total += FX_Whole(state->messages[i]->triggerTime);
        if (i == 0) {
            starts[i] = 0;
        } else {
            starts[i] = starts[i - 1] + FX_Whole(state->messages[i - 1]->triggerTime);
        }
    }
    for (i = 0; i < state->count; i++) {
        offset = wholeFrames % total;
        message = state->messages[i];
        frames[i] = offset - starts[i];
        message->active = frames[i] > 0 && frames[i] < FX_Whole(message->duration);
        message->nextMessageTriggered =
            FX_Whole(message->triggerTime) < frames[i] && frames[i] < FX_Whole(message->duration);
        if (frames[i] < 0) {
            frames[i] = 0;
        }
        message->elapsed = frames[i] << FX32_SHIFT;
        GFL_G3DActorSetAnimFrame(message->actor, message->animation, &message->elapsed);
        if (message->active) {
            GFL_G3DActorBindAnim(message->actor, message->animation);
        } else {
            GFL_G3DActorUnbindAnim(message->actor, message->animation);
        }
    }
    if (state->count != 0 && wholeFrames == 0) {
        message = state->messages[0];
        message->active = TRUE;
        GFL_G3DActorBindAnim(message->actor, message->animation);
    }
    for (i = 0; i < state->count; i++) {
        next = (i + 1) % state->count;
        state->startRequests[next] = state->messages[i]->nextMessageTriggered && !state->messages[next]->active;
    }
    GFL_HeapFree(starts);
    GFL_HeapFree(frames);
}

ElectronicBoardMessage *ElectronicBoardMessage_Create(ElectronicBoard *state, const ElectronicBoardMessageArg *arg,
                                                      u32 index) {
    ElectronicBoardMessage *message =
        GFL_HeapAllocate(state->heapId, sizeof(ElectronicBoardMessage), FALSE, "gimmick_obj_elboard.c", 0x17f);
    MessageData *messageData = GFL_MessageSystemLoadData(FALSE, arg->messageArc, arg->messageFile, state->heapId);
    StringBuf *text;
    StringBuf *format;
    s32 width;
    fx32 frameCount;
    s32 start;
    s32 end;
    s32 length;
    s32 gap;

    if (arg->wordSet != NULL) {
        text = GFL_StringBufCreate(0xc0, state->heapId);
        format = GFL_MessageDataLoadStringBufferNew(messageData, arg->messageId);
        GFL_WordSetFormatStringBuffer(arg->wordSet, text, format);
        GFL_HeapFree(format);
    } else {
        text = GFL_MessageDataLoadStringBufferNew(messageData, arg->messageId);
    }
    width = GFL_FontGetBlockWidth(text, state->font, 1);
    message->scoreboard =
        ElectronicScoreboard_Create(GFL_G3DMdlGetTexResource(GFL_G3DActorGetMdl(state->actor)), arg->name, arg->plName,
                                    text, (u16)(state->textOffset * 14), 1, state->heapId);
    GFL_HeapFree(text);
    GFL_MessageDataFree(messageData);
    frameCount = NNS_G3dAnmObjGetNumFrame(GFL_G3DAnimGetRenderObj(GFL_G3DActorGetAnim(state->actor, arg->animation)));
    start = state->textOffset * 13;
    end = start + width;
    length = end - start;
    gap = state->messageGap * 13;
    length += gap;
    message->elapsed = 0;
    message->triggerTime = FX32_CONST(length / 1024.0f);
    message->triggerTime = FX_Mul(message->triggerTime, frameCount);
    message->duration = FX32_CONST(end / 1024.0f);
    message->duration = FX_Mul(message->duration, frameCount);
    message->index = index;
    message->active = FALSE;
    message->nextMessageTriggered = FALSE;
    message->actor = state->actor;
    message->animation = arg->animation;
    GFL_G3DActorUnbindAnim(message->actor, message->animation);
    GFL_G3DActorResetAnimFrame(message->actor, message->animation);
    return message;
}

void ElectronicBoardMessage_Free(ElectronicBoardMessage *message) {
    ElectronicScoreboard_Free(message->scoreboard);
    GFL_HeapFree(message);
}

void ElectronicBoardMessage_Start(ElectronicBoardMessage *message) {
    if (message->active != TRUE) {
        message->active = TRUE;
        message->nextMessageTriggered = FALSE;
        message->elapsed = 0;
        GFL_G3DActorBindAnim(message->actor, message->animation);
        GFL_G3DActorResetAnimFrame(message->actor, message->animation);
    }
}

void ElectronicBoard_UpdateMessage(ElectronicBoard *state, ElectronicBoardMessage *message, u32 frameStep) {
    s32 next;

    if (message->active == TRUE) {
        ElectronicScoreboard_Update(message->scoreboard);
        GFL_G3DActorStepAnimFrame(message->actor, message->animation, frameStep);
        message->elapsed += frameStep;
        if (message->triggerTime < message->elapsed && message->nextMessageTriggered != TRUE) {
            next = (message->index + 1) % state->count;
            state->startRequests[next] = TRUE;
            message->nextMessageTriggered = TRUE;
        }
        if (message->duration < message->elapsed) {
            ElectronicBoardMessage_Stop(message);
        }
    } else if (state->startRequests[message->index] == TRUE) {
        ElectronicBoardMessage_Start(message);
        state->startRequests[message->index] = FALSE;
    }
}

void ElectronicBoardMessage_Stop(ElectronicBoardMessage *message) {
    if (message->active == TRUE) {
        message->active = FALSE;
        GFL_G3DActorUnbindAnim(message->actor, message->animation);
        GFL_G3DActorResetAnimFrame(message->actor, message->animation);
    }
}

BOOL GimmickGateZoneData_Load(GimmickGateZoneData *dest, u32 arcId, u32 fileId) {
    GFL_ArcSystemReadRange(dest, arcId, fileId, 0, 0x7c);
    return TRUE;
}

enum {
    STEP_SAVE_CAMERA,
    STEP_MOVE_TO_BOARD,
    STEP_WAIT_MOVE,
    STEP_WAIT_INPUT,
    STEP_RETURN_CAMERA,
    STEP_WAIT_RETURN,
    STEP_END,
};

GameEventReturnCode GimmickGateEvent_ViewBoard(GameEvent *event, u32 *state, void *data) {
    GimmickGateEventData *work = data;
    Field *field = work->field;
    FieldCamera *camera = Field_GetCameraSystem(field);
    FieldTaskManager *tasks = Field_GetTaskManager(field);
    u32 pitch;
    u32 yaw;
    fx32 zoom;
    VecFx32 offset;
    FieldTask *zoomTask;
    FieldTask *pitchTask;
    FieldTask *yawTask;
    FieldTask *offsetTask;
    u32 keys;

    switch (*state) {
    case STEP_SAVE_CAMERA:
        work->pitch = FieldCamera_CoordsGetPitch(camera);
        work->yaw = FieldCamera_CoordsGetYaw(camera);
        work->zoom = FieldCamera_CoordsGetZoom(camera);
        FieldCamera_CoordsGetTargetOffset(camera, &work->targetOffset);
        (*state)++;
        break;
    case STEP_MOVE_TO_BOARD:
        switch (GimmickGate_GetDirection(field)) {
        case DIR_DOWN:
        default:
            pitch = 0xee5;
            zoom = FX32_CONST(134);
            yaw = 0;
            offset.x = 0;
            offset.y = FX32_CONST(27);
            offset.z = FX32_CONST(-108);
            break;
        case DIR_RIGHT:
            pitch = 0xee5;
            zoom = FX32_CONST(134);
            yaw = 0x3fff;
            offset.x = FX32_CONST(-108);
            offset.y = FX32_CONST(27);
            offset.z = 0;
            break;
        }
        zoomTask = FieldCameraMoveTaskZoom_Create(field, work->duration, zoom);
        pitchTask = FieldCameraMoveTaskPitch_Callback(field, work->duration, pitch);
        yawTask = FieldCameraMoveTaskYaw_Callback(field, work->duration, yaw);
        offsetTask = FieldCameraMoveTaskTargetOffset_Create(field, work->duration, &offset);
        FieldTaskManager_AddTask(tasks, zoomTask, 0);
        FieldTaskManager_AddTask(tasks, pitchTask, 0);
        FieldTaskManager_AddTask(tasks, yawTask, 0);
        FieldTaskManager_AddTask(tasks, offsetTask, 0);
        (*state)++;
        break;
    case STEP_WAIT_MOVE:
        if (FieldTaskManager_IsIdle(tasks)) {
            (*state)++;
        }
        break;
    case STEP_WAIT_INPUT:
        keys = GCTX_HIDGetPressedKeys();
        if (keys & PAD_KEY_LEFT || keys & PAD_KEY_RIGHT || keys & PAD_KEY_DOWN || keys & PAD_BUTTON_B) {
            (*state)++;
        }
        break;
    case STEP_RETURN_CAMERA:
        zoomTask = FieldCameraMoveTaskZoom_Create(field, work->duration, work->zoom);
        pitchTask = FieldCameraMoveTaskPitch_Callback(field, work->duration, work->pitch);
        yawTask = FieldCameraMoveTaskYaw_Callback(field, work->duration, work->yaw);
        offsetTask = FieldCameraMoveTaskTargetOffset_Create(field, work->duration, &work->targetOffset);
        FieldTaskManager_AddTask(tasks, zoomTask, 0);
        FieldTaskManager_AddTask(tasks, pitchTask, 0);
        FieldTaskManager_AddTask(tasks, yawTask, 0);
        FieldTaskManager_AddTask(tasks, offsetTask, 0);
        (*state)++;
        break;
    case STEP_WAIT_RETURN:
        if (FieldTaskManager_IsIdle(tasks)) {
            (*state)++;
        }
        break;
    case STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *GimmickGateEvent_Create(GameSystem *gsys, Field *field, u32 duration) {
    GameEvent *event;
    GimmickGateEventData *data;

    event = GameEvent_Create(gsys, 0, GimmickGateEvent_ViewBoard, sizeof(struct GimmickGateEventData));
    data = GameEvent_GetData(event);
    data->gameSystem = gsys;
    data->field = field;
    data->duration = duration;
    return event;
}

BOOL GimmickGateBoardEntry_Load(GimmickGateBoardEntry *entry, u32 arcId, u32 fileId) {
    GFL_ArcSystemReadRange(entry, arcId, fileId, 0, 0x24);
    return TRUE;
}

BOOL GimmickGateBoardEntry_MatchesZone(GimmickGateBoardEntry *entry, u16 zone) {
    if (entry->zones[0] == ZONE_MAX && entry->zones[1] == ZONE_MAX && entry->zones[2] == ZONE_MAX &&
        entry->zones[3] == ZONE_MAX) {
        return TRUE;
    }
    if (entry->zones[0] == zone || entry->zones[1] == zone || entry->zones[2] == zone || entry->zones[3] == zone) {
        return TRUE;
    }
    return FALSE;
}

BOOL GimmickGateBoardEntry_MatchesVersion(GimmickGateBoardEntry *entry) {
    if (entry->version == GIMMICK_GATE_VERSION_ANY) {
        return TRUE;
    }
    if (entry->version == getGameVersion()) {
        return TRUE;
    }
    return FALSE;
}
