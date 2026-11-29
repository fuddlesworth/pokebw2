// The Battle Recorder's musical photo viewing screen: the player picks a Pokémon, downloads the musical photos with it
// from the Global Link, and looks through them, each with the profile of the player who sent it. The name is a guess:
// the ROM gives none, and br_core.c runs it as BATTLE_RECORDER_PROCID_MUSICAL_LOOK

#include "types.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_graphic.h"
#include "app/battle_recorder/battle_recorder_musical_look_proc.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "app/battle_recorder/battle_recorder_pokemon_search.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_sidebar.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_gf_overlay.h"
#include "musical/musical_shot_photo.h"
#include "system/game/game_data.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"

// The most photos downloaded at once
#define RECV_MAX 5

// The button graphics and the sub screen's BG, from br_res.c
#define BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_LOOK_BUTTON 6

typedef struct {
    BrPokeSearch *search;
    BrMsgWin *text;
    // The species picked in the search
    u16 species;
    u16 cnt;
    // The photo shown, in recv
    u16 idx;
    BrProfile *profile;
    MusShotPhoto *photo;
    BrBtn *btn;
    // The sub screen's text, which says whether the button shows the photo or the profile
    BrMsgWin *msgWin;
    // TRUE while the photo is shown, FALSE while its sender's profile is
    BOOL isPhoto;
    BrSeq *seq;
    BmpOamSys *bmpoam;
    PrintQueue *que;
    HeapID heapId;
    BattleRecorderMusicalLookProcParam *param;
    // For the main and the sub screen
    BrBallEffect *ballEffect[2];
    BattleRecorderMusicalShotRecv *recv[RECV_MAX];
    int recvNumber;
} BattleRecorderMusicalLookWork;

