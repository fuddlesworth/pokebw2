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
    BattleRecorderPokemonSearch *search;
    BattleRecorderMessageWindow *text;
    // The species picked in the search
    u16 species;
    u16 cnt;
    // The photo shown, in recv
    u16 idx;
    BattleRecorderProfile *profile;
    MusicalShotPhoto *photo;
    BattleRecorderButton *button;
    // The sub screen's text, which says whether the button shows the photo or the profile
    BattleRecorderMessageWindow *messageWindow;
    // TRUE while the photo is shown, FALSE while its sender's profile is
    BOOL isPhoto;
    BattleRecorderSequence *seq;
    BmpOamSystem *bmpoam;
    PrintQueue *que;
    HeapID heapId;
    BattleRecorderMusicalLookProcParam *param;
    // For the main and the sub screen
    BattleRecorderBallEffect *ballEffect[2];
    BattleRecorderMusicalShotRecv *recv[RECV_MAX];
    int recvNumber;
} BattleRecorderMusicalLookWork;

static BOOL BattleRecorderMusicalLook_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMusicalLook_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderMusicalLook_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderMusicalLook_SequenceFadeIn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderMusicalLook_SequenceReturn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderMusicalLook_SequenceSearch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress);
static void BattleRecorderMusicalLook_SequenceTouch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress);
static void BattleRecorderMusicalLook_SequenceDownload(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress);
static void BattleRecorderMusicalLook_SequenceShowPhoto(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                        void *workAddress);
static void BattleRecorderMusicalLook_SequenceReturnSearch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                           void *workAddress);
static void BattleRecorderMusicalLook_SequenceDownloadEnd(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                          void *workAddress);
static void BattleRecorderMusicalLook_SequenceStartDownload(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                            void *workAddress);
static void BattleRecorderMusicalLook_SequenceChangePhoto(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                          void *workAddress);
static void BattleRecorderMusicalLook_SequenceChangeView(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                         void *workAddress);
static void BattleRecorderMusicalLook_CreatePhoto(BattleRecorderMusicalLookWork *work,
                                                  BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeletePhoto(BattleRecorderMusicalLookWork *work,
                                                  BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_CreateButton(BattleRecorderMusicalLookWork *work,
                                                   BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeleteButton(BattleRecorderMusicalLookWork *work,
                                                   BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_CreateProfile(BattleRecorderMusicalLookWork *work,
                                                    BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeleteProfile(BattleRecorderMusicalLookWork *work,
                                                    BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_CreateSearch(BattleRecorderMusicalLookWork *work,
                                                   BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeleteSearch(BattleRecorderMusicalLookWork *work,
                                                   BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_CreateText(BattleRecorderMusicalLookWork *work,
                                                 BattleRecorderMusicalLookProcParam *param);
static void BattleRecorderMusicalLook_DeleteText(BattleRecorderMusicalLookWork *work,
                                                 BattleRecorderMusicalLookProcParam *param);
static BOOL BattleRecorderMusicalLook_GetTrgChange(BattleRecorderMusicalLookWork *work, u32 x, u32 y);
static BOOL BattleRecorderMusicalLook_GetTrgLeft(BattleRecorderMusicalLookWork *work, u32 x, u32 y);
static BOOL BattleRecorderMusicalLook_GetTrgRight(BattleRecorderMusicalLookWork *work, u32 x, u32 y);

const GameProcFunctions BATTLE_RECORDER_MUSICAL_LOOK_PROC_FUNCTIONS = {
    BattleRecorderMusicalLook_ProcInit,
    BattleRecorderMusicalLook_ProcMain,
    BattleRecorderMusicalLook_ProcExit,
};

static BOOL BattleRecorderMusicalLook_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMusicalLookProcParam *p = param;
    BattleRecorderMusicalLookWork *work;
    CellActorUnit *unit;
    int i;

    GFL_OvlLoad(OVERLAY_ID(209));
    GFL_OvlLoad(OVERLAY_ID(210));

    work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderMusicalLookWork),
                                 BattleRecorderProcSystem_GetHeapID(p->procSystem));
    MI_CpuFill8(work, 0, sizeof(BattleRecorderMusicalLookWork));
    work->param = p;
    work->heapId = BattleRecorderProcSystem_GetHeapID(p->procSystem);

    work->que = PrintQueue_CreateDefault(work->heapId);
    unit = BattleRecorderGraphic_GetCellActorUnit(p->graphic);
    work->bmpoam = BmpOam_Init(work->heapId, unit);
    for (i = 0; i < 2; i++) {
        work->ballEffect[i] = BattleRecorderBallEffect_Init(unit, p->res, i, work->heapId);
    }
    BattleRecorderResource_LoadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_LOOK_BUTTON, work->heapId);
    GFL_BGSystemSetBGEnabled(0, TRUE);

    BattleRecorderMusicalLook_CreateSearch(work, p);

    work->seq = BattleRecorderSequence_Init(work, BattleRecorderMusicalLook_SequenceFadeIn, work->heapId);
    return TRUE;
}

static BOOL BattleRecorderMusicalLook_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMusicalLookProcParam *p = param;
    BattleRecorderMusicalLookWork *work = data;
    int i;

    BattleRecorderMusicalLook_DeletePhoto(work, p);
    BattleRecorderMusicalLook_DeleteButton(work, p);
    BattleRecorderMusicalLook_DeleteProfile(work, p);
    BattleRecorderMusicalLook_DeleteSearch(work, p);
    BattleRecorderMusicalLook_DeleteText(work, p);
    BattleRecorderSequence_Exit(work->seq);
    BattleRecorderMusicalLook_DeleteSearch(work, p);
    BattleRecorderResource_UnloadOBJ(p->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_LOOK_BUTTON);
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(work->ballEffect[i]);
    }
    BmpOam_Exit(work->bmpoam);
    PrintQueue_Free(work->que);

    GFL_ProcReleaseSubsystem(proc);
    GFL_OvlUnload(OVERLAY_ID(209));
    GFL_OvlUnload(OVERLAY_ID(210));
    return TRUE;
}

static BOOL BattleRecorderMusicalLook_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderMusicalLookWork *work = data;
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
    if (work->messageWindow != NULL) {
        BattleRecorderMessageWindow_Main(work->messageWindow);
    }
    if (work->profile != NULL) {
        BattleRecorderProfile_Main(work->profile);
    }
    if (work->text != NULL) {
        BattleRecorderText_Main(work->text);
    }
    if (work->photo != NULL) {
        MusicalShotPhoto_Main(work->photo);
    }
    return FALSE;
}

// Waits for the search's text, fades in, then lets the player search
static void BattleRecorderMusicalLook_SequenceFadeIn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    enum {
        SEQUENCE_PRINT_WAIT,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_PRINT_WAIT:
        if (BattleRecorderPokemonSearch_PrintMain(work->search)) {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
            *sequence = SEQUENCE_FADEIN_WAIT;
        }
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceSearch);
        break;
    }
}

