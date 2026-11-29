// The Battle Recorder's battle video list screen: downloads a list of battle videos from the Global Link and shows
// their players' names in a list on the sub screen, with the Pokémon of the five videos in view on the main screen.
// The record screen shows the chosen video. The name is a guess: the ROM gives none, and br_core.c runs it as
// BATTLE_RECORDER_PROCID_BATTLE_VIDEO_RANK

#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_video_rank_proc.h"
#include "app/battle_recorder/battle_recorder_button.h"
#include "app/battle_recorder/battle_recorder_core.h"
#include "app/battle_recorder/battle_recorder_fade.h"
#include "app/battle_recorder/battle_recorder_net.h"
#include "app/battle_recorder/battle_recorder_proc_system.h"
#include "app/battle_recorder/battle_recorder_resource.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_icon.h"
#include "system/battle/battle_record.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

#define BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR 0x3da0

// The videos of the list that the main screen shows the Pokémon of, and the Pokémon of a video
#define BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX 5
#define BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX 6

// The species past the last one that has an icon
#define BATTLE_RECORDER_BATTLE_VIDEO_RANK_SPECIES_END 686

// The frames the download takes at least
#define BATTLE_RECORDER_BATTLE_VIDEO_RANK_DOWNLOAD_WAIT 96

// The Pokémon of a video, without the empty slots
typedef struct {
    u32 species[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX];
    u32 form[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX];
    u32 gender[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX];
} BattleRecorderBattleVideoRankPokemonData;

// The list of the videos and the icons of their Pokémon
typedef struct {
    ListMenuOption *p_list_data;
    BrList *p_list;
    WordSet *p_word;
    BrBallEffect *ballMain;
    BrBallEffect *ballSub;
    u16 plt;
    u16 cel;
    // The icons' graphics, a ring of rows that starts at characterTop
    u16 chr[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX][BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX];
    int characterTop;
    CellActor *icon[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX][BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX];
    BattleRecorderOutlineData *p_outline;
} BattleRecorderBattleVideoRankList;

typedef struct {
    BmpOamSys *bmpoam;
    BrBtn *btn;
    BrMsgWin *captionWindow;
    BrMsgWin *titleWin;
    BrSeq *seq;
    PrintQueue *que;
    HeapID heapId;
    BrBallEffect *ballEffect[2];
    BrMsgWin *text;
    BattleRecorderBattleVideoRankList list;
    u32 cnt;
    BOOL isListCreated;
    BOOL isResourceLoaded;
    BattleRecorderBattleVideoRankProcParam *p_param;
} BattleRecorderBattleVideoRankWork;

