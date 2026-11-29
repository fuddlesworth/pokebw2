// The ROM names this file research_top.c.
#include "types.h"
#include "app/research_radar/research_radar_bg_font.h"
#include "app/research_radar/research_radar_palette_anim.h"
#include "app/research_radar/research_radar_queue.h"
#include "app/research_radar/research_radar_research_common.h"
#include "app/research_radar/research_radar_research_top.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/net/net_game_beacon.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"

// The Research Radar's top screen, with a button for the list of surveys and one for the graph of the survey being
// run. The list's button is disabled until a second survey is unlocked. It is used by touch or with a cursor, and the
// screen it goes on to starts in the same mode

// The sequences of the screen, which run one after another from a queue
enum {
    SEQUENCE_SETUP,
    SEQUENCE_TOUCH,
    SEQUENCE_CURSOR,
    SEQUENCE_WAIT,
    SEQUENCE_FADE_OUT,
    SEQUENCE_TEARDOWN,
    SEQUENCE_END,
};

// The buttons, in the order of the cursor
enum {
    BUTTON_LIST,
    BUTTON_GRAPH,
    BUTTON_COUNT,
};

// The BGs: the buttons on the main engine's BG 2 and their labels on BG 3, and the sub engine's title on BG 6 and its
// text on BG 7, in front of the proc's BGs
#define BG_MAIN_BUTTONS 2

// The objects' resources, of the main engine and then of the sub engine
enum {
    OBJ_RESOURCE_MAIN_CHARS,
    OBJ_RESOURCE_MAIN_PALETTE,
    OBJ_RESOURCE_MAIN_CELL_ANIMS,
    OBJ_RESOURCE_SUB_CHARS,
    OBJ_RESOURCE_SUB_PALETTE,
    OBJ_RESOURCE_SUB_CELL_ANIMS,
    OBJ_RESOURCE_COUNT,
};

#define UNIT_COUNT 2
#define ACTOR_COUNT 1
#define MESSAGE_DATA_COUNT 2
#define BG_FONT_COUNT 4
#define BUTTON_RECT_COUNT 3

// The palette animations: the cursor's button, a cursor move, a button pressed, and the list's disabled button
enum {
    ANIM_CURSOR,
    ANIM_MOVE,
    ANIM_DECIDE,
    ANIM_DISABLED_1,
    ANIM_DISABLED_2,
    ANIM_COUNT,
};

// The frames a pressed button flashes before the screen fades out
#define DECIDE_WAIT_FRAMES 15

// The first survey is always there, and each of these event flags unlocks one more
#define FIRST_SURVEY_FLAG 0xbf
#define LAST_SURVEY_FLAG 0xc7

struct ResearchTop {
    ResearchCommon *common;
    HeapID heapId;
    Font *font;
    MessageData *messageData[MESSAGE_DATA_COUNT];
    Queue *queue;
    u32 seq;
    u32 sequenceState;
    u32 seqFrames;
    u32 waitFrames;
    int cursor;
    TouchRect buttonRects[BUTTON_RECT_COUNT];
    PaletteAnim *animes[ANIM_COUNT];
    BGFont *bgFonts[BG_FONT_COUNT];
    u32 objResource[OBJ_RESOURCE_COUNT];
    CellActorUnit *units[UNIT_COUNT];
    CellActor *actors[ACTOR_COUNT];
    BOOL sequenceDone;
    // Whether the icon of a new survey result is shown
    BOOL newIconShown;
    BOOL isEnd;
    u32 next;
};

typedef struct {
    BGFontWindow window;
    u32 messageDataIndex;
    u32 stringId;
    BOOL centered;
} BGFontEntry;