// Fades out and goes back to the menu
static void BattleRecorderMusicalLook_SequenceReturn(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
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

// Runs the search until the player picks a Pokémon or goes back
static void BattleRecorderMusicalLook_SequenceSearch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                     void *workAddress) {
    BattleRecorderMusicalLookWork *work = workAddress;
    u16 species;
    u32 select;

    BattleRecorderPokemonSearch_Main(work->search);
    select = BattleRecorderPokemonSearch_GetSelect(work->search, &species);
    switch (select) {
    case BATTLE_RECORDER_POKEMON_SEARCH_SELECT_NONE:
        break;
    case BATTLE_RECORDER_POKEMON_SEARCH_SELECT_DECIDE:
        work->species = species;
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceStartDownload);
        break;
    default:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceReturn);
        break;
    }
}

// Waits for the player to touch the return button, the button that swaps the photo and the profile, or the arrows
static void BattleRecorderMusicalLook_SequenceTouch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                    void *workAddress) {
    BattleRecorderMusicalLookWork *work = workAddress;
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        if (BattleRecorderButton_GetTrg(work->button, x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceReturnSearch);
        }
        if (BattleRecorderMusicalLook_GetTrgChange(work, x, y)) {
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceChangeView);
        }
        if (BattleRecorderMusicalLook_GetTrgLeft(work, x, y)) {
            if (work->idx - 1 < 0) {
                work->idx = work->recvNumber - 1;
            } else {
                work->idx--;
            }
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceChangePhoto);
        }
        if (BattleRecorderMusicalLook_GetTrgRight(work, x, y)) {
            work->idx++;
            work->idx %= work->recvNumber;
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceChangePhoto);
        }
    }
}

