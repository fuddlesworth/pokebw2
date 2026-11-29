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
    BattleRecorderList *p_list;
    WordSet *p_word;
    BattleRecorderBallEffect *ballMain;
    BattleRecorderBallEffect *ballSub;
    u16 plt;
    u16 cel;
    // The icons' graphics, a ring of rows that starts at characterTop
    u16 character[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX][BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX];
    int characterTop;
    CellActor *icon[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX][BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX];
    BattleRecorderOutlineData *p_outline;
} BattleRecorderBattleVideoRankList;

typedef struct {
    BmpOamSystem *bmpoam;
    BattleRecorderButton *button;
    BattleRecorderMessageWindow *captionWindow;
    BattleRecorderMessageWindow *titleWindow;
    BattleRecorderSequence *seq;
    PrintQueue *que;
    HeapID heapId;
    BattleRecorderBallEffect *ballEffect[2];
    BattleRecorderMessageWindow *text;
    BattleRecorderBattleVideoRankList list;
    u32 cnt;
    BOOL isListCreated;
    BOOL isResourceLoaded;
    BattleRecorderBattleVideoRankProcParam *p_param;
} BattleRecorderBattleVideoRankWork;

static BOOL BattleRecorderBattleVideoRank_ProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoRank_ProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleRecorderBattleVideoRank_ProcMain(GameProc *proc, u32 *state, void *param, void *work);
static void BattleRecorderBattleVideoRank_SequenceCreate(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                         void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceDelete(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                         void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceFadeIn(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                         void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceFadeOut(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                          void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceMain(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                       void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceDownload(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                           void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceConnect(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                          void *p_work_adrs);
static void BattleRecorderBattleVideoRank_SequenceDownloadEnd(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                              void *p_work_adrs);
static void BattleRecorderBattleVideoRankList_Init(BattleRecorderBattleVideoRankList *p_work,
                                                   BattleRecorderOutlineData *p_outline, BattleRecorderResource *res,
                                                   CellActorUnit *unit, BattleRecorderBallEffect *ballMain,
                                                   BattleRecorderBallEffect *ballSub, BattleRecorderListPosition *pos,
                                                   HeapID heapId);
static void BattleRecorderBattleVideoRankList_Exit(BattleRecorderBattleVideoRankList *p_work);
static void BattleRecorderBattleVideoRankList_Main(BattleRecorderBattleVideoRankList *p_work, HeapID heapId);
static u32 BattleRecorderBattleVideoRankList_GetSelect(const BattleRecorderBattleVideoRankList *cp_work);
static void BattleRecorderBattleVideoRankList_CreateIcons(BattleRecorderBattleVideoRankList *p_work,
                                                          CellActorUnit *unit, HeapID heapId);
static void BattleRecorderBattleVideoRankList_DeleteIcons(BattleRecorderBattleVideoRankList *p_work);
static void BattleRecorderBattleVideoRankList_ScrollIcons(BattleRecorderBattleVideoRankList *p_work, u32 list, s8 slide,
                                                          HeapID heapId);
static void BattleRecorderBattleVideoRank_GetPokemonData(BattleRecorderOutline *outline,
                                                         BattleRecorderBattleVideoRankPokemonData *pokemon);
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

static BOOL BattleRecorderBattleVideoRank_ProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoRankProcParam *p_param = param;
    BattleRecorderBattleVideoRankWork *p_work;
    int i;

    p_work = GFL_ProcInitSubsystem(proc, sizeof(BattleRecorderBattleVideoRankWork),
                                   BattleRecorderProcSystem_GetHeapID(p_param->procSystem));
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBattleVideoRankWork));
    p_work->p_param = p_param;
    p_work->heapId = BattleRecorderProcSystem_GetHeapID(p_param->procSystem);

    p_work->bmpoam = BmpOam_Init(p_work->heapId, p_param->unit);
    p_work->que = PrintQueue_CreateDefault(p_work->heapId);
    for (i = 0; i < 2; i++) {
        p_work->ballEffect[i] = BattleRecorderBallEffect_Init(p_param->unit, p_param->res, i, p_work->heapId);
    }

    p_work->seq = BattleRecorderSequence_Init(p_work, BattleRecorderBattleVideoRank_SequenceConnect, p_work->heapId);
    if (p_work->p_param->isReturn) {
        // The list is still there after a video of it was shown
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBattleVideoRank_SequenceCreate);
    } else {
        BattleRecorderSequence_SetNext(p_work->seq, BattleRecorderBattleVideoRank_SequenceConnect);
    }
    return TRUE;
}

static BOOL BattleRecorderBattleVideoRank_ProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoRankProcParam *p_param = param;
    BattleRecorderBattleVideoRankWork *p_work = data;
    int i;

    if (p_work->isListCreated) {
        BattleRecorderBattleVideoRankList_Exit(&p_work->list);
        p_work->isListCreated = FALSE;
    }
    if (p_work->titleWindow != NULL) {
        BattleRecorderMessageWindow_Exit(p_work->titleWindow);
        p_work->titleWindow = NULL;
    }
    if (p_work->captionWindow != NULL) {
        BattleRecorderMessageWindow_Exit(p_work->captionWindow);
        p_work->captionWindow = NULL;
    }
    if (p_work->button != NULL) {
        BattleRecorderButton_Exit(p_work->button);
        p_work->button = NULL;
    }
    if (p_work->isResourceLoaded) {
        BattleRecorderResource_UnloadOBJ(p_work->p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
        BattleRecorderResource_UnloadBG(p_work->p_param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST);
        p_work->isResourceLoaded = FALSE;
    }
    BattleRecorderSequence_Exit(p_work->seq);
    if (p_work->text != NULL) {
        BattleRecorderText_Exit(p_work->text, p_param->res);
        p_work->text = NULL;
    }
    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Exit(p_work->ballEffect[i]);
    }
    BmpOam_Exit(p_work->bmpoam);
    PrintQueue_Free(p_work->que);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleRecorderBattleVideoRank_ProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    BattleRecorderBattleVideoRankWork *p_work = data;
    int i;

    if (BattleRecorderNet_CheckError(p_work->p_param->net) == BATTLE_RECORDER_NET_ERROR_FAILED) {
        BattleRecorderProcSystem_Abort(p_work->p_param->procSystem);
        return TRUE;
    }

    BattleRecorderSequence_Main(p_work->seq);
    if (BattleRecorderSequence_IsEnd(p_work->seq)) {
        return TRUE;
    }

    for (i = 0; i < 2; i++) {
        BattleRecorderBallEffect_Main(p_work->ballEffect[i]);
    }
    PrintQueue_Main(p_work->que);
    if (p_work->captionWindow != NULL) {
        BattleRecorderMessageWindow_Main(p_work->captionWindow);
    }
    if (p_work->titleWindow != NULL) {
        BattleRecorderMessageWindow_Main(p_work->titleWindow);
    }
    if (p_work->text != NULL) {
        BattleRecorderText_Main(p_work->text);
    }
    return FALSE;
}

// Makes the list, the return button and the windows
static void BattleRecorderBattleVideoRank_SequenceCreate(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                         void *p_work_adrs) {
    BattleRecorderBattleVideoRankWork *p_work = p_work_adrs;
    Font *font;
    MessageData *msg;
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    BOOL ret;

    font = BattleRecorderResource_GetFont(p_work->p_param->res);
    msg = BattleRecorderResource_GetMessageData(p_work->p_param->res);
    if (p_work->text != NULL) {
        BattleRecorderText_Exit(p_work->text, p_work->p_param->res);
        p_work->text = NULL;
    }
    BattleRecorderResource_LoadBG(p_work->p_param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST, p_work->heapId);
    BattleRecorderResource_LoadOBJ(p_work->p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, p_work->heapId);
    p_work->isResourceLoaded = TRUE;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 80;
    setup.y = 168;
    setup.sequence = 0;
    setup.priority = 1;
    ret = BattleRecorderResource_GetObjData(p_work->p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S, &obj);
    GFL_ASSERT(ret);
    p_work->button = BattleRecorderButton_InitEx(&setup, 4, 96, CELL_ACTOR_SURFACE_SUB, p_work->p_param->unit,
                                                 p_work->bmpoam, font, msg, &obj, p_work->heapId);

    p_work->captionWindow = BattleRecorderMessageWindow_Init(4, 11, 6, 10, 4, 14, p_work->que, p_work->heapId);
    BattleRecorderMessageWindow_Print(p_work->captionWindow, msg, 0x55, font,
                                      BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR);

    p_work->titleWindow = BattleRecorderMessageWindow_Init(1, 3, 3, 26, 4, 14, p_work->que, p_work->heapId);
    BattleRecorderMessageWindow_SetPosition(p_work->titleWindow, 0, 1, BATTLE_RECORDER_MSGWIN_POSITION_ABSOLUTE);
    BattleRecorderMessageWindow_Print(p_work->titleWindow, msg, 0x57 + p_work->p_param->mode, font,
                                      BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR);

    BattleRecorderBattleVideoRankList_Init(&p_work->list, p_work->p_param->p_outline, p_work->p_param->res,
                                           p_work->p_param->unit, p_work->ballEffect[CELL_ACTOR_SURFACE_MAIN],
                                           p_work->ballEffect[CELL_ACTOR_SURFACE_SUB], p_work->p_param->listPosition,
                                           p_work->heapId);
    p_work->isListCreated = TRUE;

    BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceFadeIn);
}