static void ResearchTop_SequenceSetup(ResearchTop *work);
static void ResearchTop_SequenceTouch(ResearchTop *work);
static void ResearchTop_SequenceCursor(ResearchTop *work);
static void ResearchTop_SequenceWait(ResearchTop *work);
static void ResearchTop_SequenceFadeOut(ResearchTop *work);
static void ResearchTop_SequenceTeardown(ResearchTop *work);
static void ResearchTop_PushSequence(ResearchTop *work, u32 seq);
static void ResearchTop_EndSequence(ResearchTop *work);
static void ResearchTop_UpdateSequence(ResearchTop *work);
static void ResearchTop_SetSequence(ResearchTop *work, u32 seq);
static u32 ResearchTop_GetSequenceState(ResearchTop *work);
static void ResearchTop_NextSequenceState(ResearchTop *work);
static u32 ResearchTop_GetStartSequence(ResearchTop *work);
static void ResearchTop_SetTouchMode(ResearchTop *work, BOOL touch);
static void ResearchTop_SetNext(ResearchTop *work, u32 next);
static void ResearchTop_CheckNewResult(ResearchTop *work);
static void ResearchTop_CursorUp(ResearchTop *work);
static void ResearchTop_CursorDown(ResearchTop *work);
static void ResearchTop_MoveCursorTo(ResearchTop *work, int pos);
static void ResearchTop_HighlightButton(int button);
static void ResearchTop_UnhighlightButton(int button);
static void ResearchTop_DisableListButton(ResearchTop *work);
static void ResearchTop_StartReturnAnim(ResearchTop *work);
static void ResearchTop_ShowNewIcon(ResearchTop *work);
static void ResearchTop_FadeIn(void);
static void ResearchTop_FadeOut(void);
static void ResearchTop_CountFrame(ResearchTop *work);
static u32 ResearchTop_GetSequenceFrames(ResearchTop *work);
static void ResearchTop_SetWait(ResearchTop *work, u32 frames);
static u32 ResearchTop_GetWait(ResearchTop *work);
static void ResearchTop_MoveCursor(ResearchTop *work, int dir);
static void ResearchTop_SetCursor(ResearchTop *work, int pos);
static BOOL ResearchTop_IsButtonEnabled(ResearchTop *work, int button);
static u32 ResearchTop_GetObjResource(ResearchTop *work, u32 index);
static CellActorUnit *ResearchTop_GetUnit(ResearchTop *work, u32 index);
static CellActor *ResearchTop_GetActor(ResearchTop *work, u32 index);
static void ResearchTop_StartPaletteAnim(ResearchTop *work, u32 index);
static void ResearchTop_StopPaletteAnim(ResearchTop *work, u32 index);
static void ResearchTop_UpdatePaletteAnimes(ResearchTop *work);
static u8 ResearchTop_CountSurveys(ResearchTop *work);
static ResearchCommon *ResearchTop_GetCommon(ResearchTop *work);
static void ResearchTop_SetCommon(ResearchTop *work, ResearchCommon *common);
static void ResearchTop_SetHeapID(ResearchTop *work, HeapID heapId);
static BOOL ResearchTop_IsForceExit(ResearchTop *work);
static ResearchTop *ResearchTop_Alloc(HeapID heapId);
static void ResearchTop_Free(ResearchTop *work);
static void ResearchTop_InitWork(ResearchTop *work);
static void ResearchTop_InitCursor(ResearchTop *work);
static void ResearchTop_ClearFont(ResearchTop *work);
static void ResearchTop_CreateFont(ResearchTop *work);
static void ResearchTop_DeleteFont(ResearchTop *work);
static void ResearchTop_ClearMessageData(ResearchTop *work);
static void ResearchTop_LoadMessageData(ResearchTop *work);
static void ResearchTop_FreeMessageData(ResearchTop *work);
static void ResearchTop_InitButtonRects(ResearchTop *work);
static void ResearchTop_ClearQueue(ResearchTop *work);
static void ResearchTop_CreateQueue(ResearchTop *work);
static void ResearchTop_DeleteQueue(ResearchTop *work);
static void ResearchTop_InitBG(ResearchTop *work);
static void ResearchTop_ExitBG(ResearchTop *work);
static void ResearchTop_LoadSubBG(ResearchTop *work);
static void ResearchTop_UnloadSubBG(ResearchTop *work);
static void ResearchTop_InitSubText(ResearchTop *work);
static void ResearchTop_ExitSubText(ResearchTop *work);
static void ResearchTop_LoadMainBG(ResearchTop *work);
static void ResearchTop_UnloadMainBG(ResearchTop *work);
static void ResearchTop_InitMainText(ResearchTop *work);
static void ResearchTop_ExitMainText(ResearchTop *work);
static void ResearchTop_ClearBGFonts(ResearchTop *work);
static void ResearchTop_CreateBGFonts(ResearchTop *work);
static void ResearchTop_DeleteBGFonts(ResearchTop *work);
static void ResearchTop_ClearObjResource(ResearchTop *work);
static void ResearchTop_LoadSubObjResource(ResearchTop *work);
static void ResearchTop_FreeSubObjResource(ResearchTop *work);
static void ResearchTop_LoadMainObjResource(ResearchTop *work);
static void ResearchTop_FreeMainObjResource(ResearchTop *work);
static void ResearchTop_ClearUnits(ResearchTop *work);
static void ResearchTop_CreateUnits(ResearchTop *work);
static void ResearchTop_DeleteUnits(ResearchTop *work);
static void ResearchTop_ClearActors(ResearchTop *work);
static void ResearchTop_CreateActors(ResearchTop *work);
static void ResearchTop_DeleteActors(ResearchTop *work);
static void ResearchTop_ClearPaletteAnimes(ResearchTop *work);
static void ResearchTop_CreatePaletteAnimes(ResearchTop *work);
static void ResearchTop_DeletePaletteAnimes(ResearchTop *work);
static void ResearchTop_SetupPaletteAnimes(ResearchTop *work);
static void ResearchTop_RestorePalettes(ResearchTop *work);
static void ResearchTop_VBlank(void *data);
static void ResearchTop_SetVBlank(ResearchTop *work);
static void ResearchTop_ResetVBlank(ResearchTop *work);
static void ResearchTop_ShowCommIcon(ResearchTop *work);

static const u8 sTopUnitPriorities[UNIT_COUNT] = { 0, 0 };

static const u16 sTopUnitCounts[UNIT_COUNT] = { 10, 10 };

static const u32 sTopMessageFiles[MESSAGE_DATA_COUNT] = { 0x168, 0x163 };

static const ResearchRect sTopButtonRects[BUTTON_RECT_COUNT] = {
    { 24, 232, 40, 80 },
    { 24, 232, 96, 136 },
#ifdef BUGFIX
    { 0, 0, TOUCH_RECT_END, 0 },
#else
    // BUG: The end of the table is written as a TouchRect, with TOUCH_RECT_END in the first field, which is left here,
    // so the copy in the work has no end and the touch panel goes on reading the work after it
    { TOUCH_RECT_END, 0, 0, 0 },
#endif
};

static const BGSystemLCDConfig sTopLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

// The icon of a new result
static const ResearchActorSetup sTopActors[ACTOR_COUNT] = {
    { 32, 104, 5, 0, 0, 1, OBJ_RESOURCE_MAIN_CHARS, OBJ_RESOURCE_MAIN_PALETTE, OBJ_RESOURCE_MAIN_CELL_ANIMS, 0 }
};

static const BGSetup sTopBGSubText = { 0,
                                       0,
                                       0x800,
                                       0,
                                       BGRES_256x256,
                                       GX_BG_COLORMODE_16,
                                       GX_BG_SCRBASE(0x1800),
                                       GX_BG_CHARBASE(0x10000),
                                       0x8000,
                                       GX_BG_EXTPLTT_01,
                                       0,
                                       GX_BG_AREAOVER_XLU,
                                       FALSE };