// Downloads the photos with the Pokémon, then shows them or the result
static void BattleRecorderMusicalLook_SequenceDownload(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                       void *workAddress) {
    enum {
        SEQUENCE_DOWNLOAD_START,
        SEQUENCE_DOWNLOAD_WAIT,
        SEQUENCE_RESULT,
        SEQUENCE_TOUCH_WAIT,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_DOWNLOAD_START: {
        BattleRecorderNetRequestParam req;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        req.species = work->species;
        work->cnt = 0;
        BattleRecorderNet_StartRequest(work->param->net, BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_MUSICAL_SHOT, &req);
        *sequence = SEQUENCE_DOWNLOAD_WAIT;
        break;
    }
    case SEQUENCE_DOWNLOAD_WAIT:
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
            if (BattleRecorderNet_GetDownloadMusicalShot(work->param->net, work->recv, RECV_MAX, &work->recvNumber) &&
                work->recvNumber != 0) {
                work->idx = 0;
                BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceShowPhoto);
            } else {
                // No photo has the Pokémon
                *sequence = SEQUENCE_TOUCH_WAIT;
                BattleRecorderText_Print(work->text, work->param->res, 0x14d);
            }
        } else {
            *sequence = SEQUENCE_TOUCH_WAIT;
            BattleRecorderText_Print(work->text, work->param->res, messageID);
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
            BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceDownloadEnd);
        }
        break;
    }
}

// Shows the first photo and the button
static void BattleRecorderMusicalLook_SequenceShowPhoto(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                        void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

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
    case SEQUENCE_CHANGE_SCREEN:
        BattleRecorderMusicalLook_DeleteText(work, work->param);
        BattleRecorderMusicalLook_CreatePhoto(work, work->param);
        BattleRecorderMusicalLook_CreateButton(work, work->param);
        *sequence = SEQUENCE_FADEIN_START;
        break;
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
        work->isPhoto = TRUE;
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceTouch);
        break;
    }
}

// Leaves the photos for the search again
static void BattleRecorderMusicalLook_SequenceReturnSearch(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                           void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        if (work->isPhoto) {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        } else {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        }
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN:
        BattleRecorderMusicalLook_DeleteProfile(work, work->param);
        BattleRecorderMusicalLook_DeletePhoto(work, work->param);
        BattleRecorderMusicalLook_DeleteButton(work, work->param);
        BattleRecorderMusicalLook_CreateSearch(work, work->param);
        *sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        if (work->isPhoto) {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_AND_ALPHA,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        } else {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        }
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceSearch);
        break;
    }
}

// Goes back to the search after the download's result
static void BattleRecorderMusicalLook_SequenceDownloadEnd(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                          void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_PRINT_WAIT,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN:
        BattleRecorderMusicalLook_DeleteText(work, work->param);
        BattleRecorderMusicalLook_CreateSearch(work, work->param);
        *sequence = SEQUENCE_PRINT_WAIT;
        break;
    case SEQUENCE_PRINT_WAIT:
        if (BattleRecorderPokemonSearch_PrintMain(work->search)) {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
            *sequence = SEQUENCE_FADEIN_WAIT;
        }
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceSearch);
        break;
    }
}

// Leaves the search for the download's screen
static void BattleRecorderMusicalLook_SequenceStartDownload(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                            void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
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

        BattleRecorderMusicalLook_DeleteSearch(work, work->param);
        BattleRecorderMusicalLook_CreateText(work, work->param);
        pos.x = 0x80;
        pos.y = 0x60;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT,
                                       &pos);
        *sequence = SEQUENCE_FADEIN_START;
        break;
    }
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceDownload);
        break;
    }
}

// Shows the next or the previous photo, or its sender's profile
static void BattleRecorderMusicalLook_SequenceChangePhoto(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                          void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        if (work->isPhoto) {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
                                         BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        } else {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        }
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN:
        if (work->isPhoto) {
            BattleRecorderMusicalLook_DeleteProfile(work, work->param);
            BattleRecorderMusicalLook_DeletePhoto(work, work->param);
            BattleRecorderMusicalLook_CreatePhoto(work, work->param);
        } else {
            BattleRecorderMusicalLook_DeleteProfile(work, work->param);
            BattleRecorderMusicalLook_DeletePhoto(work, work->param);
            BattleRecorderMusicalLook_CreateProfile(work, work->param);
        }
        *sequence = SEQUENCE_FADEIN_START;
        break;
    case SEQUENCE_FADEIN_START:
        if (work->isPhoto) {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
                                         BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_IN);
        } else {
            BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_IN);
        }
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceTouch);
        break;
    }
}