static BOOL BattleRecorderBattleVideoRank_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoRank_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoRank_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderBattleVideoRank_SequenceCreate(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceDelete(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceFadeIn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceFadeOut(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceMain(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceDownload(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceConnect(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceDownloadEnd(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs);
static void BattleRecorderBattleVideoRankList_Init(BattleRecorderBattleVideoRankList *p_wk,
                                                   BattleRecorderOutlineData *p_outline, BrRes *res,
                                                   CellActorUnit *unit, BrBallEffect *ballMain, BrBallEffect *ballSub,
                                                   BattleRecorderListPosition *pos, HeapID heapId);
static void BattleRecorderBattleVideoRankList_Exit(BattleRecorderBattleVideoRankList *p_wk);
static void BattleRecorderBattleVideoRankList_Main(BattleRecorderBattleVideoRankList *p_wk, HeapID heapId);
static u32 BattleRecorderBattleVideoRankList_GetSelect(const BattleRecorderBattleVideoRankList *cp_work);
static void BattleRecorderBattleVideoRankList_CreateIcons(BattleRecorderBattleVideoRankList *p_wk, CellActorUnit *unit,
                                                          HeapID heapId);
static void BattleRecorderBattleVideoRankList_DeleteIcons(BattleRecorderBattleVideoRankList *p_wk);
static void BattleRecorderBattleVideoRankList_ScrollIcons(BattleRecorderBattleVideoRankList *p_wk, u32 list, s8 slide,
                                                          HeapID heapId);
static void BattleRecorderBattleVideoRank_GetPokemonData(BattleRecorderOutline *outline,
                                                         BattleRecorderBattleVideoRankPokemonData *poke);
static BOOL BattleRecorderBattleVideoRank_GetTrgList(u32 x, u32 y);

const GameProcFunctions BATTLE_RECORDER_BATTLE_VIDEO_RANK_PROC_FUNCTIONS = {
    BattleRecorderBattleVideoRank_ProcInit,
    BattleRecorderBattleVideoRank_ProcMain,
    BattleRecorderBattleVideoRank_ProcExit,
};

// The list of the videos, whose items are bitmaps of three characters each
static const BattleRecorderListParam sBattleRecorderBattleVideoRankListParam = {
    NULL, 0, 2, 8, 10, 15, 14, 1, 3, BATTLE_RECORDER_LIST_TYPE_CURSOR, NULL, NULL, NULL, NULL, NULL,
};

static BOOL BattleRecorderBattleVideoRank_ProcInit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderBattleVideoRankProcParam *p_param = param;
    BattleRecorderBattleVideoRankWork *p_wk;
    int i;

    p_wk = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderBattleVideoRankWork),
                                 BattleRecorderProcSystem_GetHeapID(p_param->procSystem));
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderBattleVideoRankWork));
    p_wk->p_param = p_param;
    p_wk->heapId = BattleRecorderProcSystem_GetHeapID(p_param->procSystem);

    p_wk->bmpoam = BmpOam_Init(p_wk->heapId, p_param->unit);
    p_wk->que = PrintQueue_CreateDefault(p_wk->heapId);
    for (i = 0; i < 2; i++) {
        p_wk->ballEffect[i] = BattleRecorderBallEffect_Init(p_param->unit, p_param->res, i, p_wk->heapId);
    }

    p_wk->seq = BattleRecorderSequence_Init(p_wk, BattleRecorderBattleVideoRank_SequenceConnect, p_wk->heapId);
    if (p_wk->p_param->isReturn) {
        // The list is still there after a video of it was shown
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBattleVideoRank_SequenceCreate);
    } else {
        BattleRecorderSequence_SetNext(p_wk->seq, BattleRecorderBattleVideoRank_SequenceConnect);
    }
    return TRUE;
}

static BOOL BattleRecorderBattleVideoRank_ProcExit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderBattleVideoRankProcParam *p_param = param;
    BattleRecorderBattleVideoRankWork *p_wk = work;
    int i;

    if (p_wk->isListCreated) {
        BattleRecorderBattleVideoRankList_Exit(&p_wk->list);
        p_wk->isListCreated = FALSE;
    }
    if (p_wk->titleWin != NULL) {
        BattleRecorderMessageWindow_Exit(p_wk->titleWin);
        p_wk->titleWin = NULL;
    }
    if (p_wk->captionWindow != NULL) {
        BattleRecorderMessageWindow_Exit(p_wk->captionWindow);
        p_wk->captionWindow = NULL;
    }
    if (p_wk->btn != NULL) {
        BattleRecorderButton_Exit(p_wk->btn);
        p_wk->btn = NULL;
    }
    if (p_wk->isResourceLoaded) {
        BattleRecorderResource_UnloadOBJ(p_wk->p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
        BattleRecorderResource_UnloadBG(p_wk->p_param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST);
        p_wk->isResourceLoaded = FALSE;
    }
    BattleRecorderSequence_Exit(p_wk->seq);
    if (p_wk->text != NULL) {
        BattleRecorderText_Exit(p_wk->text, p_param->res);
        p_wk->text = NULL;
    }
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(p_wk->ballEffect[i]);
    }
    BmpOam_Exit(p_wk->bmpoam);
    PrintQueue_Free(p_wk->que);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoRank_ProcMain(GameProc *proc, u32 *state, void *param, void *work) {
    BattleRecorderBattleVideoRankWork *p_wk = work;
    int i;

    if (BattleRecorderNet_CheckError(p_wk->p_param->net) == BATTLE_RECORDER_NET_ERROR_FAILED) {
        BattleRecorderProcSystem_Abort(p_wk->p_param->procSystem);
        return TRUE;
    }

    BattleRecorderSequence_Main(p_wk->seq);
    if (BattleRecorderSequence_IsEnd(p_wk->seq)) {
        return TRUE;
    }

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Main(p_wk->ballEffect[i]);
    }
    PrintQueue_Main(p_wk->que);
    if (p_wk->captionWindow != NULL) {
        BattleRecorderMessageWindow_Main(p_wk->captionWindow);
    }
    if (p_wk->titleWin != NULL) {
        BattleRecorderMessageWindow_Main(p_wk->titleWin);
    }
    if (p_wk->text != NULL) {
        BattleRecorderText_Main(p_wk->text);
    }
    return FALSE;
}