static void BattleRecorderBattleVideoRank_SequenceDelete(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                         void *p_work_adrs) {
    BattleRecorderBattleVideoRankWork *p_work = p_work_adrs;

    BattleRecorderBattleVideoRankList_Exit(&p_work->list);
    p_work->isListCreated = FALSE;

    BattleRecorderMessageWindow_Exit(p_work->titleWindow);
    p_work->titleWindow = NULL;
    BattleRecorderMessageWindow_Exit(p_work->captionWindow);
    p_work->captionWindow = NULL;
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemLoadScript(1);

    BattleRecorderButton_Exit(p_work->button);
    p_work->button = NULL;
    BattleRecorderResource_UnloadOBJ(p_work->p_param->res, BATTLE_RECORDER_RESOURCE_OBJ_CONTROLS_S);
    BattleRecorderResource_UnloadBG(p_work->p_param->res, BATTLE_RECORDER_RESOURCE_BG_BATTLE_VIDEO_LIST);
    p_work->isResourceLoaded = FALSE;

    BattleRecorderSequence_End(p_seqwk);
}

static void BattleRecorderBattleVideoRank_SequenceFadeIn(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                         void *p_work_adrs) {
    enum {
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_FADEIN_END,
    };
    BattleRecorderBattleVideoRankWork *p_work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            *p_sequence = SEQUENCE_FADEIN_END;
        }
        break;
    case SEQUENCE_FADEIN_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceMain);
        break;
    }
}