// Swaps the photo and its sender's profile
static void BattleRecorderMusicalLook_SequenceChangeView(BattleRecorderSequence *sequenceWork, u32 *sequence,
                                                         void *workAddress) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_CHANGE_SCREEN,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_NEXT,
    };
    BattleRecorderMusicalLookWork *work = workAddress;

    switch (*sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
                                     BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_CHANGE_SCREEN;
        }
        break;
    case SEQUENCE_CHANGE_SCREEN: {
        BOOL isPhoto = work->photo != NULL;
        Font *font;
        MessageData *msg;
        u32 messageID;

        if (isPhoto) {
            BattleRecorderMusicalLook_DeletePhoto(work, work->param);
            BattleRecorderMusicalLook_CreateProfile(work, work->param);
        } else {
            BattleRecorderMusicalLook_DeleteProfile(work, work->param);
            BattleRecorderMusicalLook_CreatePhoto(work, work->param);
        }

        font = BattleRecorderResource_GetFont(work->param->res);
        msg = BattleRecorderResource_GetMessageData(work->param->res);
        if (isPhoto) {
            work->isPhoto = FALSE;
            messageID = 0x72;
        } else {
            work->isPhoto = TRUE;
            messageID = 0x71;
        }
        BattleRecorderMessageWindow_Print(work->messageWindow, msg, messageID, font, 0x3da0);
        *sequence = SEQUENCE_FADEIN_START;
        break;
    }
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(work->param->fade, BATTLE_RECORDER_FADE_TYPE_MASTER_BRIGHT_WHITE,
                                     BATTLE_RECORDER_FADE_DISPLAY_MAIN, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(work->param->fade)) {
            *sequence = SEQUENCE_NEXT;
        }
        break;
    case SEQUENCE_NEXT:
        BattleRecorderSequence_SetNext(sequenceWork, BattleRecorderMusicalLook_SequenceTouch);
        break;
    }
}

// Shows the photo on the main screen in place of its BG and sidebars
static void BattleRecorderMusicalLook_CreatePhoto(BattleRecorderMusicalLookWork *work,
                                                  BattleRecorderMusicalLookProcParam *param) {
    if (work->photo == NULL) {
        BattleRecorderSidebar_SetVisible(param->sidebar, CELL_ACTOR_SURFACE_MAIN, FALSE);
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M);
        BattleRecorderResource_UnloadCommonPltt(param->res, CELL_ACTOR_VRAM_MAIN);
        BattleRecorderGraphic_StartMain3D(param->graphic, work->heapId);
        work->photo = MusicalShotPhoto_Create(&work->recv[work->idx]->shot, work->heapId);
    }
}

static void BattleRecorderMusicalLook_DeletePhoto(BattleRecorderMusicalLookWork *work,
                                                  BattleRecorderMusicalLookProcParam *param) {
    if (work->photo != NULL) {
        MusicalShotPhoto_Delete(work->photo);
        work->photo = NULL;
        BattleRecorderGraphic_EndMain3D(param->graphic, work->heapId);
        BattleRecorderResource_LoadCommonPltt(param->res, CELL_ACTOR_VRAM_MAIN, work->heapId);
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_COMMON_M, work->heapId);
        BattleRecorderSidebar_SetVisible(param->sidebar, CELL_ACTOR_SURFACE_MAIN, TRUE);
    }
}

// The return button and the text over the button that swaps the photo and the profile, on the sub screen
static void BattleRecorderMusicalLook_CreateButton(BattleRecorderMusicalLookWork *work,
                                                   BattleRecorderMusicalLookProcParam *param) {
    CellActorUnit *unit;
    Font *font;
    MessageData *msg;
    BOOL ret;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;

    if (work->messageWindow == NULL) {
        font = BattleRecorderResource_GetFont(param->res);
        msg = BattleRecorderResource_GetMessageData(param->res);
        unit = BattleRecorderGraphic_GetCellActorUnit(param->graphic);

        MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
        setup.x = 80;
        setup.y = 168;
        setup.sequence = 0;
        setup.priority = 1;
        unit = BattleRecorderGraphic_GetCellActorUnit(param->graphic);
        ret = BattleRecorderResource_GetObjData(param->res, BATTLE_RECORDER_RESOURCE_OBJ_MUSICAL_LOOK_BUTTON, &obj);
        GFL_ASSERT(ret);
        work->button = BattleRecorderButton_InitEx(&setup, 4, 96, CELL_ACTOR_SURFACE_SUB, unit, work->bmpoam, font, msg,
                                                   &obj, work->heapId);

        work->messageWindow = BattleRecorderMessageWindow_Init(4, 8, 3, 16, 2, 14, work->que, work->heapId);
        BattleRecorderMessageWindow_Print(work->messageWindow, msg, 0x71, font, 0x3da0);
        BattleRecorderResource_LoadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK, work->heapId);
    }
}