// Makes the list, the return button and the windows
static void BattleRecorderBattleVideoRank_SequenceCreate(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderBattleVideoRankWork *p_wk = p_work_adrs;
    Font *font;
    MsgData *msg;
    ClActorSetup setup;
    BattleRecorderResourceObjData obj;
    BOOL ret;

    font = BattleRecorderResource_GetFont(p_wk->p_param->res);
    msg = BattleRecorderResource_GetMessageData(p_wk->p_param->res);
    if (p_wk->text != NULL) {
        BattleRecorderText_Exit(p_wk->text, p_wk->p_param->res);
        p_wk->text = NULL;
    }
    BattleRecorderResource_LoadBG(p_wk->p_param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST, p_wk->heapId);
    BattleRecorderResource_LoadOBJ(p_wk->p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, p_wk->heapId);
    p_wk->isResourceLoaded = TRUE;

    MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
    setup.x = 80;
    setup.y = 168;
    setup.sequence = 0;
    setup.priority = 1;
    ret = BattleRecorderResource_GetObjData(p_wk->p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    GFL_ASSERT(ret);
    p_wk->btn = BattleRecorderButton_InitEx(&setup, 4, 96, CLACT_SURFACE_SUB, p_wk->p_param->unit, p_wk->bmpoam, font,
                                            msg, &obj, p_wk->heapId);

    p_wk->captionWindow = BattleRecorderMessageWindow_Init(4, 11, 6, 10, 4, 14, p_wk->que, p_wk->heapId);
    BattleRecorderMessageWindow_Print(p_wk->captionWindow, msg, 0x55, font,
                                      BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR);

    p_wk->titleWin = BattleRecorderMessageWindow_Init(1, 3, 3, 26, 4, 14, p_wk->que, p_wk->heapId);
    BattleRecorderMessageWindow_SetPosition(p_wk->titleWin, 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
    BattleRecorderMessageWindow_Print(p_wk->titleWin, msg, 0x57 + p_wk->p_param->mode, font,
                                      BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR);

    BattleRecorderBattleVideoRankList_Init(&p_wk->list, p_wk->p_param->p_outline, p_wk->p_param->res,
                                           p_wk->p_param->unit, p_wk->ballEffect[CLACT_SURFACE_MAIN],
                                           p_wk->ballEffect[CLACT_SURFACE_SUB], p_wk->p_param->listPos, p_wk->heapId);
    p_wk->isListCreated = TRUE;

    BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceFadeIn);
}

static void BattleRecorderBattleVideoRank_SequenceDelete(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderBattleVideoRankWork *p_wk = p_work_adrs;

    BattleRecorderBattleVideoRankList_Exit(&p_wk->list);
    p_wk->isListCreated = FALSE;

    BattleRecorderMessageWindow_Exit(p_wk->titleWin);
    p_wk->titleWin = NULL;
    BattleRecorderMessageWindow_Exit(p_wk->captionWindow);
    p_wk->captionWindow = NULL;
    GFL_BGSysLoadScr(4);
    GFL_BGSysLoadScr(1);

    BattleRecorderButton_Exit(p_wk->btn);
    p_wk->btn = NULL;
    BattleRecorderResource_UnloadOBJ(p_wk->p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
    BattleRecorderResource_UnloadBG(p_wk->p_param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST);
    p_wk->isResourceLoaded = FALSE;

    BattleRecorderSequence_End(p_seqwk);
}

static void BattleRecorderBattleVideoRank_SequenceFadeIn(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_FADEIN_END,
    };
    BattleRecorderBattleVideoRankWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_FADEIN_END;
        }
        break;
    case SEQUENCE_FADEIN_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceMain);
        break;
    }
}