static const BGSetup sTopBGMainText = { 0,
                                        0,
                                        0x800,
                                        0,
                                        BGRES_256x256,
                                        GX_BG_COLORMODE_16,
                                        GX_BG_SCRBASE(0x1000),
                                        GX_BG_CHARBASE(0x10000),
                                        0x8000,
                                        GX_BG_EXTPLTT_01,
                                        1,
                                        GX_BG_AREAOVER_XLU,
                                        FALSE };

static const BGSetup sTopBGSubTitle = { 0,
                                        0,
                                        0x800,
                                        0,
                                        BGRES_256x256,
                                        GX_BG_COLORMODE_16,
                                        GX_BG_SCRBASE(0x1000),
                                        GX_BG_CHARBASE(0x04000),
                                        0x8000,
                                        GX_BG_EXTPLTT_01,
                                        1,
                                        GX_BG_AREAOVER_XLU,
                                        FALSE };

static const BGSetup sTopBGMainButtons = { 0,
                                           0,
                                           0x800,
                                           0,
                                           BGRES_256x256,
                                           GX_BG_COLORMODE_16,
                                           GX_BG_SCRBASE(0x0800),
                                           GX_BG_CHARBASE(0x04000),
                                           0x8000,
                                           GX_BG_EXTPLTT_01,
                                           2,
                                           GX_BG_AREAOVER_XLU,
                                           FALSE };

static const BGFontEntry sTopBGFonts[BG_FONT_COUNT] = {
    { { RESEARCH_RADAR_BG_SUB_TEXT, 0, 17, 32, 6, 0, 16, 15, 3, 4, 0 }, 0, 1, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 0, 28, 4, 0, 4, 14, 3, 4, 0 }, 0, 0, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 3, 5, 26, 5, 0, 16, 14, 1, 2, 0 }, 0, 2, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 3, 12, 26, 5, 0, 16, 14, 1, 2, 0 }, 0, 3, FALSE },
};

static const ResearchPaletteAnimSetup sTopPaletteAnimes[ANIM_COUNT] = {
    { (u16 *)(HW_BG_PLTT + 0x146), (const u16 *)(HW_BG_PLTT + 0x146), 3, 0, 0xffff },
    { (u16 *)(HW_BG_PLTT + 0x14c), (const u16 *)(HW_BG_PLTT + 0x14c), 1, 4, 0xffff },
    { (u16 *)(HW_BG_PLTT + 0x14c), (const u16 *)(HW_BG_PLTT + 0x14c), 1, 3, 0xffff },
    { (u16 *)(HW_BG_PLTT + 0xa0), (const u16 *)(HW_BG_PLTT + 0xa0), 16, 9, 0 },
    { (u16 *)(HW_BG_PLTT + 0x1e0), (const u16 *)(HW_BG_PLTT + 0x1e0), 16, 9, 0 },
};

ResearchTop *ResearchTop_Create(ResearchCommon *common) {
    HeapID heapId = ResearchCommon_GetHeapID(common);
    ResearchTop *work = ResearchTop_Alloc(heapId);

    ResearchTop_InitWork(work);
    ResearchTop_SetHeapID(work, heapId);
    ResearchTop_SetCommon(work, common);
    return work;
}

void ResearchTop_Delete(ResearchTop *work) {
    ResearchTop_DeleteQueue(work);
    ResearchTop_Free(work);
}

void ResearchTop_Main(ResearchTop *work) {
    switch (work->seq) {
    case SEQUENCE_SETUP:
        ResearchTop_SequenceSetup(work);
        break;
    case SEQUENCE_TOUCH:
        ResearchTop_SequenceTouch(work);
        break;
    case SEQUENCE_CURSOR:
        ResearchTop_SequenceCursor(work);
        break;
    case SEQUENCE_WAIT:
        ResearchTop_SequenceWait(work);
        break;
    case SEQUENCE_FADE_OUT:
        ResearchTop_SequenceFadeOut(work);
        break;
    case SEQUENCE_TEARDOWN:
        ResearchTop_SequenceTeardown(work);
        break;
    case SEQUENCE_END:
        return;
    }

    if (!ResearchTop_IsEnd(work)) {
        ResearchTop_CheckNewResult(work);
        ResearchTop_UpdatePaletteAnimes(work);
        ResearchCommon_UpdatePaletteAnim(work->common);
        CellActorSystem_Draw();
    }
    ResearchTop_CountFrame(work);
    ResearchTop_UpdateSequence(work);
}

BOOL ResearchTop_IsEnd(ResearchTop *work) {
    if (work->isEnd) {
        return TRUE;
    }
    return FALSE;
}

u32 ResearchTop_GetNext(ResearchTop *work) {
    return work->next;
}

static void ResearchTop_SequenceSetup(ResearchTop *work) {
    u32 startSequence;

    ResearchTop_CreateQueue(work);
    ResearchTop_CreateFont(work);
    ResearchTop_LoadMessageData(work);
    ResearchTop_InitButtonRects(work);
    ResearchTop_InitCursor(work);
    ResearchTop_InitBG(work);
    ResearchTop_LoadSubBG(work);
    ResearchTop_InitSubText(work);
    ResearchTop_LoadMainBG(work);
    ResearchTop_InitMainText(work);
    ResearchTop_CreateBGFonts(work);
    ResearchTop_LoadSubObjResource(work);
    ResearchTop_LoadMainObjResource(work);
    ResearchTop_CreateUnits(work);
    ResearchTop_CreateActors(work);
    ResearchTop_CreatePaletteAnimes(work);
    ResearchTop_SetupPaletteAnimes(work);
    ResearchTop_ShowCommIcon(work);
    ResearchTop_SetVBlank(work);

    if (!ResearchTop_IsButtonEnabled(work, BUTTON_LIST)) {
        ResearchTop_DisableListButton(work);
    }

    startSequence = ResearchTop_GetStartSequence(work);
    ResearchTop_PushSequence(work, ResearchTop_GetStartSequence(work));
    if (startSequence == SEQUENCE_CURSOR) {
        ResearchTop_HighlightButton(work->cursor);
        ResearchTop_StartPaletteAnim(work, ANIM_CURSOR);
    }

    ResearchTop_FadeIn();
    ResearchTop_EndSequence(work);
}