static BOOL BattleRecorderMusicalLook_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMusicalLook_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMusicalLook_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderMusicalLook_SequenceFadeIn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceReturn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceSearch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceTouch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceDownload(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceShowPhoto(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceReturnSearch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceDownloadEnd(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceStartDownload(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceChangePhoto(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_SequenceChangeView(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderMusicalLook_CreatePhoto(BattleRecorderMusicalLookWork *wk,
                                                  BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeletePhoto(BattleRecorderMusicalLookWork *wk,
                                                  BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_CreateButton(BattleRecorderMusicalLookWork *wk,
                                                   BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeleteButton(BattleRecorderMusicalLookWork *wk,
                                                   BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_CreateProfile(BattleRecorderMusicalLookWork *wk,
                                                    BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeleteProfile(BattleRecorderMusicalLookWork *wk,
                                                    BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_CreateSearch(BattleRecorderMusicalLookWork *wk,
                                                   BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeleteSearch(BattleRecorderMusicalLookWork *wk,
                                                   BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_CreateText(BattleRecorderMusicalLookWork *wk,
                                                 BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeleteText(BattleRecorderMusicalLookWork *wk,
                                                 BattleRecorderMusicalLookProcParam *param);
static BOOL BattleRecorderMusicalLook_GetTrgChange(BattleRecorderMusicalLookWork *wk, u32 x, u32 y);
static BOOL BattleRecorderMusicalLook_GetTrgLeft(BattleRecorderMusicalLookWork *wk, u32 x, u32 y);
static BOOL BattleRecorderMusicalLook_GetTrgRight(BattleRecorderMusicalLookWork *wk, u32 x, u32 y);

const GameProcFunctions BATTLE_RECORDER_MUSICAL_LOOK_PROC_FUNCTIONS = {
    BattleRecorderMusicalLook_ProcInit,
    BattleRecorderMusicalLook_ProcMain,
    BattleRecorderMusicalLook_ProcExit,
};

static BOOL BattleRecorderMusicalLook_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMusicalLookProcParam *p = param;
    BattleRecorderMusicalLookWork *wk;
    CellActorUnit *unit;
    int i;

    GFL_OvlLoad(OVERLAY_ID(209));
    GFL_OvlLoad(OVERLAY_ID(210));

    wk = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderMusicalLookWork),
                               BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(wk, 0, sizeof(BattleRecorderMusicalLookWork));
    wk->param = p;
    wk->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);

    wk->que = PrintQueue_CreateDefault(wk->heapId);
    unit = BattleRecorderGraphic_GetClunit(p->graphic);
    wk->bmpoam = BmpOam_Init(wk->heapId, unit);
    for (i = 0; i < 2; i++) {
        wk->ballEffect[i] = BattleRecorderBallEffect_Init(unit, p->res, i, wk->heapId);
    }
    BattleRecorderResource_LoadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_LOOK_BUTTON, wk->heapId);
    GFL_BGSystemSetBGEnabled(0, TRUE);

    BattleRecorderMusicalLook_CreateSearch(wk, p);

    wk->seq = BattleRecorderSequence_Init(wk, BattleRecorderMusicalLook_SequenceFadeIn, wk->heapId);
    return TRUE;
}

static BOOL BattleRecorderMusicalLook_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMusicalLookProcParam *p = param;
    BattleRecorderMusicalLookWork *wk = work;
    int i;

    BattleRecorderMusicalLook_DeletePhoto(wk, p);
    BattleRecorderMusicalLook_DeleteButton(wk, p);
    BattleRecorderMusicalLook_DeleteProfile(wk, p);
    BattleRecorderMusicalLook_DeleteSearch(wk, p);
    BattleRecorderMusicalLook_DeleteText(wk, p);
    BattleRecorderSequence_Exit(wk->seq);
    BattleRecorderMusicalLook_DeleteSearch(wk, p);
    BattleRecorderResource_UnloadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_LOOK_BUTTON);
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(wk->ballEffect[i]);
    }
    BmpOam_Exit(wk->bmpoam);
    PrintQueue_Free(wk->que);

    GFL_ProcReleaseSubsystem(proc);
    GFL_OvlUnload(OVERLAY_ID(209));
    GFL_OvlUnload(OVERLAY_ID(210));
    return TRUE;
}

static BOOL BattleRecorderMusicalLook_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderMusicalLookWork *wk = work;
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
    if (wk->msgWin != NULL) {
        BattleRecorderMessageWindow_Main(wk->msgWin);
    }
    if (wk->profile != NULL) {
        BattleRecorderProfile_Main(wk->profile);
    }
    if (wk->text != NULL) {
        BattleRecorderText_Main(wk->text);
    }
    if (wk->photo != NULL) {
        MusicalShotPhoto_Main(wk->photo);
    }
    return FALSE;
}

// Waits for the search's text, fades in, then lets the player search
static void BattleRecorderMusicalLook_SequenceFadeIn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_PRINT_WAIT,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_PRINT_WAIT:
        if (BattleRecorderPokemonSearch_PrintMain(wk->search)) {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
            *p_sequence = SEQUENCE_FADEIN_WAIT;
        }
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceSearch);
        break;
    }
}

// Fades out and goes back to the menu
static void BattleRecorderMusicalLook_SequenceReturn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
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

// Runs the search until the player picks a Pokémon or goes back
static void BattleRecorderMusicalLook_SequenceSearch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderMusicalLookWork *wk = p_work_adrs;
    u16 species;
    u32 select;

    BattleRecorderPokemonSearch_Main(wk->search);
    select = BattleRecorderPokemonSearch_GetSelect(wk->search, &species);
    switch (select) {
    case BATTLE_RECORDER_POKESEARCH_SELECT_NONE:
        break;
    case BATTLE_RECORDER_POKESEARCH_SELECT_DECIDE:
        wk->species = species;
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceStartDownload);
        break;
    default:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceReturn);
        break;
    }
}

// Waits for the player to touch the return button, the button that swaps the photo and the profile, or the arrows
static void BattleRecorderMusicalLook_SequenceTouch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderMusicalLookWork *wk = p_work_adrs;
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        if (BattleRecorderButton_GetTrg(wk->btn, x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceReturnSearch);
        }
        if (BattleRecorderMusicalLook_GetTrgChange(wk, x, y)) {
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceChangeView);
        }
        if (BattleRecorderMusicalLook_GetTrgLeft(wk, x, y)) {
            if (wk->idx - 1 < 0) {
                wk->idx = wk->recvNumber - 1;
            } else {
                wk->idx--;
            }
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceChangePhoto);
        }
        if (BattleRecorderMusicalLook_GetTrgRight(wk, x, y)) {
            wk->idx++;
            wk->idx %= wk->recvNumber;
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceChangePhoto);
        }
    }
}