static void BattleRecorderBattleVideoRank_SequenceFadeOut(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_FADEOUT_END,
    };
    BattleRecorderBattleVideoRankWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_FADEOUT_END;
        }
        break;
    case SEQUENCE_FADEOUT_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceDelete);
        break;
    }
}

static void BattleRecorderBattleVideoRank_SequenceMain(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    BattleRecorderBattleVideoRankWork *p_wk = p_work_adrs;
    u32 x;
    u32 y;

    BattleRecorderBattleVideoRankList_Main(&p_wk->list, p_wk->heapId);

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        if (BattleRecorderButton_GetTrg(p_wk->btn, x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            BattleRecorderProcSystem_Pop(p_wk->p_param->procSystem);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceFadeOut);
        }
        if (BattleRecorderBattleVideoRank_GetTrgList(x, y)) {
            u32 select = BattleRecorderBattleVideoRankList_GetSelect(&p_wk->list);
            BattleRecorderPoint pos;

            GFL_ASSERT(select < p_wk->p_param->p_outline->data_num);
            p_wk->p_param->p_outline->select = select;
            BattleRecorderProcSystem_Push(p_wk->p_param->procSystem, BATTLE_RECORDER_PROCID_RECORD);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceFadeOut);

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
        }
    }
}

// Downloads the list. Without one, a message stays until the screen is touched and the screen ends
static void BattleRecorderBattleVideoRank_SequenceDownload(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_DOWNLOAD_START,
        SEQUENCE_DOWNLOAD_WAIT,
        SEQUENCE_DOWNLOAD_END,
        SEQUENCE_MESSAGE_WAIT,
        SEQUENCE_FADEOUT_WAIT,
        SEQ_END,
    };
    BattleRecorderBattleVideoRankWork *p_wk = p_work_adrs;
    BOOL ret;
    int i;

    switch (*p_sequence) {
    case SEQUENCE_DOWNLOAD_START: {
        BattleRecorderNetRequestParam req;
        int type;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        switch (p_wk->p_param->mode) {
        case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST1:
            type = BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST1;
            break;
        case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST3:
            type = BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST3;
            break;
        case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST2:
            type = BATTLE_RECORDER_NET_REQUEST_DOWNLOAD_VIDEO_LIST2;
            break;
        case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH:
            type = BATTLE_RECORDER_NET_REQUEST_SEARCH_VIDEO;
            req.search = p_wk->p_param->search;
            break;
        default:
            GFL_ASSERT(0);
            break;
        }
        MI_CpuFill8(p_wk->p_param->p_outline, 0, sizeof(BattleRecorderOutlineData));
        p_wk->cnt = 0;
        BattleRecorderNet_StartRequest(p_wk->p_param->net, type, &req);
        *p_sequence = SEQUENCE_DOWNLOAD_WAIT;
        break;
    }
    case SEQUENCE_DOWNLOAD_WAIT:
        p_wk->cnt++;
        if (BattleRecorderNet_IsRequestEnd(p_wk->p_param->net) &&
            p_wk->cnt > BATTLE_RECORDER_BATTLE_VIDEO_RANK_DOWNLOAD_WAIT) {
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_NONE,
                                           NULL);
            *p_sequence = SEQUENCE_DOWNLOAD_END;
        }
        break;
    case SEQUENCE_DOWNLOAD_END: {
        BattleRecorderOutlineData *p_outline = p_wk->p_param->p_outline;
        int *p_number = &p_outline->data_num;
        u32 messageID;

        if (!BattleRecorderNet_GetResultMessage(p_wk->p_param->net, &messageID)) {
            switch (p_wk->p_param->mode) {
            case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST1:
                ret = BattleRecorderNet_GetDownloadVideoListB(p_wk->p_param->net, p_outline,
                                                              BATTLE_RECORDER_OUTLINE_RECV_MAX, p_number);
                break;
            case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST3:
                // The same call as for the first list
                ret = BattleRecorderNet_GetDownloadVideoListB(p_wk->p_param->net, p_outline,
                                                              BATTLE_RECORDER_OUTLINE_RECV_MAX, p_number);
                break;
            case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST2:
                ret = BattleRecorderNet_GetDownloadVideoListC(p_wk->p_param->net, p_outline,
                                                              BATTLE_RECORDER_OUTLINE_RECV_MAX, p_number);
                break;
            case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH:
                ret = BattleRecorderNet_GetDownloadVideoListA(p_wk->p_param->net, p_outline,
                                                              BATTLE_RECORDER_OUTLINE_RECV_MAX, p_number);
                break;
            default:
                GFL_ASSERT(0);
                break;
            }
            if (ret) {
                for (i = 0; i < p_wk->p_param->p_outline->data_num; i++) {
                    p_wk->p_param->p_outline->isSecure[i] = BattleRec_GetHeaderValue(
                        &p_wk->p_param->p_outline->data[i].header, BATTLE_REC_HEADER_SECURE, 0);
                }
                BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceDownloadEnd);
            } else {
                // No videos
                if (p_wk->p_param->mode == BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH) {
                    BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x114);
                } else {
                    BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x153);
                }
                *p_sequence = SEQUENCE_MESSAGE_WAIT;
            }
        } else {
            BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, messageID);
            *p_sequence = SEQUENCE_MESSAGE_WAIT;
        }
        break;
    }
    case SEQUENCE_MESSAGE_WAIT:
        if (GFL_HIDIsTouchPressed()) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_SUB], BATTLE_RECORDER_BALL_EFFECT_SPREAD,
                                           &pos);
            GFL_SndSEPlay(SEQ_SE_BREC_06);
            BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
            *p_sequence = SEQUENCE_FADEOUT_WAIT;
        }
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQ_END;
        }
        break;
    case SEQ_END:
        BattleRecorderProcSystem_Pop(p_wk->p_param->procSystem);
        BattleRecorderSequence_End(p_seqwk);
        break;
    }
}