static void ResearchTop_SequenceTouch(ResearchTop *work) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 button = GFL_HIDGetTouchPressedRect(work->buttonRects);
    s32 commonButton = GFL_HIDGetTouchPressedRect(ResearchCommon_GetTouchRects(work->common));

    if (ResearchTop_IsForceExit(work) || commonButton == RESEARCH_COMMON_BUTTON_RETURN) {
        ResearchTop_SetTouchMode(work, TRUE);
        ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_EXIT);
        ResearchTop_StartReturnAnim(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(work);
        ResearchTop_PushSequence(work, SEQUENCE_WAIT);
        ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
    } else if (keys & PAD_BUTTON_B) {
        ResearchTop_SetTouchMode(work, FALSE);
        ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_EXIT);
        ResearchTop_StartReturnAnim(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(work);
        ResearchTop_PushSequence(work, SEQUENCE_WAIT);
        ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
    } else if ((keys & PAD_KEY_UP) || (keys & PAD_KEY_DOWN) || (keys & PAD_KEY_LEFT) || (keys & PAD_KEY_RIGHT) ||
               (keys & PAD_BUTTON_A)) {
        ResearchTop_HighlightButton(work->cursor);
        ResearchTop_StartPaletteAnim(work, ANIM_CURSOR);
        ResearchTop_EndSequence(work);
        ResearchTop_PushSequence(work, SEQUENCE_CURSOR);
    } else if (button == BUTTON_LIST) {
        if (ResearchTop_IsButtonEnabled(work, BUTTON_LIST)) {
            ResearchTop_SetTouchMode(work, TRUE);
            ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_LIST);
            ResearchTop_MoveCursorTo(work, BUTTON_LIST);
            ResearchTop_HighlightButton(work->cursor);
            ResearchTop_StopPaletteAnim(work, ANIM_CURSOR);
            ResearchTop_StartPaletteAnim(work, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
            ResearchTop_EndSequence(work);
            ResearchTop_PushSequence(work, SEQUENCE_WAIT);
            ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
            ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    } else if (button == BUTTON_GRAPH) {
        if (ResearchTop_IsButtonEnabled(work, BUTTON_GRAPH)) {
            ResearchTop_SetTouchMode(work, TRUE);
            ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_GRAPH);
            ResearchTop_MoveCursorTo(work, BUTTON_GRAPH);
            ResearchTop_HighlightButton(work->cursor);
            ResearchTop_StopPaletteAnim(work, ANIM_CURSOR);
            ResearchTop_StartPaletteAnim(work, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
            ResearchTop_EndSequence(work);
            ResearchTop_PushSequence(work, SEQUENCE_WAIT);
            ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
            ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    }
}

static void ResearchTop_SequenceCursor(ResearchTop *work) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 button = GFL_HIDGetTouchPressedRect(work->buttonRects);
    s32 commonButton = GFL_HIDGetTouchPressedRect(ResearchCommon_GetTouchRects(work->common));

    if (ResearchTop_IsForceExit(work) || commonButton == RESEARCH_COMMON_BUTTON_RETURN) {
        ResearchTop_SetTouchMode(work, TRUE);
        ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_EXIT);
        ResearchTop_StartReturnAnim(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(work);
        ResearchTop_PushSequence(work, SEQUENCE_WAIT);
        ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
        return;
    }

    if (keys & PAD_KEY_UP) {
        ResearchTop_CursorUp(work);
    }
    if (keys & PAD_KEY_DOWN) {
        ResearchTop_CursorDown(work);
    }

    if (keys & PAD_BUTTON_A) {
        ResearchTop_SetTouchMode(work, FALSE);
        ResearchTop_StopPaletteAnim(work, ANIM_CURSOR);
        ResearchTop_StartPaletteAnim(work, ANIM_DECIDE);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(work);
        ResearchTop_PushSequence(work, SEQUENCE_WAIT);
        ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
        switch (work->cursor) {
        case BUTTON_LIST:
            ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_LIST);
            break;
        case BUTTON_GRAPH:
            ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_GRAPH);
            break;
        default:
            ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_EXIT);
            break;
        }
    } else if (button == BUTTON_LIST) {
        if (ResearchTop_IsButtonEnabled(work, BUTTON_LIST)) {
            ResearchTop_SetTouchMode(work, TRUE);
            ResearchTop_MoveCursorTo(work, BUTTON_LIST);
            ResearchTop_StopPaletteAnim(work, ANIM_CURSOR);
            ResearchTop_StartPaletteAnim(work, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_LIST);
            ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
            ResearchTop_EndSequence(work);
            ResearchTop_PushSequence(work, SEQUENCE_WAIT);
            ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
            ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    } else if (button == BUTTON_GRAPH) {
        if (ResearchTop_IsButtonEnabled(work, BUTTON_GRAPH)) {
            ResearchTop_SetTouchMode(work, TRUE);
            ResearchTop_MoveCursorTo(work, BUTTON_GRAPH);
            ResearchTop_StopPaletteAnim(work, ANIM_CURSOR);
            ResearchTop_StartPaletteAnim(work, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_GRAPH);
            ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
            ResearchTop_EndSequence(work);
            ResearchTop_PushSequence(work, SEQUENCE_WAIT);
            ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
            ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    } else if (keys & PAD_BUTTON_B) {
        ResearchTop_StartReturnAnim(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchTop_SetNext(work, RESEARCH_TOP_NEXT_EXIT);
        ResearchTop_SetWait(work, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(work);
        ResearchTop_PushSequence(work, SEQUENCE_WAIT);
        ResearchTop_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(work, SEQUENCE_TEARDOWN);
    }
}

static void ResearchTop_SequenceWait(ResearchTop *work) {
    if (ResearchTop_GetWait(work) < ResearchTop_GetSequenceFrames(work)) {
        ResearchTop_EndSequence(work);
    }
}

enum {
    FADE_OUT_STEP_START = 0,
    FADE_OUT_STEP_WAIT,
};

static void ResearchTop_SequenceFadeOut(ResearchTop *work) {
    switch (ResearchTop_GetSequenceState(work)) {
    case FADE_OUT_STEP_START:
        ResearchTop_FadeOut();
        ResearchTop_NextSequenceState(work);
        break;
    case FADE_OUT_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            ResearchTop_EndSequence(work);
        }
        break;
    }
}

static void ResearchTop_SequenceTeardown(ResearchTop *work) {
    ResearchTop_ResetVBlank(work);
    ResearchCommon_StopPaletteAnim(work->common);
    ResearchCommon_RestorePalette(work->common);
    ResearchTop_RestorePalettes(work);
    ResearchTop_DeletePaletteAnimes(work);
    ResearchTop_DeleteActors(work);
    ResearchTop_DeleteUnits(work);
    ResearchTop_FreeSubObjResource(work);
    ResearchTop_FreeMainObjResource(work);
    ResearchTop_DeleteBGFonts(work);
    ResearchTop_ExitMainText(work);
    ResearchTop_UnloadMainBG(work);
    ResearchTop_ExitSubText(work);
    ResearchTop_UnloadSubBG(work);
    ResearchTop_ExitBG(work);
    ResearchTop_FreeMessageData(work);
    ResearchTop_DeleteFont(work);
    work->isEnd = TRUE;
    ResearchTop_PushSequence(work, SEQUENCE_END);
    ResearchTop_EndSequence(work);
}

static void ResearchTop_PushSequence(ResearchTop *work, u32 seq) {
    Queue_Push(work->queue, seq);
}

static void ResearchTop_EndSequence(ResearchTop *work) {
    work->sequenceDone = TRUE;
}

static void ResearchTop_UpdateSequence(ResearchTop *work) {
    if (work->sequenceDone && !Queue_IsEmpty(work->queue)) {
        ResearchTop_SetSequence(work, Queue_Pop(work->queue));
    }
}

static void ResearchTop_SetSequence(ResearchTop *work, u32 seq) {
    work->seq = seq;
    work->sequenceState = 0;
    work->seqFrames = 0;
    work->sequenceDone = FALSE;
}

static u32 ResearchTop_GetSequenceState(ResearchTop *work) {
    return work->sequenceState;
}

static void ResearchTop_NextSequenceState(ResearchTop *work) {
    work->sequenceState++;
}

// The sequence the screen starts with: the cursor's, when the screen was entered from another screen without touch
static u32 ResearchTop_GetStartSequence(ResearchTop *work) {
    ResearchCommon *common = work->common;
    u32 previousSequence = ResearchCommon_GetPreviousSequence(common);
    BOOL touch = ResearchCommon_GetTouchMode(common);

    if (previousSequence != RESEARCH_SEQUENCE_INIT && !touch) {
        return SEQUENCE_CURSOR;
    }
    return SEQUENCE_TOUCH;
}

static void ResearchTop_SetTouchMode(ResearchTop *work, BOOL touch) {
    ResearchCommon_SetTouchMode(work->common, touch);
}

static void ResearchTop_SetNext(ResearchTop *work, u32 next) {
    work->next = next;
}

static void ResearchTop_CheckNewResult(ResearchTop *work) {
    if (!work->newIconShown && GameBeaconSystem_PopSurveyUpdated() == TRUE) {
        work->newIconShown = TRUE;
        ResearchTop_ShowNewIcon(work);
    }
}

static void ResearchTop_CursorUp(ResearchTop *work) {
    ResearchTop_UnhighlightButton(work->cursor);
    ResearchTop_MoveCursor(work, -1);
    ResearchTop_HighlightButton(work->cursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchTop_StartPaletteAnim(work, ANIM_MOVE);
}

static void ResearchTop_CursorDown(ResearchTop *work) {
    ResearchTop_UnhighlightButton(work->cursor);
    ResearchTop_MoveCursor(work, 1);
    ResearchTop_HighlightButton(work->cursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchTop_StartPaletteAnim(work, ANIM_MOVE);
}

static void ResearchTop_MoveCursorTo(ResearchTop *work, int pos) {
    ResearchTop_UnhighlightButton(work->cursor);
    ResearchTop_SetCursor(work, pos);
    ResearchTop_HighlightButton(work->cursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchTop_StartPaletteAnim(work, ANIM_MOVE);
}

static void ResearchTop_HighlightButton(int button) {
    u8 bg, x, y, width, height, palette;

    switch (button) {
    case BUTTON_LIST:
        bg = BG_MAIN_BUTTONS;
        x = 3;
        y = 5;
        width = 26;
        height = 5;
        palette = 10;
        break;
    case BUTTON_GRAPH:
        bg = BG_MAIN_BUTTONS;
        x = 3;
        y = 12;
        width = 26;
        height = 5;
        palette = 10;
        break;
    default:
        return;
    }
    GFL_BGSystemSetScriptPaletteNumber(bg, x, y, width, height, palette);
    GFL_BGSystemLoadScript(bg);
}

static void ResearchTop_UnhighlightButton(int button) {
    u8 bg, x, y, width, height, palette;

    switch (button) {
    case BUTTON_LIST:
        bg = BG_MAIN_BUTTONS;
        x = 3;
        y = 5;
        width = 26;
        height = 5;
        palette = 5;
        break;
    case BUTTON_GRAPH:
        bg = BG_MAIN_BUTTONS;
        x = 3;
        y = 12;
        width = 26;
        height = 5;
        palette = 6;
        break;
    default:
        return;
    }
    GFL_BGSystemSetScriptPaletteNumber(bg, x, y, width, height, palette);
    GFL_BGSystemLoadScript(bg);
}

static void ResearchTop_DisableListButton(ResearchTop *work) {
    BGFont_SetPalette(work->bgFonts[2], 15);
    ResearchTop_StartPaletteAnim(work, ANIM_DISABLED_1);
    ResearchTop_StartPaletteAnim(work, ANIM_DISABLED_2);
}

static void ResearchTop_StartReturnAnim(ResearchTop *work) {
    ResearchCommon_StartPaletteAnim(work->common, 0);
}

static void ResearchTop_ShowNewIcon(ResearchTop *work) {
    CellActor *actor = ResearchTop_GetActor(work, 0);

    CellActor_SetVisible(actor, TRUE);
    CellActor_SetAutoAnim(actor, TRUE);
    CellActor_SetAutoAnimSpeed(actor, FX32_ONE);
    CellActor_SetAnimTime(actor, 0);
}

static void ResearchTop_FadeIn(void) {
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
}

static void ResearchTop_FadeOut(void) {
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
}

static void ResearchTop_CountFrame(ResearchTop *work) {
    work->seqFrames++;
}

static u32 ResearchTop_GetSequenceFrames(ResearchTop *work) {
    return work->seqFrames;
}

static void ResearchTop_SetWait(ResearchTop *work, u32 frames) {
    work->waitFrames = frames;
}

static u32 ResearchTop_GetWait(ResearchTop *work) {
    return work->waitFrames;
}

static void ResearchTop_MoveCursor(ResearchTop *work, int dir) {
    int pos = work->cursor;

    do {
        pos = (pos + dir + BUTTON_COUNT) % BUTTON_COUNT;
    } while (!ResearchTop_IsButtonEnabled(work, pos));
    work->cursor = pos;
}

static void ResearchTop_SetCursor(ResearchTop *work, int pos) {
    work->cursor = pos;
}

static BOOL ResearchTop_IsButtonEnabled(ResearchTop *work, int button) {
    if (button == BUTTON_LIST) {
        if (ResearchTop_CountSurveys(work) > 1) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

static u32 ResearchTop_GetObjResource(ResearchTop *work, u32 index) {
    return work->objResource[index];
}

static CellActorUnit *ResearchTop_GetUnit(ResearchTop *work, u32 index) {
    return work->units[index];
}

static CellActor *ResearchTop_GetActor(ResearchTop *work, u32 index) {
    return work->actors[index];
}

static void ResearchTop_StartPaletteAnim(ResearchTop *work, u32 index) {
    PaletteAnim_Start(work->animes[index], sTopPaletteAnimes[index].mode, sTopPaletteAnimes[index].color);
}

static void ResearchTop_StopPaletteAnim(ResearchTop *work, u32 index) {
    PaletteAnim_Stop(work->animes[index]);
}

static void ResearchTop_UpdatePaletteAnimes(ResearchTop *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Update(work->animes[i]);
    }
}

static u8 ResearchTop_CountSurveys(ResearchTop *work) {
    EventWork *eventWork = GameData_GetEventWork(ResearchCommon_GetGameData(work->common));
    int count = 1;

    if (EventWork_FlagGet(eventWork, FIRST_SURVEY_FLAG) == TRUE) {
        count++;
    }
    if (EventWork_FlagGet(eventWork, FIRST_SURVEY_FLAG + 1) == TRUE) {
        count++;
    }
    if (EventWork_FlagGet(eventWork, FIRST_SURVEY_FLAG + 2) == TRUE) {
        count++;
    }
    if (EventWork_FlagGet(eventWork, FIRST_SURVEY_FLAG + 3) == TRUE) {
        count++;
    }
    if (EventWork_FlagGet(eventWork, FIRST_SURVEY_FLAG + 4) == TRUE) {
        count++;
    }
    if (EventWork_FlagGet(eventWork, FIRST_SURVEY_FLAG + 5) == TRUE) {
        count++;
    }
    if (EventWork_FlagGet(eventWork, FIRST_SURVEY_FLAG + 6) == TRUE) {
        count++;
    }
    if (EventWork_FlagGet(eventWork, FIRST_SURVEY_FLAG + 7) == TRUE) {
        count++;
    }
    if (EventWork_FlagGet(eventWork, LAST_SURVEY_FLAG) == TRUE) {
        count++;
    }
    return count;
}

static ResearchCommon *ResearchTop_GetCommon(ResearchTop *work) {
    return work->common;
}

static void ResearchTop_SetCommon(ResearchTop *work, ResearchCommon *common) {
    work->common = common;
}

static void ResearchTop_SetHeapID(ResearchTop *work, HeapID heapId) {
    work->heapId = heapId;
}

static BOOL ResearchTop_IsForceExit(ResearchTop *work) {
    return ResearchCommon_IsForceExit(ResearchTop_GetCommon(work));
}

static ResearchTop *ResearchTop_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(ResearchTop), FALSE, "research_top.c", 1486);
}

static void ResearchTop_Free(ResearchTop *work) {
    GFL_HeapFree(work);
}

static void ResearchTop_InitWork(ResearchTop *work) {
    work->sequenceDone = FALSE;
    work->newIconShown = FALSE;
    work->isEnd = FALSE;
    work->seq = SEQUENCE_SETUP;
    work->seqFrames = 0;
    work->waitFrames = 0;
    work->cursor = BUTTON_LIST;
    work->next = RESEARCH_TOP_NEXT_EXIT;
    work->sequenceState = 0;
    ResearchTop_ClearObjResource(work);
    ResearchTop_ClearQueue(work);
    ResearchTop_ClearMessageData(work);
    ResearchTop_ClearFont(work);
    ResearchTop_ClearBGFonts(work);
    ResearchTop_ClearUnits(work);
    ResearchTop_ClearActors(work);
    ResearchTop_ClearPaletteAnimes(work);
}

// Puts the cursor on the button of the screen it came back from, when that wasn't by touch
static void ResearchTop_InitCursor(ResearchTop *work) {
    ResearchCommon *common = work->common;
    u32 previousSequence = ResearchCommon_GetPreviousSequence(common);
    BOOL touch = ResearchCommon_GetTouchMode(common);
    int pos;

    if (previousSequence != RESEARCH_SEQUENCE_INIT && !touch) {
        switch (previousSequence) {
        default:
        case RESEARCH_SEQUENCE_LIST:
            pos = BUTTON_LIST;
            break;
        case RESEARCH_SEQUENCE_GRAPH:
            pos = BUTTON_GRAPH;
            break;
        }
        ResearchTop_SetCursor(work, pos);
        return;
    }

    if (ResearchTop_IsButtonEnabled(work, BUTTON_LIST)) {
        ResearchTop_SetCursor(work, BUTTON_LIST);
    } else {
        ResearchTop_SetCursor(work, BUTTON_GRAPH);
    }
}

static void ResearchTop_ClearFont(ResearchTop *work) {
    work->font = NULL;
}

static void ResearchTop_CreateFont(ResearchTop *work) {
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
}

static void ResearchTop_DeleteFont(ResearchTop *work) {
    GFL_FontFree(work->font);
}

static void ResearchTop_ClearMessageData(ResearchTop *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        work->messageData[i] = NULL;
    }
}

static void ResearchTop_LoadMessageData(ResearchTop *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        work->messageData[i] =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, sTopMessageFiles[i], work->heapId);
    }
}

static void ResearchTop_FreeMessageData(ResearchTop *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        GFL_MessageDataFree(work->messageData[i]);
    }
}