static void BattleRecorderBattleVideoRank_SequenceFadeOut(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                          void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_FADEOUT_END,
    };
    BattleRecorderBattleVideoRankWork *p_work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            *p_sequence = SEQUENCE_FADEOUT_END;
        }
        break;
    case SEQUENCE_FADEOUT_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceDelete);
        break;
    }
}

static void BattleRecorderBattleVideoRank_SequenceMain(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                       void *p_work_adrs) {
    BattleRecorderBattleVideoRankWork *p_work = p_work_adrs;
    u32 x;
    u32 y;

    BattleRecorderBattleVideoRankList_Main(&p_work->list, p_work->heapId);

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        if (BattleRecorderButton_GetTrg(p_work->button, x, y)) {
            BattleRecorderPoint pos;

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                           BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
            BattleRecorderProcSystem_Pop(p_work->p_param->procSystem);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceFadeOut);
        }
        if (BattleRecorderBattleVideoRank_GetTrgList(x, y)) {
            u32 select = BattleRecorderBattleVideoRankList_GetSelect(&p_work->list);
            BattleRecorderPoint pos;

            // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
            if (!(select < p_work->p_param->p_outline->data_num)) {
                GFL_DebugAssertFail("", 0, "select < p_wk->p_param->p_outline->data_num");
            }
            p_work->p_param->p_outline->select = select;
            BattleRecorderProcSystem_Push(p_work->p_param->procSystem, BATTLE_RECORDER_PROCID_RECORD);
            BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceFadeOut);

            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                           BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        }
    }
}