// Shows the message of the download
static void BattleRecorderBattleVideoRank_SequenceConnect(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQ_INIT,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQ_END,
    };
    BattleRecorderBattleVideoRankWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQ_INIT: {
        BattleRecorderPoint pos;

        if (p_wk->text == NULL) {
            p_wk->text = BattleRecorderText_Init(p_wk->p_param->res, p_wk->que, p_wk->heapId);
        }
        if (p_wk->p_param->mode == BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH) {
            BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x14b);
        } else {
            BattleRecorderText_Print(p_wk->text, p_wk->p_param->res, 0x13e);
        }
        pos.x = 128;
        pos.y = 96;
        BattleRecorderBallEffect_Start(p_wk->ballEffect[CLACT_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT, &pos);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    }
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQ_END;
        }
        break;
    case SEQ_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceDownload);
        break;
    }
}

// Fades the message of the download out to show the list
static void BattleRecorderBattleVideoRank_SequenceDownloadEnd(BrSeq *p_seqwk, u32 *p_sequence, void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_FADEOUT_END,
    };
    BattleRecorderBattleVideoRankWork *p_wk = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_wk->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_wk->p_param->fade)) {
            *p_sequence = SEQUENCE_FADEOUT_END;
        }
        break;
    case SEQUENCE_FADEOUT_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceCreate);
        break;
    }
}

