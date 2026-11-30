// The Battle Recorder's musical photo sending screen: it shows the photo of the player's last musical with the buttons
// to go back or to send it to the Global Link, and sends it. The name is a guess: the ROM gives none, and br_core.c
// runs it as BATTLE_RECORDER_PROCID_MUSICAL_SEND

#include "types.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_graphic.h"
#include "app/battle_recorder/battle_recorder_musical_send_proc.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_sidebar.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_gf_overlay.h"
#include "musical/musical_shot_photo.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"

// The buttons on the sub screen
enum {
    BUTTON_RETURN,
    BUTTON_SEND,
    BUTTON_MAX,
};

// The button graphics, from br_res.c
#define BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_SEND_BUTTON 6

typedef struct {
    MusicalShotPhoto *photo;
    BattleRecorderButton *button[BUTTON_MAX];
    BattleRecorderSequence *seq;
    BattleRecorderMessageWindow *text;
    // For the main and the sub screen
    BattleRecorderBallEffect *ballEffect[2];
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    HeapID heapId;
    MusicalShot *shot;
    u32 cnt;
    BattleRecorderMusicalSendProcParam *param;
} BattleRecorderMusicalSendWork;

static BOOL BattleRecorderMusicalSend_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMusicalSend_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMusicalSend_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderMusicalSend_SequenceFadeIn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderMusicalSend_SequenceReturn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderMusicalSend_SequenceTouch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress);
static void BattleRecorderMusicalSend_SequenceSend(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress);
static void BattleRecorderMusicalSend_CreatePhoto(BattleRecorderMusicalSendWork *work,
                                                  BattleRecorderMusicalSendProcParam *param);
static void BattleRecorderMusicalSend_DeletePhoto(BattleRecorderMusicalSendWork *work,
                                                  BattleRecorderMusicalSendProcParam *param);
static void BattleRecorderMusicalSend_CreateButtons(BattleRecorderMusicalSendWork *work,
                                                    BattleRecorderMusicalSendProcParam *param);
static void BattleRecorderMusicalSend_DeleteButtons(BattleRecorderMusicalSendWork *work,
                                                    BattleRecorderMusicalSendProcParam *param);

const GameProcFunctions BATTLE_RECORDER_MUSICAL_SEND_PROC_FUNCTIONS = {
    BattleRecorderMusicalSend_ProcInit,
    BattleRecorderMusicalSend_ProcMain,
    BattleRecorderMusicalSend_ProcExit,
};

static BOOL BattleRecorderMusicalSend_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMusicalSendProcParam *p = param;
    BattleRecorderMusicalSendWork *work;
    CellActorUnit *unit;
    int i;

    GFL_OvlLoad(OVERLAY_ID(209));
    GFL_OvlLoad(OVERLAY_ID(210));

    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderMusicalSendWork),
                                 BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderMusicalSendWork));
    work->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);
    work->param = p;

    work->que = PrintQueue_CreateDefault(work->heapId);
    unit = BattleRecorderGraphic_GetCellActorUnit(p->graphic);
    work->bmpoam = BmpOam_Init(work->heapId, unit);
    for (i = 0; i < 2; i++) {
        work->ballEffect[i] = BattleRecorderBallEffect_Init(unit, p->res, i, work->heapId);
    }
    work->shot = MusicalSave_GetShot(getAddressOfMusicalDataInfo(GameData_GetSaveControl(p->gameData)));

    BattleRecorderMusicalSend_CreatePhoto(work, p);
    BattleRecorderMusicalSend_CreateButtons(work, p);

    work->seq = BattleRecorderSequence_Init(work, BattleRecorderMusicalSend_SequenceFadeIn, work->heapId);
    return TRUE;
}

