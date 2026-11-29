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
    MusShotPhoto *photo;
    BrBtn *btn[BUTTON_MAX];
    BrSeq *seq;
    BrMsgWin *text;
    // For the main and the sub screen
    BrBallEffect *ballEffect[2];
    BmpOamSys *bmpoam;
    PrintQueue *que;
    HeapID heapId;
    MusicalShot *shot;
    u32 cnt;
    BattleRecorderMusicalSendProcParam *param;
} BattleRecorderMusicalSendWork;

static BOOL BattleRecorderMusicalSend_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMusicalSend_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMusicalSend_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderMusicalSend_SequenceFadeIn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalSend_SequenceReturn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalSend_SequenceTouch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalSend_SequenceSend(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalSend_CreatePhoto(BattleRecorderMusicalSendWork *wk,
                                                  BattleRecorderMusicalSendProcParam *param);
static void BattleRecorderMusicalSend_DeletePhoto(BattleRecorderMusicalSendWork *wk,
                                                  BattleRecorderMusicalSendProcParam *param);
static void BattleRecorderMusicalSend_CreateButtons(BattleRecorderMusicalSendWork *wk,
                                                    BattleRecorderMusicalSendProcParam *param);
static void BattleRecorderMusicalSend_DeleteButtons(BattleRecorderMusicalSendWork *wk,
                                                    BattleRecorderMusicalSendProcParam *param);

const GameProcFunctions BATTLE_RECORDER_MUSICAL_SEND_PROC_FUNCTIONS = {
    BattleRecorderMusicalSend_ProcInit,
    BattleRecorderMusicalSend_ProcMain,
    BattleRecorderMusicalSend_ProcExit,
};

static BOOL BattleRecorderMusicalSend_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMusicalSendProcParam *p = param;
    BattleRecorderMusicalSendWork *wk;
    CellActorUnit *unit;
    int i;

    GFL_OvlLoad(OVERLAY_ID(209));
    GFL_OvlLoad(OVERLAY_ID(210));

    wk = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderMusicalSendWork),
                               BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(wk, 0, sizeof(BattleRecorderMusicalSendWork));
    wk->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);
    wk->param = p;

    wk->que = PrintQueue_CreateDefault(wk->heapId);
    unit = BattleRecorderGraphic_GetClunit(p->graphic);
    wk->bmpoam = BmpOam_Init(wk->heapId, unit);
    for (i = 0; i < 2; i++) {
        wk->ballEffect[i] = BattleRecorderBallEffect_Init(unit, p->res, i, wk->heapId);
    }
    wk->shot = MusicalSave_GetShot(getAddressOfMusicalDataInfo(GameData_GetSaveControl(p->gameData)));

    BattleRecorderMusicalSend_CreatePhoto(wk, p);
    BattleRecorderMusicalSend_CreateButtons(wk, p);

    wk->seq = BattleRecorderSequence_Init(wk, BattleRecorderMusicalSend_SequenceFadeIn, wk->heapId);
    return TRUE;
}

static BOOL BattleRecorderMusicalSend_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMusicalSendProcParam *p = param;
    BattleRecorderMusicalSendWork *wk = work;
    int i;

    BattleRecorderSequence_Exit(wk->seq);
    BattleRecorderMusicalSend_DeleteButtons(wk, p);
    BattleRecorderMusicalSend_DeletePhoto(wk, p);
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(wk->ballEffect[i]);
    }
    if (wk->text != NULL) {
        BattleRecorderText_Exit(wk->text, p->res);
        wk->text = NULL;
    }
    BmpOam_Exit(wk->bmpoam);
    PrintQueue_Free(wk->que);

    GFL_ProcReleaseSubsystem(proc);
    GFL_OvlUnload(OVERLAY_ID(209));
    GFL_OvlUnload(OVERLAY_ID(210));
    return TRUE;
}

static BOOL BattleRecorderMusicalSend_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMusicalSendWork *wk = work;
    int i;

    if (BattleRecorderNet_CheckError(wk->param->net) == BATTLE_RECORDER_NET_ERROR_FAILED) {
        BattleRecorderProcSystem_Abort(wk->param->procSystem);
        return TRUE;
    }

    BattleRecorderSequence_Main(wk->seq);
    if (BattleRecorderSequence_IsEnd(wk->seq)) {
        return TRUE;
    }

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Main(wk->ballEffect[i]);
    }
    PrintQueue_Main(wk->que);
    if (wk->text != NULL) {
        BattleRecorderText_Main(wk->text);
    }
    if (wk->photo != NULL) {
        MusicalShotPhoto_Main(wk->photo);
    }
    return FALSE;
}

// Fades in, then waits for a button
static void BattleRecorderMusicalSend_SequenceFadeIn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalSendWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalSend_SequenceTouch);
        break;
    }
}

// Fades out and goes back to the menu
static void BattleRecorderMusicalSend_SequenceReturn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderMusicalSendWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSequence_End(wk->seq);
        BattleRecorderProcSystem_Pop(wk->param->procSystem);
        break;
    }
}