// Makes the list, an item for each video with its place and its player's name, and the icons of the first videos
static void BattleRecorderBattleVideoRankList_Init(BattleRecorderBattleVideoRankList *p_wk,
                                                   BattleRecorderOutlineData *p_outline, BrRes *res,
                                                   CellActorUnit *unit, BrBallEffect *ballMain, BrBallEffect *ballSub,
                                                   BattleRecorderListPosition *pos, HeapID heapId) {
    Font *font;
    MsgData *msg;
    int i;

    font = BattleRecorderResource_GetFont(res);
    msg = BattleRecorderResource_GetMessageData(res);

    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderBattleVideoRankList));
    p_wk->p_outline = p_outline;
    p_wk->p_word = GFL_WordSetSystemCreateDefault(heapId);
    p_wk->ballMain = ballMain;
    p_wk->ballSub = ballSub;

    p_wk->p_list_data = ListMenuCore_CreateOptionList(p_outline->data_num, heapId);
    for (i = 0; i < p_outline->data_num; i++) {
        p_wk->p_list_data[i].value = i;
    }

    {
        BattleRecorderListParam param = sBattleRecorderBattleVideoRankListParam;
        StrBuf *rank;
        StrBuf *src;
        StrBuf *name;

        param.cp_list = (const BattleRecorderListItem *)p_wk->p_list_data;
        param.list_max = p_outline->data_num;
        param.res = res;
        param.unit = unit;
        param.ballCursor = p_wk->ballMain;
        param.ballDecide = p_wk->ballSub;
        param.pos = pos;
        p_wk->p_list = BattleRecorderList_Init(&param, heapId);

        rank = GFL_StrBufCreate(0xff, heapId);
        src = GFL_MsgDataLoadStrbufNew(msg, 0x7a);
        name = GFL_StrBufCreate(0xff, heapId);
        for (i = 0; i < p_outline->data_num; i++) {
            GFLBitmap *bmp = GFL_BitmapCreate(param.w, param.string_line, 0x20, heapId);

            GFL_BitmapFill(bmp, 0);
            WordSetNumber(p_wk->p_word, 0, i + 1, 2, 0, TRUE);
            GFL_WordSetFormatStrbuf(p_wk->p_word, rank, src);
            GFL_StrBufLoadString(name, p_outline->data[i].profile.name);
            GFL_TextRendererDrawToBitmapEx(bmp, 16 - GFL_FontGetBlockWidth(rank, font, 0), 4, rank, font,
                                           BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR);
            GFL_TextRendererDrawToBitmapEx(bmp, 20, 4, name, font, BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR);
            BattleRecorderList_SetBmp(p_wk->p_list, (u16)i, bmp);
        }
        GFL_StrBufFree(name);
        GFL_StrBufFree(rank);
        GFL_StrBufFree(src);
        BattleRecorderList_Write(p_wk->p_list);
    }

    BattleRecorderBattleVideoRankList_CreateIcons(p_wk, unit, heapId);
    // Scroll the icons to where the list was
    for (i = 0; i < pos->list; i++) {
        BattleRecorderBattleVideoRankList_ScrollIcons(p_wk, i + 1, 1, heapId);
    }
}

static void BattleRecorderBattleVideoRankList_Exit(BattleRecorderBattleVideoRankList *p_wk) {
    int i;

    BattleRecorderBattleVideoRankList_DeleteIcons(p_wk);
    for (i = 0; i < BattleRecorderList_GetParam(p_wk->p_list, BATTLE_RECORDER_LIST_PARAM_LISTMAX); i++) {
        GFL_BitmapFree(BattleRecorderList_GetBmp(p_wk->p_list, (u16)i));
    }
    GFL_WordSetSystemFree(p_wk->p_word);
    BattleRecorderList_Exit(p_wk->p_list);
    ListMenuCore_FreeOptionList(p_wk->p_list_data);
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderBattleVideoRankList));
}

// Runs the list, and scrolls the icons when it has scrolled
static void BattleRecorderBattleVideoRankList_Main(BattleRecorderBattleVideoRankList *p_wk, HeapID heapId) {
    u32 pre_list;
    u32 now_list;
    s8 slide;

    pre_list = BattleRecorderList_GetParam(p_wk->p_list, BATTLE_RECORDER_LIST_PARAM_LIST);
    BattleRecorderList_Main(p_wk->p_list);
    now_list = BattleRecorderList_GetParam(p_wk->p_list, BATTLE_RECORDER_LIST_PARAM_LIST);
    slide = BattleRecorderList_GetParam(p_wk->p_list, BATTLE_RECORDER_LIST_PARAM_SLIDE);
    if (slide != 0 && pre_list != now_list) {
        BattleRecorderBattleVideoRankList_ScrollIcons(p_wk, now_list, slide, heapId);
    }
}

static u32 BattleRecorderBattleVideoRankList_GetSelect(const BattleRecorderBattleVideoRankList *cp_work) {
    return BattleRecorderList_GetSelect(cp_work->p_list);
}