static void BattleRecorderMusicalLook_DeleteButton(BattleRecorderMusicalLookWork *work,
                                                   BattleRecorderMusicalLookProcParam *param) {
    if (work->messageWindow != NULL) {
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK);
        BattleRecorderButton_Exit(work->button);
        work->button = NULL;
        BattleRecorderMessageWindow_Exit(work->messageWindow);
        work->messageWindow = NULL;
        // The BG is unloaded a second time
        BattleRecorderResource_UnloadBG(param->res, BATTLE_RECORDER_RESOURCE_BG_MUSICAL_LOOK);
    }
}

// The profile of the photo's sender, on the main screen
static void BattleRecorderMusicalLook_CreateProfile(BattleRecorderMusicalLookWork *work,
                                                    BattleRecorderMusicalLookProcParam *param) {
    Font *font;
    MessageData *msg;

    if (work->profile == NULL) {
        font = BattleRecorderResource_GetFont(param->res);
        msg = BattleRecorderResource_GetMessageData(param->res);
        work->profile = BattleRecorderProfile_Init((GdsProfile *)work->recv[work->idx]->profile, param->res,
                                                   BattleRecorderGraphic_GetCellActorUnit(param->graphic), work->que,
                                                   BATTLE_RECORDER_PROFILE_TYPE_UNION, work->heapId);
        BattleRecorderMessageWindow_Print(work->messageWindow, msg, 0x72, font, 0x3da0);
    }
}

static void BattleRecorderMusicalLook_DeleteProfile(BattleRecorderMusicalLookWork *work,
                                                    BattleRecorderMusicalLookProcParam *param) {
    if (work->profile != NULL) {
        BattleRecorderProfile_Exit(work->profile);
        work->profile = NULL;
    }
}

static void BattleRecorderMusicalLook_CreateSearch(BattleRecorderMusicalLookWork *work,
                                                   BattleRecorderMusicalLookProcParam *param) {
    CellActorUnit *unit;

    if (work->search == NULL) {
        unit = BattleRecorderGraphic_GetCellActorUnit(param->graphic);
        if (work->text == NULL) {
            work->text = BattleRecorderText_Init(param->res, work->que, work->heapId);
        }
        BattleRecorderText_Print(work->text, param->res, 0x2c);
        work->search = BattleRecorderPokemonSearch_Init(
            GameData_GetPokedex(param->gameData), param->res, unit, work->bmpoam, param->fade,
            work->ballEffect[CELL_ACTOR_SURFACE_MAIN], work->ballEffect[CELL_ACTOR_SURFACE_SUB], work->heapId);
        BattleRecorderPokemonSearch_StartUp(work->search);
    }
}

static void BattleRecorderMusicalLook_DeleteSearch(BattleRecorderMusicalLookWork *work,
                                                   BattleRecorderMusicalLookProcParam *param) {
    if (work->search != NULL) {
        BattleRecorderPokemonSearch_CleanUp(work->search);
        BattleRecorderPokemonSearch_Exit(work->search);
        work->search = NULL;
        GFL_BGSystemLoadScript(4);
        if (work->text != NULL) {
            BattleRecorderText_Exit(work->text, param->res);
            work->text = NULL;
        }
    }
}

// The text that the photos are being downloaded
static void BattleRecorderMusicalLook_CreateText(BattleRecorderMusicalLookWork *work,
                                                 BattleRecorderMusicalLookProcParam *param) {
    if (work->text == NULL) {
        work->text = BattleRecorderText_Init(param->res, work->que, work->heapId);
    }
    BattleRecorderText_Print(work->text, param->res, 0x146);
}

static void BattleRecorderMusicalLook_DeleteText(BattleRecorderMusicalLookWork *work,
                                                 BattleRecorderMusicalLookProcParam *param) {
    if (work->text != NULL) {
        BattleRecorderText_Exit(work->text, param->res);
        work->text = NULL;
    }
}

// The button over the photo that swaps it and the profile
static BOOL BattleRecorderMusicalLook_GetTrgChange(BattleRecorderMusicalLookWork *work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 64) <= (u32)(184 - 64)) & ((u32)(y - 16) <= (u32)(48 - 16));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

static BOOL BattleRecorderMusicalLook_GetTrgLeft(BattleRecorderMusicalLookWork *work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 24) <= (u32)(64 - 24)) & ((u32)(y - 64) <= (u32)(104 - 64));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}

static BOOL BattleRecorderMusicalLook_GetTrgRight(BattleRecorderMusicalLookWork *work, u32 x, u32 y) {
    BOOL ret = ((u32)(x - 184) <= (u32)(224 - 184)) & ((u32)(y - 64) <= (u32)(104 - 64));

    if (ret) {
        BattleRecorderPoint pos;

        pos.x = x;
        pos.y = y;
        BattleRecorderBallEffect_Start(work->ballEffect[CELL_ACTOR_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                       &pos);
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}