// Downloads the list. Without one, a message stays until the screen is touched and the screen ends
static void BattleRecorderBattleVideoRank_SequenceDownload(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                           void *p_work_adrs) {
    enum {
        SEQUENCE_DOWNLOAD_START,
        SEQUENCE_DOWNLOAD_WAIT,
        SEQUENCE_DOWNLOAD_END,
        SEQUENCE_MESSAGE_WAIT,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderBattleVideoRankWork *p_work = p_work_adrs;
    BOOL ret;
    int i;

    switch (*p_sequence) {
    case SEQUENCE_DOWNLOAD_START: {
        BattleRecorderNetRequestParam req;
        int type;

        MI_CpuFill8(&req, 0, sizeof(BattleRecorderNetRequestParam));
        switch (p_work->p_param->mode) {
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
            req.search = p_work->p_param->search;
            break;
        default:
            GFL_ASSERT(0);
            break;
        }
        MI_CpuFill8(p_work->p_param->p_outline, 0, sizeof(BattleRecorderOutlineData));
        p_work->cnt = 0;
        BattleRecorderNet_StartRequest(p_work->p_param->net, type, &req);
        *p_sequence = SEQUENCE_DOWNLOAD_WAIT;
        break;
    }
    case SEQUENCE_DOWNLOAD_WAIT:
        p_work->cnt++;
        if (BattleRecorderNet_IsRequestEnd(p_work->p_param->net) &&
            p_work->cnt > BATTLE_RECORDER_BATTLE_VIDEO_RANK_DOWNLOAD_WAIT) {
            BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_MAIN],
                                           BATTLE_RECORDER_BALL_EFFECT_NONE, NULL);
            *p_sequence = SEQUENCE_DOWNLOAD_END;
        }
        break;
    case SEQUENCE_DOWNLOAD_END: {
        BattleRecorderOutlineData *p_outline = p_work->p_param->p_outline;
        int *p_number = &p_outline->data_num;
        u32 messageID;

        if (!BattleRecorderNet_GetResultMessage(p_work->p_param->net, &messageID)) {
            switch (p_work->p_param->mode) {
            case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST1:
                ret = BattleRecorderNet_GetDownloadVideoListB(p_work->p_param->net, p_outline,
                                                              BATTLE_RECORDER_OUTLINE_RECV_MAX, p_number);
                break;
            case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST3:
                // The same call as for the first list
                ret = BattleRecorderNet_GetDownloadVideoListB(p_work->p_param->net, p_outline,
                                                              BATTLE_RECORDER_OUTLINE_RECV_MAX, p_number);
                break;
            case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_LIST2:
                ret = BattleRecorderNet_GetDownloadVideoListC(p_work->p_param->net, p_outline,
                                                              BATTLE_RECORDER_OUTLINE_RECV_MAX, p_number);
                break;
            case BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH:
                ret = BattleRecorderNet_GetDownloadVideoListA(p_work->p_param->net, p_outline,
                                                              BATTLE_RECORDER_OUTLINE_RECV_MAX, p_number);
                break;
            default:
                GFL_ASSERT(0);
                break;
            }
            if (ret) {
                for (i = 0; i < p_work->p_param->p_outline->data_num; i++) {
                    p_work->p_param->p_outline->isSecure[i] = BattleRecord_GetHeaderValue(
                        &p_work->p_param->p_outline->data[i].header, BATTLE_RECORD_HEADER_SECURE, 0);
                }
                BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceDownloadEnd);
            } else {
                // No videos
                if (p_work->p_param->mode == BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH) {
                    BattleRecorderText_Print(p_work->text, p_work->p_param->res, 0x114);
                } else {
                    BattleRecorderText_Print(p_work->text, p_work->p_param->res, 0x153);
                }
                *p_sequence = SEQUENCE_MESSAGE_WAIT;
            }
        } else {
            BattleRecorderText_Print(p_work->text, p_work->p_param->res, messageID);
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
            BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_SUB],
                                           BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                         BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
            *p_sequence = SEQUENCE_FADEOUT_WAIT;
        }
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderProcSystem_Pop(p_work->p_param->procSystem);
        BattleRecorderSequence_End(p_seqwk);
        break;
    }
}