// Makes the icons of the Pokémon of the first videos
static void BattleRecorderBattleVideoRankList_CreateIcons(BattleRecorderBattleVideoRankList *p_wk, CellActorUnit *unit,
                                                          HeapID heapId) {
    int i;
    ArcTool *handle;
    ClActorSetup setup;
    int j;
    int num;

    if (p_wk->p_outline->data_num < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX) {
        num = p_wk->p_outline->data_num;
    } else {
        num = BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX;
    }

    handle = GFL_ArcSysCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(heapId));
    p_wk->plt = ClActSys_LoadPlttEx(handle, PokeIcon_GetPaletteFile(), CLACT_VRAM_MAIN, 0x80, heapId);
    p_wk->cel = ClActSys_LoadCellAnims(handle, PokeIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), heapId);

    MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
    setup.sequence = 1;
    setup.priority = 0;
    setup.bgPriority = 0;

    for (i = 0; i < num; i++) {
        BattleRecorderBattleVideoRankPokemonData poke;

        BattleRecorderBattleVideoRank_GetPokemonData(&p_wk->p_outline->data[i], &poke);
        for (j = 0; j < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX; j++) {
            u32 species = poke.species[j];

            // An empty slot gets a hidden icon
            if (species == 0) {
                species = 1;
            }
            p_wk->chr[i][j] =
                ClActSys_LoadChars(handle, PokeParty_GetIconIndex(species, poke.form[j], poke.gender[j], FALSE), FALSE,
                                   CLACT_VRAM_MAIN, heapId);
            setup.x = j * 24 + 110;
            setup.y = i * 24 + 72;
            setup.priority = BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX - j;
            p_wk->icon[i][j] =
                ClActor_Create(unit, p_wk->chr[i][j], p_wk->plt, p_wk->cel, &setup, CLACT_SURFACE_MAIN, heapId);
            ClActor_SetPalette(p_wk->icon[i][j], PokeIcon_GetPalette(species, poke.form[j], poke.gender[j], FALSE), 0);
            ClActor_SetObjMode(p_wk->icon[i][j], 1);
            if (poke.species[j] == 0) {
                ClActor_SetVisible(p_wk->icon[i][j], FALSE);
            } else {
                ClActor_SetVisible(p_wk->icon[i][j], TRUE);
            }
        }
    }

    GFL_ArcToolFree(handle);
}

static void BattleRecorderBattleVideoRankList_DeleteIcons(BattleRecorderBattleVideoRankList *p_wk) {
    int i;
    int j;

    ClActSys_FreeCellAnims(p_wk->cel);
    ClActSys_FreePltt(p_wk->plt);
    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX; i++) {
        for (j = 0; j < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX; j++) {
            if (p_wk->icon[i][j] != NULL) {
                ClActSys_FreeChars(p_wk->chr[i][j]);
                ClActor_Delete(p_wk->icon[i][j]);
                p_wk->icon[i][j] = NULL;
            }
        }
    }
}