static void ResearchTop_InitButtonRects(ResearchTop *work) {
    int i;

    for (i = 0; i < BUTTON_RECT_COUNT; i++) {
        work->buttonRects[i].left = sTopButtonRects[i].left;
        work->buttonRects[i].right = sTopButtonRects[i].right;
        work->buttonRects[i].top = sTopButtonRects[i].top;
        work->buttonRects[i].bottom = sTopButtonRects[i].bottom;
    }
}

static void ResearchTop_ClearQueue(ResearchTop *work) {
    work->queue = NULL;
}

static void ResearchTop_CreateQueue(ResearchTop *work) {
    work->queue = Queue_Create(10, work->heapId);
}

static void ResearchTop_DeleteQueue(ResearchTop *work) {
    Queue_Delete(work->queue);
}

static void ResearchTop_InitBG(ResearchTop *work) {
    GFL_BGSystemSetLCDConfig(&sTopLCDConfig);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_SUB_TITLE, &sTopBGSubTitle, BGMODE_TEXT);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_SUB_TEXT, &sTopBGSubText, BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_MAIN_BUTTONS, &sTopBGMainButtons, BGMODE_TEXT);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_MAIN_TEXT, &sTopBGMainText, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_SUB_BACK, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_SUB_PATTERN, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_SUB_TITLE, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_SUB_TEXT, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_MAIN_FRAME, TRUE);
    GFL_BGSystemSetBGEnabled(BG_MAIN_BUTTONS, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_MAIN_TEXT, TRUE);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 7, 15);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG1, 16, 5);
    BmpWindow_InitAllocator(work->heapId);
}