// Shows the message of the download
static void BattleRecorderBattleVideoRank_SequenceConnect(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                          void *p_work_adrs) {
    enum {
        SEQUENCE_INIT,
        SEQUENCE_FADEIN_START,
        SEQUENCE_FADEIN_WAIT,
        SEQUENCE_END,
    };
    BattleRecorderBattleVideoRankWork *p_work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_INIT: {
        BattleRecorderPoint pos;

        if (p_work->text == NULL) {
            p_work->text = BattleRecorderText_Init(p_work->p_param->res, p_work->que, p_work->heapId);
        }
        if (p_work->p_param->mode == BATTLE_RECORDER_BATTLE_VIDEO_RANK_MODE_SEARCH) {
            BattleRecorderText_Print(p_work->text, p_work->p_param->res, 0x14b);
        } else {
            BattleRecorderText_Print(p_work->text, p_work->p_param->res, 0x13e);
        }
        pos.x = 128;
        pos.y = 96;
        BattleRecorderBallEffect_Start(p_work->ballEffect[CELL_ACTOR_SURFACE_MAIN], BATTLE_RECORDER_BALL_EFFECT_ROT,
                                       &pos);
        *p_sequence = SEQUENCE_FADEIN_START;
        break;
    }
    case SEQUENCE_FADEIN_START:
        BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_IN);
        *p_sequence = SEQUENCE_FADEIN_WAIT;
        break;
    case SEQUENCE_FADEIN_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            *p_sequence = SEQUENCE_END;
        }
        break;
    case SEQUENCE_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceDownload);
        break;
    }
}

// Fades the message of the download out to show the list
static void BattleRecorderBattleVideoRank_SequenceDownloadEnd(BattleRecorderSequence *p_seqwk, u32 *p_sequence,
                                                              void *p_work_adrs) {
    enum {
        SEQUENCE_FADEOUT_START,
        SEQUENCE_FADEOUT_WAIT,
        SEQUENCE_FADEOUT_END,
    };
    BattleRecorderBattleVideoRankWork *p_work = p_work_adrs;

    switch (*p_sequence) {
    case SEQUENCE_FADEOUT_START:
        BattleRecorderFade_StartFade(p_work->p_param->fade, BATTLE_RECORDER_FADE_TYPE_ALPHA_BG012,
                                     BATTLE_RECORDER_FADE_DISPLAY_BOTH, BATTLE_RECORDER_FADE_DIRECTION_OUT);
        *p_sequence = SEQUENCE_FADEOUT_WAIT;
        break;
    case SEQUENCE_FADEOUT_WAIT:
        if (BattleRecorderFade_IsEnd(p_work->p_param->fade)) {
            *p_sequence = SEQUENCE_FADEOUT_END;
        }
        break;
    case SEQUENCE_FADEOUT_END:
        BattleRecorderSequence_SetNext(p_seqwk, BattleRecorderBattleVideoRank_SequenceCreate);
        break;
    }
}