// Scrolls the icons by a video, down if slide is 1 and up if -1, to show the five videos from list on: the icons
// take the graphics of the row after them, and the row that comes into view gets the graphics that went out of view
static void BattleRecorderBattleVideoRankList_ScrollIcons(BattleRecorderBattleVideoRankList *p_wk, u32 list, s8 slide,
                                                          HeapID heapId) {
    ArcTool *handle;
    int row;
    int col;

    for (row = 0; row < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX; row++) {
        for (col = 0; col < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX; col++) {
            if (slide == 1 && row != BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1) {
                CellActor *src = p_wk->icon[row + 1][col];
                CellActor *dst = p_wk->icon[row][col];

                if (ClActor_IsVisible(src)) {
                    NNSG2dImageProxy proxy;
                    u8 plt;

                    ClActor_GetImageProxy(src, &proxy);
                    plt = ClActor_GetPalette(src);
                    ClActor_SetImageProxy(dst, &proxy);
                    ClActor_SetPalette(dst, plt, 0);
                    ClActor_SetVisible(dst, TRUE);
                } else {
                    ClActor_SetVisible(dst, FALSE);
                }
            } else if (slide == -1 && row != BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1) {
                CellActor *src = p_wk->icon[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 2 - row][col];
                CellActor *dst = p_wk->icon[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1 - row][col];

                if (ClActor_IsVisible(src)) {
                    NNSG2dImageProxy proxy;
                    u8 plt;

                    ClActor_GetImageProxy(src, &proxy);
                    plt = ClActor_GetPalette(src);
                    ClActor_SetImageProxy(dst, &proxy);
                    ClActor_SetPalette(dst, plt, 0);
                    ClActor_SetVisible(dst, TRUE);
                } else {
                    ClActor_SetVisible(dst, FALSE);
                }
            }
        }
    }

    handle = GFL_ArcSysCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(heapId));

    if (slide == -1) {
        p_wk->characterTop--;
        if (p_wk->characterTop < 0) {
            p_wk->characterTop = BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1;
        }
    }

    for (col = 0; col < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX; col++) {
        BattleRecorderBattleVideoRankPokemonData poke;

        if (slide == 1) {
            row = BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1;
        } else if (slide == -1) {
            row = 0;
        }
        BattleRecorderBattleVideoRank_GetPokemonData(&p_wk->p_outline->data[row + list], &poke);
        if (poke.species[col] != 0) {
            NNSG2dCharacterData *chr;
            NNSG2dImageProxy proxy;
            void *buf;

            buf = GFL_G2DIOReadOBJNCGRArc(
                handle, PokeParty_GetIconIndex(poke.species[col], poke.form[col], poke.gender[col], FALSE), FALSE, &chr,
                HEAPID_TAIL(heapId));
            ClActSys_ReplaceCharData(p_wk->chr[p_wk->characterTop][col], chr);
            ClActSys_GetCharProxy(p_wk->chr[p_wk->characterTop][col], &proxy);
            ClActor_SetImageProxy(p_wk->icon[row][col], &proxy);
            ClActor_SetPalette(p_wk->icon[row][col],
                               PokeIcon_GetPalette(poke.species[col], poke.form[col], poke.gender[col], FALSE), 0);
            GFL_HeapFree(buf);
            ClActor_SetVisible(p_wk->icon[row][col], TRUE);
        } else {
            ClActor_SetVisible(p_wk->icon[row][col], FALSE);
        }
    }

    if (slide == 1) {
        p_wk->characterTop++;
        if (p_wk->characterTop > BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1) {
            p_wk->characterTop = 0;
        }
    }

    GFL_ArcToolFree(handle);
}

// The Pokémon shown for a video; multi modes use the first and third groups of three slots.
static void BattleRecorderBattleVideoRank_GetPokemonData(BattleRecorderOutline *outline,
                                                         BattleRecorderBattleVideoRankPokemonData *poke) {
    BattleRecHeader *header;
    u32 form;
    BOOL isMultiMode;
    u32 max;
    u32 modeIndex;
    int idx = 0;
    int i;

    MI_CpuFill8(poke, 0, sizeof(BattleRecorderBattleVideoRankPokemonData));
    header = &outline->header;
    modeIndex = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_MODE, 0);
    switch (modeIndex) {
    case BATTLE_REC_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS:
    case BATTLE_REC_MODE_COLOSSEUM_MULTI_FLAT:
    case BATTLE_REC_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS_LAUNCHER:
    case BATTLE_REC_MODE_COLOSSEUM_MULTI_FLAT_LAUNCHER:
    case BATTLE_REC_MODE_BATTLE_SUBWAY_MULTI:
        isMultiMode = TRUE;
        max = 9;
        break;
    default:
        isMultiMode = FALSE;
        max = 6;
        break;
    }

    for (i = 0; i < max; i++) {
        int species;
        u32 gender;

        if (isMultiMode && 3 <= i && i <= 5) {
            continue;
        }
        species = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_SPECIES, i);
        form = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_FORM, i);
        gender = BattleRec_GetHeaderValue(header, BATTLE_REC_HEADER_GENDER, i);
        if (species >= BATTLE_RECORDER_BATTLE_VIDEO_RANK_SPECIES_END) {
            species = 0;
        }
        if (species != 0) {
            poke->species[idx] = species;
            poke->form[idx] = form;
            poke->gender[idx] = gender;
            idx++;
        }
    }
}

// Whether the touch is on the list's cursor, which chooses the video under it
static BOOL BattleRecorderBattleVideoRank_GetTrgList(u32 x, u32 y) {
    BOOL ret = ((u32)(x - 80) <= 88) & ((u32)(y - 32) <= 56);

    if (ret) {
        GFL_SndSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}