// Downloads the photos with the Pokémon, then shows them or the result
static void BattleRecorderMusicalLook_SequenceDownload(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_DOWNLOAD_START,
        SEQUENCE_DOWNLOAD_WAIT,
        SEQUENCE_RESULT,
        SEQUENCE_TOUCH_WAIT,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_DOWNLOAD_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.species = wk->species;
        wk->cnt = 0;
        BattleRecorderNet_StartRequest(wk->param->net, BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_MUSICAL_SHOT, &req);
        *p_sequence = SEQUENCE_DOWNLOAD_WAIT;
        break;
    }
    case SEQUENCE_DOWNLOAD_WAIT:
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
            if (BattleRecorderNet_GetDownloadMusicalShot(wk->param->net, wk->recv, RECV_MAX, &wk->recvNumber) &&
                wk->recvNumber != 0) {
                wk->idx = 0;
                BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceShowPhoto);
            } else {
                // No photo has the Pokémon
                *p_sequence = SEQUENCE_TOUCH_WAIT;
                BattleRecorderText_Print(wk->text, wk->param->res, 0x14d);
            }
        } else {
            *p_sequence = SEQUENCE_TOUCH_WAIT;
            BattleRecorderText_Print(wk->text, wk->param->res, messageID);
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
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceDownloadEnd);
        }
        break;
    }
}

// Shows the first photo and the button
static void BattleRecorderMusicalLook_SequenceShowPhoto(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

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
    case SEQUENCE_CHANGE_SCREEN:
        BattleRecorderMusicalLook_DeleteText(wk, wk->param);
        BattleRecorderMusicalLook_CreatePhoto(wk, wk->param);
        BattleRecorderMusicalLook_CreateButton(wk, wk->param);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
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
        wk->isPhoto = TRUE;
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceTouch);
        break;
    }
}

// Leaves the photos for the search again
static void BattleRecorderMusicalLook_SequenceReturnSearch(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        if (wk->isPhoto) {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        } else {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        }
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN:
        BattleRecorderMusicalLook_DeleteProfile(wk, wk->param);
        BattleRecorderMusicalLook_DeletePhoto(wk, wk->param);
        BattleRecorderMusicalLook_DeleteButton(wk, wk->param);
        BattleRecorderMusicalLook_CreateSearch(wk, wk->param);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        if (wk->isPhoto) {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        } else {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        }
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceSearch);
        break;
    }
}

// Goes back to the search after the download's result
static void BattleRecorderMusicalLook_SequenceDownloadEnd(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_PRINT_WAIT,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN:
        BattleRecorderMusicalLook_DeleteText(wk, wk->param);
        BattleRecorderMusicalLook_CreateSearch(wk, wk->param);
        *p_sequence = SEQUENCE_PRINT_WAIT;
        break;
    case SEQUENCE_PRINT_WAIT:
        if (BattleRecorderPokemonSearch_PrintMain(wk->search)) {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
            *p_sequence = SEQUENCE_FADEIN_WAIT;
        }
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceSearch);
        break;
    }
}

// Leaves the search for the download's screen
static void BattleRecorderMusicalLook_SequenceStartDownload(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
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

        BattleRecorderMusicalLook_DeleteSearch(wk, wk->param);
        BattleRecorderMusicalLook_CreateText(wk, wk->param);
        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT, &pos);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    }
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceDownload);
        break;
    }
}

// Shows the next or the previous photo, or its sender's profile
static void BattleRecorderMusicalLook_SequenceChangePhoto(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        if (wk->isPhoto) {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
                                         BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        } else {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        }
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN:
        if (wk->isPhoto) {
            BattleRecorderMusicalLook_DeleteProfile(wk, wk->param);
            BattleRecorderMusicalLook_DeletePhoto(wk, wk->param);
            BattleRecorderMusicalLook_CreatePhoto(wk, wk->param);
        } else {
            BattleRecorderMusicalLook_DeleteProfile(wk, wk->param);
            BattleRecorderMusicalLook_DeletePhoto(wk, wk->param);
            BattleRecorderMusicalLook_CreateProfile(wk, wk->param);
        }
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        if (wk->isPhoto) {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
                                         BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_IN);
        } else {
            BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_IN);
        }
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceTouch);
        break;
    }
}