// Makes the list, an item for each video with its place and its player's name, and the icons of the first videos
static void BattleRecorderBattleVideoRankList_Init(BattleRecorderBattleVideoRankList *p_work,
                                                   BattleRecorderOutlineData *p_outline, BattleRecorderResource *res,
                                                   CellActorUnit *unit, BattleRecorderBallEffect *ballMain,
                                                   BattleRecorderBallEffect *ballSub, BattleRecorderListPosition *pos,
                                                   HeapID heapId) {
    Font *font;
    MessageData *msg;
    int i;

    font = BattleRecorderResource_GetFont(res);
    msg = BattleRecorderResource_GetMessageData(res);

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBattleVideoRankList));
    p_work->p_outline = p_outline;
    p_work->p_word = GFL_WordSetSystemCreateDefault(heapId);
    p_work->ballMain = ballMain;
    p_work->ballSub = ballSub;

    p_work->p_list_data = ListMenuCore_CreateOptionList(p_outline->data_num, heapId);
    for (i = 0; i < p_outline->data_num; i++) {
        p_work->p_list_data[i].value = i;
    }

    {
        BattleRecorderListParam param = sBattleRecorderBattleVideoRankListParam;
        StringBuf *rank;
        StringBuf *src;
        StringBuf *name;

        param.cp_list = (const BattleRecorderListItem *)p_work->p_list_data;
        param.list_max = p_outline->data_num;
        param.res = res;
        param.unit = unit;
        param.ballCursor = p_work->ballMain;
        param.ballDecide = p_work->ballSub;
        param.pos = pos;
        p_work->p_list = BattleRecorderList_Init(&param, heapId);

        rank = GFL_StringBufCreate(0xff, heapId);
        src = GFL_MessageDataLoadStringBufferNew(msg, 0x7a);
        name = GFL_StringBufCreate(0xff, heapId);
        for (i = 0; i < p_outline->data_num; i++) {
            GFLBitmap *bmp = GFL_BitmapCreate(param.w, param.string_line, 0x20, heapId);

            GFL_BitmapFill(bmp, 0);
            WordSetNumber(p_work->p_word, 0, i + 1, 2, 0, TRUE);
            GFL_WordSetFormatStringBuffer(p_work->p_word, rank, src);
            GFL_StringBufLoadString(name, p_outline->data[i].profile.name);
            GFL_TextRendererDrawToBitmapEx(bmp, 16 - GFL_FontGetBlockWidth(rank, font, 0), 4, rank, font,
                                           BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR);
            GFL_TextRendererDrawToBitmapEx(bmp, 20, 4, name, font, BATTLE_RECORDER_BATTLE_VIDEO_RANK_PRINT_COLOR);
            BattleRecorderList_SetBmp(p_work->p_list, (u16)i, bmp);
        }
        GFL_StringBufFree(name);
        GFL_StringBufFree(rank);
        GFL_StringBufFree(src);
        BattleRecorderList_Write(p_work->p_list);
    }

    BattleRecorderBattleVideoRankList_CreateIcons(p_work, unit, heapId);
    // Scroll the icons to where the list was
    for (i = 0; i < pos->list; i++) {
        BattleRecorderBattleVideoRankList_ScrollIcons(p_work, i + 1, 1, heapId);
    }
}

static void BattleRecorderBattleVideoRankList_Exit(BattleRecorderBattleVideoRankList *p_work) {
    int i;

    BattleRecorderBattleVideoRankList_DeleteIcons(p_work);
    for (i = 0; i < BattleRecorderList_GetParam(p_work->p_list, BATTLE_RECORDER_LIST_PARAM_LISTMAX); i++) {
        GFL_BitmapFree(BattleRecorderList_GetBmp(p_work->p_list, (u16)i));
    }
    GFL_WordSetSystemFree(p_work->p_word);
    BattleRecorderList_Exit(p_work->p_list);
    ListMenuCore_FreeOptionList(p_work->p_list_data);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderBattleVideoRankList));
}

// Runs the list, and scrolls the icons when it has scrolled
static void BattleRecorderBattleVideoRankList_Main(BattleRecorderBattleVideoRankList *p_work, HeapID heapId) {
    u32 pre_list;
    u32 now_list;
    s8 slide;

    pre_list = BattleRecorderList_GetParam(p_work->p_list, BATTLE_RECORDER_LIST_PARAM_LIST);
    BattleRecorderList_Main(p_work->p_list);
    now_list = BattleRecorderList_GetParam(p_work->p_list, BATTLE_RECORDER_LIST_PARAM_LIST);
    slide = BattleRecorderList_GetParam(p_work->p_list, BATTLE_RECORDER_LIST_PARAM_SLIDE);
    if (slide != 0 && pre_list != now_list) {
        BattleRecorderBattleVideoRankList_ScrollIcons(p_work, now_list, slide, heapId);
    }
}

static u32 BattleRecorderBattleVideoRankList_GetSelect(const BattleRecorderBattleVideoRankList *cp_work) {
    return BattleRecorderList_GetSelect(cp_work->p_list);
}