static BOOL BattleRecorderMusicalSend_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMusicalSendProcParam *p = param;
    BattleRecorderMusicalSendWork *work = data;
    int i;

    BattleRecorderSequence_Exit(work->seq);
    BattleRecorderMusicalSend_DeleteButtons(work, p);
    BattleRecorderMusicalSend_DeletePhoto(work, p);
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(work->ballEffect[i]);
    }
    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, p->res);
        work->text = NULL;
    }
    BmpOam_Exit(work->bmpoam);
    PrintQueue_Free(work->que);

    GFL_ProcReleaseSubsystem(proc);
    GFL_OvlUnload(OVERLAY_ID(209));
    GFL_OvlUnload(OVERLAY_ID(210));
    return TRUE;
}

static BOOL BattleRecorderMusicalSend_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMusicalSendWork *work = data;
    int i;

    if (BattleRecorderNet_CheckError(work->param->net) == BATTLE_RECORDER_NET_ERROR_FAILED) {
        BattleRecorderProcSystem_Abort(work->param->procSystem);
        return TRUE;
    }

    BattleRecorderSequence_Main(work->seq);
    if (BattleRecorderSequence_IsEnd(work->seq)) {
        return TRUE;
    }

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Main(work->ballEffect[i]);
    }
    PrintQueue_Main(work->que);
    if (work->text != NULL) {
        BattleRecorderText_Main(work->text);
    }
    if (work->photo != NULL) {
        MusicalShotPhoto_Main(work->photo);
    }
    return FALSE;
}

// Fades in, then waits for a button
static void BattleRecorderMusicalSend_SequenceFadeIn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalSendWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalSend_SequenceTouch);
        break;
    }
}

// Fades out and goes back to the menu
static void BattleRecorderMusicalSend_SequenceReturn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderMusicalSendWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSequence_End(work->seq);
        BattleRecorderProcSystem_Pop(work->param->procSystem);
        break;
    }
}

// Waits for the player to touch a button
static void BattleRecorderMusicalSend_SequenceTouch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress) {
    BattleRecorderMusicalSendWork *work = workAddress;
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        if (BattleRecorderButton_GetTrg(work->button[BUTTON_RETURN], x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            work->param->isSend = FALSE;
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalSend_SequenceReturn);
        }
        if (BattleRecorderButton_GetTrg(work->button[BUTTON_SEND], x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            work->param->isSend = TRUE;
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalSend_SequenceSend);
        }
    }
}

// Sends the photo, shows the result and goes back to the menu
static void BattleRecorderMusicalSend_SequenceSend(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                   void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_SEND_START,
        SEQUENCE_SEND_WAIT,
        SEQUENCE_RESULT,
        SEQUENCE_TOUCH_WAIT,
        SEQUENCE_END_FADEOUT_START,
        SEQUENCE_END_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderMusicalSendWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN: {
        BattleRecorderPoint pos;

        BattleRecorderMusicalSend_DeleteButtons(work, work->param);
        BattleRecorderMusicalSend_DeletePhoto(work, work->param);
        work->text = BattleRecorderText_Init(work->param->res, work->que, work->heapId);
        BattleRecorderText_Print(work->text, work->param->res, 0x145);
        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT,
                                       &pos);
        *sequence = SEQUENCE_FADEIN_START;
        break;
    }
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_SEND_START;
        }
        break;
    case SEQUENCE_SEND_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.data = work->shot;
        BattleRecorderNet_StartRequest(work->param->net, BATTLE_RECORDER_NET_REQUEST_UPLOAD_MUSICAL_SHOT, &req);
        work->cnt = 0;
        *sequence = SEQUENCE_SEND_WAIT;
        break;
    }
    case SEQUENCE_SEND_WAIT:
        // The balls turn for at least 96 frames
        work->cnt++;
        if (BattleRecorderNet_IsRequestEnd(work->param->net) && work->cnt > 96) {
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *sequence = SEQUENCE_RESULT;
        }
        break;
    case SEQUENCE_RESULT: {
        u32 messageID;

        if (!BattleRecorderNet_GetResultMessage(work->param->net, &messageID)) {
            *sequence = SEQUENCE_END_FADEOUT_START;
        } else {
            BattleRecorderText_Print(work->text, work->param->res, messageID);
            *sequence = SEQUENCE_TOUCH_WAIT;
        }
        break;
    }
    case SEQUENCE_TOUCH_WAIT:
        if (GFL_HIDIsTouchPressed()) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            *sequence = SEQUENCE_END_FADEOUT_START;
        }
        break;
    case SEQUENCE_END_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_END_FADEOUT_WAIT;
        break;
    case SEQUENCE_END_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSequence_End(sequenceWork);
        BattleRecorderProcSystem_Pop(work->param->procSystem);
        break;
    }
}