// Waits for the player to touch a button
static void BattleRecorderMusicalSend_SequenceTouch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderMusicalSendWork *wk = p_work_adrs;
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        if (BattleRecorderButton_GetTrg(wk->btn[BUTTON_RETURN], x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            wk->param->isSend = FALSE;
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalSend_SequenceReturn);
        }
        if (BattleRecorderButton_GetTrg(wk->btn[BUTTON_SEND], x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            wk->param->isSend = TRUE;
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalSend_SequenceSend);
        }
    }
}

// Sends the photo, shows the result and goes back to the menu
static void BattleRecorderMusicalSend_SequenceSend(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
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
    BattleRecorderMusicalSendWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN: {
        BattleRecorderPoint pos;

        BattleRecorderMusicalSend_DeleteButtons(wk, wk->param);
        BattleRecorderMusicalSend_DeletePhoto(wk, wk->param);
        wk->text = BattleRecorderText_Init(wk->param->res, wk->que, wk->heapId);
        BattleRecorderText_Print(wk->text, wk->param->res, 0x145);
        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT, &pos);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    }
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_SEND_START;
        }
        break;
    case SEQUENCE_SEND_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.data = wk->shot;
        BattleRecorderNet_StartRequest(wk->param->net, BATTLE_RECORDER_NET_REQUEST_UPLOAD_MUSICAL_SHOT, &req);
        wk->cnt = 0;
        *p_sequence = SEQUENCE_SEND_WAIT;
        break;
    }
    case SEQUENCE_SEND_WAIT:
        // The balls turn for at least 96 frames
        wk->cnt++;
        if (BattleRecorderNet_IsRequestEnd(wk->param->net) && wk->cnt > 96) {
            BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *p_sequence = SEQUENCE_RESULT;
        }
        break;
    case SEQUENCE_RESULT: {
        u32 messageID;

        if (!BattleRecorderNet_GetResultMessage(wk->param->net, &messageID)) {
            *p_sequence = SEQUENCE_END_FADEOUT_START;
        } else {
            BattleRecorderText_Print(wk->text, wk->param->res, messageID);
            *p_sequence = SEQUENCE_TOUCH_WAIT;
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
            BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            *p_sequence = SEQUENCE_END_FADEOUT_START;
        }
        break;
    case SEQUENCE_END_FADEOUT_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_END_FADEOUT_WAIT;
        break;
    case SEQUENCE_END_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSequence_End(p_seqwk);
        BattleRecorderProcSystem_Pop(wk->param->procSystem);
        break;
    }
}

// Shows the photo on the main screen in place of its BG and sidebars
static void BattleRecorderMusicalSend_CreatePhoto(BattleRecorderMusicalSendWork *wk,
                                                  BattleRecorderMusicalSendProcParam *param) {
    if (wk->photo == NULL) {
        BattleRecorderSidebar_SetVisible(param->sidebar, CELL_ACTOR_SURFACE_MAIN, FALSE);
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M);
        BattleRecorderResource_UnloadCommonPltt(param->res, CELL_ACTOR_VRAM_MAIN);
        BattleRecorderGraphic_StartMain3D(param->graphic, wk->heapId);
        wk->photo = MusicalShotPhoto_Create(wk->shot, wk->heapId);
    }
}

static void BattleRecorderMusicalSend_DeletePhoto(BattleRecorderMusicalSendWork *wk,
                                                  BattleRecorderMusicalSendProcParam *param) {
    if (wk->photo != NULL) {
        MusicalShotPhoto_Delete(wk->photo);
        wk->photo = NULL;
        BattleRecorderGraphic_EndMain3D(param->graphic, wk->heapId);
        BattleRecorderResource_LoadCommonPltt(param->res, CELL_ACTOR_VRAM_MAIN, wk->heapId);
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M, wk->heapId);
        BattleRecorderSidebar_SetVisible(param->sidebar, CELL_ACTOR_SURFACE_MAIN, TRUE);
    }
}

static void BattleRecorderMusicalSend_CreateButtons(BattleRecorderMusicalSendWork *wk,
                                                    BattleRecorderMusicalSendProcParam *param) {
    CellActorUnit *unit;
    Font *font;
    MsgData *msg;
    int i;
    u32 messageID;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;

    if (wk->btn[0] == NULL) {
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_SEND, wk->heapId);
        BattleRecorderResource_LoadOBJ(param->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_SEND_BUTTON, wk->heapId);
        font = BattleRecorderResource_GetFont(param->res);
        msg = BattleRecorderResource_GetMessageData(param->res);

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.y = 168;
        setup.priority = 1;
        unit = BattleRecorderGraphic_GetClunit(param->graphic);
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
            wk->btn[i] = BattleRecorderButton_InitEx(&setup, messageID, 96, CELL_ACTOR_SURFACE_SUB, unit, wk->bmpoam,
                                                     font, msg, &obj, wk->heapId);
        }
    }
}

static void BattleRecorderMusicalSend_DeleteButtons(BattleRecorderMusicalSendWork *wk,
                                                    BattleRecorderMusicalSendProcParam *param) {
    int i;

    if (wk->btn[0] != NULL) {
        BattleRecorderResource_UnloadOBJ(param->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_SEND_BUTTON);
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_SEND);
        for (i = 0; i < BUTTON_MAX; i++) {
            BattleRecorderButton_Exit(wk->btn[i]);
            wk->btn[i] = NULL;
        }
    }
}