// Makes the icons of the Pokémon of the first videos
static void BattleRecorderBattleVideoRankList_CreateIcons(BattleRecorderBattleVideoRankList *p_work,
                                                          CellActorUnit *unit, HeapID heapId) {
    int i;
    ArcTool *handle;
    CellActorSetup setup;
    int j;
    int num;

    if (p_work->p_outline->data_num < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX) {
        num = p_work->p_outline->data_num;
    } else {
        num = BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX;
    }

    handle = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(heapId));
    p_work->plt = CellActorSystem_LoadPlttEx(handle, PokemonIcon_GetPaletteFile(), CELL_ACTOR_VRAM_MAIN, 0x80, heapId);
    p_work->cel =
        CellActorSystem_LoadCellAnims(handle, PokemonIcon_GetCellFile_Main(), getOBJTileMapping_MainEng(), heapId);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.sequence = 1;
    setup.priority = 0;
    setup.bgPriority = 0;

    for (i = 0; i < num; i++) {
        BattleRecorderBattleVideoRankPokemonData pokemon;

        BattleRecorderBattleVideoRank_GetPokemonData(&p_work->p_outline->data[i], &pokemon);
        for (j = 0; j < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX; j++) {
            u32 species = pokemon.species[j];

            // An empty slot gets a hidden icon
            if (species == 0) {
                species = 1;
            }
            p_work->character[i][j] = CellActorSystem_LoadChars(
                handle, PokemonParty_GetIconIndex(species, pokemon.form[j], pokemon.gender[j], FALSE), FALSE,
                CELL_ACTOR_VRAM_MAIN, heapId);
            setup.x = j * 24 + 110;
            setup.y = i * 24 + 72;
            setup.priority = BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX - j;
            p_work->icon[i][j] = CellActor_Create(unit, p_work->character[i][j], p_work->plt, p_work->cel, &setup,
                                                  CELL_ACTOR_SURFACE_MAIN, heapId);
            CellActor_SetPalette(p_work->icon[i][j],
                                 PokemonIcon_GetPalette(species, pokemon.form[j], pokemon.gender[j], FALSE), 0);
            CellActor_SetObjMode(p_work->icon[i][j], 1);
            if (pokemon.species[j] == 0) {
                CellActor_SetVisible(p_work->icon[i][j], FALSE);
            } else {
                CellActor_SetVisible(p_work->icon[i][j], TRUE);
            }
        }
    }

    GFL_ArcToolFree(handle);
}

static void BattleRecorderBattleVideoRankList_DeleteIcons(BattleRecorderBattleVideoRankList *p_work) {
    int i;
    int j;

    CellActorSystem_FreeCellAnims(p_work->cel);
    CellActorSystem_FreePltt(p_work->plt);
    for (i = 0; i < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX; i++) {
        for (j = 0; j < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX; j++) {
            if (p_work->icon[i][j] != NULL) {
                CellActorSystem_FreeChars(p_work->character[i][j]);
                CellActor_Delete(p_work->icon[i][j]);
                p_work->icon[i][j] = NULL;
            }
        }
    }
}