// Shows the photo on the main screen in place of its BG and sidebars
static void BattleRecorderMusicalSend_CreatePhoto(BattleRecorderMusicalSendWork *work,
                                                  BattleRecorderMusicalSendProcParam *param) {
    if (work->photo == NULL) {
        BattleRecorderSidebar_SetVisible(param->sidebar, CELL_ACTOR_SURFACE_MAIN, FALSE);
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M);
        BattleRecorderResource_UnloadCommonPltt(param->res, CELL_ACTOR_VRAM_MAIN);
        BattleRecorderGraphic_StartMain3D(param->graphic, work->heapId);
        work->photo = MusicalShotPhoto_Create(work->shot, work->heapId);
    }
}

static void BattleRecorderMusicalSend_DeletePhoto(BattleRecorderMusicalSendWork *work,
                                                  BattleRecorderMusicalSendProcParam *param) {
    if (work->photo != NULL) {
        MusicalShotPhoto_Delete(work->photo);
        work->photo = NULL;
        BattleRecorderGraphic_EndMain3D(param->graphic, work->heapId);
        BattleRecorderResource_LoadCommonPltt(param->res, CELL_ACTOR_VRAM_MAIN, work->heapId);
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M, work->heapId);
        BattleRecorderSidebar_SetVisible(param->sidebar, CELL_ACTOR_SURFACE_MAIN, TRUE);
    }
}

static void BattleRecorderMusicalSend_CreateButtons(BattleRecorderMusicalSendWork *work,
                                                    BattleRecorderMusicalSendProcParam *param) {
    CellActorUnit *unit;
    Font *font;
    MessageData *msg;
    int i;
    u32 messageID;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;

    if (work->button[0] == NULL) {
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_SEND, work->heapId);
        BattleRecorderResource_LoadOBJ(param->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_SEND_BUTTON, work->heapId);
        font = BattleRecorderResource_GetFont(param->res);
        msg = BattleRecorderResource_GetMessageData(param->res);

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.y = 168;
        setup.priority = 1;
        unit = BattleRecorderGraphic_GetCellActorUnit(param->graphic);
        BattleRecorderResource_GetObjData(param->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_SEND_BUTTON, &obj);

        for (i = 0; i < BUTTON_MAX; i++) {
            if (i == BUTTON_RETURN) {
                messageID = 4;
                setup.x = 32;
                setup.sequence = 0;
            } else {
                messageID = 43;
                setup.x = 128;
                setup.sequence = 4;
            }
            work->button[i] = BattleRecorderButton_InitEx(&setup, messageID, 96, CELL_ACTOR_SURFACE_SUB, unit,
                                                          work->bmpoam, font, msg, &obj, work->heapId);
        }
    }
}

static void BattleRecorderMusicalSend_DeleteButtons(BattleRecorderMusicalSendWork *work,
                                                    BattleRecorderMusicalSendProcParam *param) {
    int i;

    if (work->button[0] != NULL) {
        BattleRecorderResource_UnloadOBJ(param->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_SEND_BUTTON);
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_SEND);
        for (i = 0; i < BUTTON_MAX; i++) {
            BattleRecorderButton_Exit(work->button[i]);
            work->button[i] = NULL;
        }
    }
}