// Swaps the photo and its sender's profile
static void BattleRecorderMusicalLook_SequenceChangeView(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
                                     BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN: {
        BOOL isPhoto = wk->photo != NULL;
        Font *font;
        MsgData *msg;
        u32 messageID;

        if (isPhoto) {
            BattleRecorderMusicalLook_DeletePhoto(wk, wk->param);
            BattleRecorderMusicalLook_CreateProfile(wk, wk->param);
        } else {
            BattleRecorderMusicalLook_DeleteProfile(wk, wk->param);
            BattleRecorderMusicalLook_CreatePhoto(wk, wk->param);
        }

        font = BattleRecorderResource_GetFont(wk->param->res);
        msg = BattleRecorderResource_GetMessageData(wk->param->res);
        if (isPhoto) {
            wk->isPhoto = FALSE;
            messageID = 0x72;
        } else {
            wk->isPhoto = TRUE;
            messageID = 0x71;
        }
        BattleRecorderMessageWindow_Print(wk->msgWin, msg, messageID, font, 0x3da0);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    }
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(wk->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
                                     BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(wk->param->fade)) {
            *p_sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderMusicalLook_SequenceTouch);
        break;
    }
}

// Shows the photo on the main screen in place of its BG and sidebars
static void BattleRecorderMusicalLook_CreatePhoto(BattleRecorderMusicalLookWork *wk,
                                                  BattleRecorderMusicalLookProcParam *param) {
    if (wk->photo == NULL) {
        BattleRecorderSidebar_SetVisible(param->sidebar, CELL_ACTOR_SURFACE_MAIN, FALSE);
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M);
        BattleRecorderResource_UnloadCommonPltt(param->res, CELL_ACTOR_VRAM_MAIN);
        BattleRecorderGraphic_StartMain3D(param->graphic, wk->heapId);
        wk->photo = MusicalShotPhoto_Create(&wk->recv[wk->idx]->shot, wk->heapId);
    }
}

static void BattleRecorderMusicalLook_DeletePhoto(BattleRecorderMusicalLookWork *wk,
                                                  BattleRecorderMusicalLookProcParam *param) {
    if (wk->photo != NULL) {
        MusicalShotPhoto_Delete(wk->photo);
        wk->photo = NULL;
        BattleRecorderGraphic_EndMain3D(param->graphic, wk->heapId);
        BattleRecorderResource_LoadCommonPltt(param->res, CELL_ACTOR_VRAM_MAIN, wk->heapId);
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M, wk->heapId);
        BattleRecorderSidebar_SetVisible(param->sidebar, CELL_ACTOR_SURFACE_MAIN, TRUE);
    }
}

// The return button and the text over the button that swaps the photo and the profile, on the sub screen
static void BattleRecorderMusicalLook_CreateButton(BattleRecorderMusicalLookWork *wk,
                                                   BattleRecorderMusicalLookProcParam *param) {
    CellActorUnit *unit;
    Font *font;
    MsgData *msg;
    BOOL ret;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;

    if (wk->msgWin == NULL) {
        font = BattleRecorderResource_GetFont(param->res);
        msg = BattleRecorderResource_GetMessageData(param->res);
        unit = BattleRecorderGraphic_GetClunit(param->graphic);

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = 80;
        setup.y = 168;
        setup.sequence = 0;
        setup.priority = 1;
        unit = BattleRecorderGraphic_GetClunit(param->graphic);
        ret = BattleRecorderResource_GetObjData(param->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_LOOK_BUTTON, &obj);
        GFL_ASSERT(ret);
        wk->btn = BattleRecorderButton_InitEx(&setup, 4, 96, CELL_ACTOR_SURFACE_SUB, unit, wk->bmpoam, font, msg, &obj,
                                              wk->heapId);

        wk->msgWin = BattleRecorderMessageWindow_Init(4, 8, 3, 16, 2, 14, wk->que, wk->heapId);
        BattleRecorderMessageWindow_Print(wk->msgWin, msg, 0x71, font, 0x3da0);
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK, wk->heapId);
    }
}

static void BattleRecorderMusicalLook_DeleteButton(BattleRecorderMusicalLookWork *wk,
                                                   BattleRecorderMusicalLookProcParam *param) {
    if (wk->msgWin != NULL) {
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK);
        BattleRecorderButton_Exit(wk->btn);
        wk->btn = NULL;
        BattleRecorderMessageWindow_Exit(wk->msgWin);
        wk->msgWin = NULL;
        // The BG is unloaded a second time
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK);
    }
}