static void ResearchTop_ExitBG(ResearchTop *work) {
    BmpWindow_FreeAllocator();
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_MAIN_TEXT);
    GFL_BGSystemReleaseBG(BG_MAIN_BUTTONS);
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_SUB_TEXT);
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_SUB_TITLE);
}

static void ResearchTop_LoadSubBG(ResearchTop *work) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, work->heapId);
    void *file = GFL_ArcToolReadHeapNew(handle, 13, work->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(RESEARCH_RADAR_BG_SUB_TITLE, screen->rawData, 0, 0, 32, 24);
    GFL_BGSystemLoadScript(RESEARCH_RADAR_BG_SUB_TITLE);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchTop_UnloadSubBG(ResearchTop *work) {
}

static void ResearchTop_InitSubText(ResearchTop *work) {
    GFL_BGSystemFillChar(RESEARCH_RADAR_BG_SUB_TEXT, 0, 1, 0);
    GFL_BGSystemClearScript(RESEARCH_RADAR_BG_SUB_TEXT);
}

static void ResearchTop_ExitSubText(ResearchTop *work) {
    GFL_BGSystemFreeFilledChar(RESEARCH_RADAR_BG_SUB_TEXT, 1, 0);
}

static void ResearchTop_LoadMainBG(ResearchTop *work) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, work->heapId);
    void *file = GFL_ArcToolReadHeapNew(handle, 4, work->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(BG_MAIN_BUTTONS, screen->rawData, 0, 0, 32, 24);
    GFL_BGSystemLoadScript(BG_MAIN_BUTTONS);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchTop_UnloadMainBG(ResearchTop *work) {
}

static void ResearchTop_InitMainText(ResearchTop *work) {
    GFL_BGSystemFillChar(RESEARCH_RADAR_BG_MAIN_TEXT, 0, 1, 0);
    GFL_BGSystemClearScript(RESEARCH_RADAR_BG_MAIN_TEXT);
}

static void ResearchTop_ExitMainText(ResearchTop *work) {
    GFL_BGSystemFreeFilledChar(RESEARCH_RADAR_BG_MAIN_TEXT, 1, 0);
}

static void ResearchTop_ClearBGFonts(ResearchTop *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        work->bgFonts[i] = NULL;
    }
}