// Scrolls the icons by a video, down if slide is 1 and up if -1, to show the five videos from list on: the icons
// take the graphics of the row after them, and the row that comes into view gets the graphics that went out of view
static void BattleRecorderBattleVideoRankList_ScrollIcons(BattleRecorderBattleVideoRankList *p_work, u32 list, s8 slide,
                                                          HeapID heapId) {
    ArcTool *handle;
    int row;
    int col;

    for (row = 0; row < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX; row++) {
        for (col = 0; col < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX; col++) {
            if (slide == 1 && row != BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1) {
                CellActor *src = p_work->icon[row + 1][col];
                CellActor *dst = p_work->icon[row][col];

                if (CellActor_IsVisible(src)) {
                    NNSG2dImageProxy proxy;
                    u8 plt;

                    CellActor_GetImageProxy(src, &proxy);
                    plt = CellActor_GetPalette(src);
                    CellActor_SetImageProxy(dst, &proxy);
                    CellActor_SetPalette(dst, plt, 0);
                    CellActor_SetVisible(dst, TRUE);
                } else {
                    CellActor_SetVisible(dst, FALSE);
                }
            } else if (slide == -1 && row != BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1) {
                CellActor *src = p_work->icon[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 2 - row][col];
                CellActor *dst = p_work->icon[BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1 - row][col];

                if (CellActor_IsVisible(src)) {
                    NNSG2dImageProxy proxy;
                    u8 plt;

                    CellActor_GetImageProxy(src, &proxy);
                    plt = CellActor_GetPalette(src);
                    CellActor_SetImageProxy(dst, &proxy);
                    CellActor_SetPalette(dst, plt, 0);
                    CellActor_SetVisible(dst, TRUE);
                } else {
                    CellActor_SetVisible(dst, FALSE);
                }
            }
        }
    }

    handle = GFL_ArcSystemCreateFileHandle(ARCID_POKEICON, HEAPID_TAIL(heapId));

    if (slide == -1) {
        p_work->characterTop--;
        if (p_work->characterTop < 0) {
            p_work->characterTop = BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1;
        }
    }

    for (col = 0; col < BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_COL_MAX; col++) {
        BattleRecorderBattleVideoRankPokemonData pokemon;

        if (slide == 1) {
            row = BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1;
        } else if (slide == -1) {
            row = 0;
        }
        BattleRecorderBattleVideoRank_GetPokemonData(&p_work->p_outline->data[row + list], &pokemon);
        if (pokemon.species[col] != 0) {
            NNSG2dCharacterData *character;
            NNSG2dImageProxy proxy;
            void *buf;

            buf = GFL_G2DIOReadOBJNCGRArc(
                handle, PokemonParty_GetIconIndex(pokemon.species[col], pokemon.form[col], pokemon.gender[col], FALSE),
                FALSE, &character, HEAPID_TAIL(heapId));
            CellActorSystem_ReplaceCharData(p_work->character[p_work->characterTop][col], character);
            CellActorSystem_GetCharProxy(p_work->character[p_work->characterTop][col], &proxy);
            CellActor_SetImageProxy(p_work->icon[row][col], &proxy);
            CellActor_SetPalette(
                p_work->icon[row][col],
                PokemonIcon_GetPalette(pokemon.species[col], pokemon.form[col], pokemon.gender[col], FALSE), 0);
            GFL_HeapFree(buf);
            CellActor_SetVisible(p_work->icon[row][col], TRUE);
        } else {
            CellActor_SetVisible(p_work->icon[row][col], FALSE);
        }
    }

    if (slide == 1) {
        p_work->characterTop++;
        if (p_work->characterTop > BATTLE_RECORDER_BATTLE_VIDEO_RANK_ICON_ROW_MAX - 1) {
            p_work->characterTop = 0;
        }
    }

    GFL_ArcToolFree(handle);
}

// The Pokémon shown for a video; multi modes use the first and third groups of three slots.
static void BattleRecorderBattleVideoRank_GetPokemonData(BattleRecorderOutline *outline,
                                                         BattleRecorderBattleVideoRankPokemonData *pokemon) {
    BattleRecHeader *header;
    u32 form;
    BOOL isMultiMode;
    u32 max;
    u32 modeIndex;
    int idx = 0;
    int i;

    MI_CpuFill8(pokemon, 0, sizeof(BattleRecorderBattleVideoRankPokemonData));
    header = &outline->header;
    modeIndex = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_MODE, 0);
    switch (modeIndex) {
    case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS:
    case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_FLAT:
    case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_NO_RESTRICTIONS_LAUNCHER:
    case BATTLE_RECORD_MODE_COLOSSEUM_MULTI_FLAT_LAUNCHER:
    case BATTLE_RECORD_MODE_BATTLE_SUBWAY_MULTI:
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
        species = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_SPECIES, i);
        form = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_FORM, i);
        gender = BattleRecord_GetHeaderValue(header, BATTLE_RECORD_HEADER_GENDER, i);
        if (species >= BATTLE_RECORDER_BATTLE_VIDEO_RANK_SPECIES_END) {
            species = 0;
        }
        if (species != 0) {
            pokemon->species[idx] = species;
            pokemon->form[idx] = form;
            pokemon->gender[idx] = gender;
            idx++;
        }
    }
}

// Whether the touch is on the list's cursor, which chooses the video under it
static BOOL BattleRecorderBattleVideoRank_GetTrgList(u32 x, u32 y) {
    BOOL ret = ((u32)(x - 80) <= 88) & ((u32)(y - 32) <= 56);

    if (ret) {
        GFL_SoundSEPlay(SEQ_SE_BREC_06);
    }
    return ret;
}