// The profile of the photo's sender, on the main screen
static void BattleRecorderMusicalLook_CreateProfile(BattleRecorderMusicalLookWork *wk,
                                                    BattleRecorderMusicalLookProcParam *param) {
    Font *font;
    MsgData *msg;

    if (wk->profile == NULL) {
        font = BattleRecorderResource_GetFont(param->res);
        msg = BattleRecorderResource_GetMessageData(param->res);
        wk->profile = BattleRecorderProfile_Init((GdsProfile *)wk->recv[wk->idx]->profile, param->res,
                                                 BattleRecorderGraphic_GetClunit(param->graphic), wk->que,
                                                 BATTLE_RECORDER_PROFILE_TYPE_UNION, wk->heapId);
        BattleRecorderMessageWindow_Print(wk->msgWin, msg, 0x72, font, 0x3da0);
    }
}

static void BattleRecorderMusicalLook_DeleteProfile(BattleRecorderMusicalLookWork *wk,
                                                    BattleRecorderMusicalLookProcParam *param) {
    if (wk->profile != NULL) {
        BattleRecorderProfile_Exit(wk->profile);
        wk->profile = NULL;
    }
}

static void BattleRecorderMusicalLook_CreateSearch(BattleRecorderMusicalLookWork *wk,
                                                   BattleRecorderMusicalLookProcParam *param) {
    CellActorUnit *unit;

    if (wk->search == NULL) {
        unit = BattleRecorderGraphic_GetClunit(param->graphic);
        if (wk->text == NULL) {
            wk->text = BattleRecorderText_Init(param->res, wk->que, wk->heapId);
        }
        BattleRecorderText_Print(wk->text, param->res, 0x2c);
        wk->search = BattleRecorderPokemonSearch_Init(GameData_GetPokedex(param->gameData), param->res, unit,
                                                      wk->bmpoam, param->fade, wk->ballEffect[CELL_ACTOR_SURFACE_MAIN],
                                                      wk->ballEffect[CELL_ACTOR_SURFACE_SUB], wk->heapId);
        BattleRecorderPokemonSearch_StartUp(wk->search);
    }
}

static void BattleRecorderMusicalLook_DeleteSearch(BattleRecorderMusicalLookWork *wk,
                                                   BattleRecorderMusicalLookProcParam *param) {
    if (wk->search != NULL) {
        BattleRecorderPokemonSearch_CleanUp(wk->search);
        BattleRecorderPokemonSearch_Exit(wk->search);
        wk->search = NULL;
        GFL_BGSystemLoadScript(4);
        if (wk->text != NULL) {
            BattleRecorderText_Exit(wk->text, param->res);
            wk->text = NULL;
        }
    }
}

// The text that the photos are being downloaded
static void BattleRecorderMusicalLook_CreateText(BattleRecorderMusicalLookWork *wk,
                                                 BattleRecorderMusicalLookProcParam *param) {
    if (wk->text == NULL) {
        wk->text = BattleRecorderText_Init(param->res, wk->que, wk->heapId);
    }
    BattleRecorderText_Print(wk->text, param->res, 0x146);
}

static void BattleRecorderMusicalLook_DeleteText(BattleRecorderMusicalLookWork *wk,
                                                 BattleRecorderMusicalLookProcParam *param) {
    if (wk->text != NULL) {
        BattleRecorderText_Exit(wk->text, param->res);
        wk->text = NULL;
    }
}

// The button over the photo that swaps it and the profile
static BOOL BattleRecorderMusicalLook_GetTrgChange(BattleRecorderMusicalLookWork *wk, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 64) <= (u32)(184 - 64)) & ((u32)(y - 16) <= (u32)(48 - 16));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

static BOOL BattleRecorderMusicalLook_GetTrgLeft(BattleRecorderMusicalLookWork *wk, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 24) <= (u32)(64 - 24)) & ((u32)(y - 64) <= (u32)(104 - 64));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

static BOOL BattleRecorderMusicalLook_GetTrgRight(BattleRecorderMusicalLookWork *wk, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 184) <= (u32)(224 - 184)) & ((u32)(y - 64) <= (u32)(104 - 64));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(wk->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}