static void ResearchTop_CreateBGFonts(ResearchTop *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        BGFontSetup setup;

        setup.window.bg = sTopBGFonts[i].window.bg;
        setup.window.x = sTopBGFonts[i].window.x;
        setup.window.y = sTopBGFonts[i].window.y;
        setup.window.width = sTopBGFonts[i].window.width;
        setup.window.height = sTopBGFonts[i].window.height;
        setup.window.textX = sTopBGFonts[i].window.textX;
        setup.window.textY = sTopBGFonts[i].window.textY;
        setup.window.palette = sTopBGFonts[i].window.palette;
        setup.window.letterColor = sTopBGFonts[i].window.letterColor;
        setup.window.shadowColor = sTopBGFonts[i].window.shadowColor;
        setup.window.backColor = sTopBGFonts[i].window.backColor;
        setup.centered = sTopBGFonts[i].centered;
        work->bgFonts[i] =
            BGFont_Create(&setup, work->font, work->messageData[sTopBGFonts[i].messageDataIndex], work->heapId);
        BGFont_PrintMessage(work->bgFonts[i], sTopBGFonts[i].stringId);
    }
}

static void ResearchTop_DeleteBGFonts(ResearchTop *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        BGFont_Delete(work->bgFonts[i]);
        work->bgFonts[i] = NULL;
    }
}

static void ResearchTop_ClearObjResource(ResearchTop *work) {
    int i;

    for (i = 0; i < OBJ_RESOURCE_COUNT; i++) {
        work->objResource[i] = 0;
    }
}

static void ResearchTop_LoadSubObjResource(ResearchTop *work) {
    HeapID heapId = work->heapId;
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, heapId);
    u32 chars = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
    u32 palette = CellActorSystem_LoadPltt(handle, 16, CELL_ACTOR_VRAM_SUB, 0, heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(handle, 14, 17, heapId);

    work->objResource[OBJ_RESOURCE_SUB_CHARS] = chars;
    work->objResource[OBJ_RESOURCE_SUB_PALETTE] = palette;
    work->objResource[OBJ_RESOURCE_SUB_CELL_ANIMS] = cellAnims;
    GFL_ArcToolFree(handle);
}

static void ResearchTop_FreeSubObjResource(ResearchTop *work) {
    CellActorSystem_FreeChars(work->objResource[OBJ_RESOURCE_SUB_CHARS]);
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_SUB_PALETTE]);
    CellActorSystem_FreeCellAnims(work->objResource[OBJ_RESOURCE_SUB_CELL_ANIMS]);
}

static void ResearchTop_LoadMainObjResource(ResearchTop *work) {
    HeapID heapId = work->heapId;
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, heapId);
    u32 chars = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    u32 palette = CellActorSystem_LoadPlttRange(handle, 16, CELL_ACTOR_VRAM_MAIN, 0xc0, 0, 4, heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(handle, 14, 17, heapId);

    work->objResource[OBJ_RESOURCE_MAIN_CHARS] = chars;
    work->objResource[OBJ_RESOURCE_MAIN_PALETTE] = palette;
    work->objResource[OBJ_RESOURCE_MAIN_CELL_ANIMS] = cellAnims;
    GFL_ArcToolFree(handle);
}

static void ResearchTop_FreeMainObjResource(ResearchTop *work) {
    CellActorSystem_FreeChars(work->objResource[OBJ_RESOURCE_MAIN_CHARS]);
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_MAIN_PALETTE]);
    CellActorSystem_FreeCellAnims(work->objResource[OBJ_RESOURCE_MAIN_CELL_ANIMS]);
}

static void ResearchTop_ClearUnits(ResearchTop *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        work->units[i] = NULL;
    }
}

static void ResearchTop_CreateUnits(ResearchTop *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        work->units[i] = CellActorUnit_Create(sTopUnitCounts[i], sTopUnitPriorities[i], work->heapId);
    }
}

static void ResearchTop_DeleteUnits(ResearchTop *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        CellActorUnit_Delete(work->units[i]);
    }
}

static void ResearchTop_ClearActors(ResearchTop *work) {
    work->actors[0] = NULL;
}

static void ResearchTop_CreateActors(ResearchTop *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        const ResearchActorSetup *entry = &sTopActors[i];
        CellActorSetup setup;
        CellActorUnit *unit;
        u32 chars;
        u32 palette;
        u32 cellAnims;

        setup.x = entry->x;
        setup.y = entry->y;
        setup.sequence = entry->sequence;
        setup.priority = entry->priority;
        setup.bgPriority = entry->bgPriority;
        unit = ResearchTop_GetUnit(work, entry->unit);
        chars = ResearchTop_GetObjResource(work, entry->chars);
        palette = ResearchTop_GetObjResource(work, entry->palette);
        cellAnims = ResearchTop_GetObjResource(work, entry->cellAnims);
        work->actors[i] = CellActor_Create(unit, chars, palette, cellAnims, &setup, entry->surface, work->heapId);
        CellActor_SetVisible(work->actors[i], FALSE);
    }
}

static void ResearchTop_DeleteActors(ResearchTop *work) {
    CellActor_Delete(work->actors[0]);
}

static void ResearchTop_ClearPaletteAnimes(ResearchTop *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        work->animes[i] = NULL;
    }
}

static void ResearchTop_CreatePaletteAnimes(ResearchTop *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        work->animes[i] = PaletteAnim_Create(work->heapId);
    }
}

static void ResearchTop_DeletePaletteAnimes(ResearchTop *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Delete(work->animes[i]);
    }
}

static void ResearchTop_SetupPaletteAnimes(ResearchTop *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Setup(work->animes[i], sTopPaletteAnimes[i].dst, sTopPaletteAnimes[i].src,
                          sTopPaletteAnimes[i].count);
    }
}

static void ResearchTop_RestorePalettes(ResearchTop *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Restore(work->animes[i]);
    }
}

static void ResearchTop_VBlank(void *data) {
    CellActorSystem_VBlank();
}

static void ResearchTop_SetVBlank(ResearchTop *work) {
    GFL_VBlankSetCallback(ResearchTop_VBlank, NULL);
}

static void ResearchTop_ResetVBlank(ResearchTop *work) {
    GFL_VBlankResetCallback();
}

static void ResearchTop_ShowCommIcon(ResearchTop *work) {
    GFL_NetSetIconScreen(TRUE, work->heapId);
}
