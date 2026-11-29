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
#define BG_MAIN_TEXT 3
#define BG_SUB_TITLE 6
#define BG_SUB_TEXT 7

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
    ANIME_MOVE,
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
    MsgData *msgData[MESSAGE_DATA_COUNT];
    Queue *queue;
    u32 seq;
    u32 sequenceState;
    u32 seqFrames;
    u32 waitFrames;
    int cursor;
    TouchRect buttonRects[BUTTON_RECT_COUNT];
    PaletteAnime *animes[ANIM_COUNT];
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

static void ResearchTop_SequenceSetup(ResearchTop *wk);
static void ResearchTop_SequenceTouch(ResearchTop *wk);
static void ResearchTop_SequenceCursor(ResearchTop *wk);
static void ResearchTop_SequenceWait(ResearchTop *wk);
static void ResearchTop_SequenceFadeOut(ResearchTop *wk);
static void ResearchTop_SequenceTeardown(ResearchTop *wk);
static void ResearchTop_PushSequence(ResearchTop *wk, u32 seq);
static void ResearchTop_EndSequence(ResearchTop *wk);
static void ResearchTop_UpdateSequence(ResearchTop *wk);
static void ResearchTop_SetSequence(ResearchTop *wk, u32 seq);
static u32 ResearchTop_GetSequenceState(ResearchTop *wk);
static void ResearchTop_NextSequenceState(ResearchTop *wk);
static u32 ResearchTop_GetStartSequence(ResearchTop *wk);
static void ResearchTop_SetTouchMode(ResearchTop *wk, BOOL touch);
static void ResearchTop_SetNext(ResearchTop *wk, u32 next);
static void ResearchTop_CheckNewResult(ResearchTop *wk);
static void ResearchTop_CursorUp(ResearchTop *wk);
static void ResearchTop_CursorDown(ResearchTop *wk);
static void ResearchTop_MoveCursorTo(ResearchTop *wk, int pos);
static void ResearchTop_HighlightButton(int button);
static void ResearchTop_UnhighlightButton(int button);
static void ResearchTop_DisableListButton(ResearchTop *wk);
static void ResearchTop_StartReturnAnim(ResearchTop *wk);
static void ResearchTop_ShowNewIcon(ResearchTop *wk);
static void ResearchTop_FadeIn(void);
static void ResearchTop_FadeOut(void);
static void ResearchTop_CountFrame(ResearchTop *wk);
static u32 ResearchTop_GetSequenceFrames(ResearchTop *wk);
static void ResearchTop_SetWait(ResearchTop *wk, u32 frames);
static u32 ResearchTop_GetWait(ResearchTop *wk);
static void ResearchTop_MoveCursor(ResearchTop *wk, int dir);
static void ResearchTop_SetCursor(ResearchTop *wk, int pos);
static BOOL ResearchTop_IsButtonEnabled(ResearchTop *wk, int button);
static u32 ResearchTop_GetObjResource(ResearchTop *wk, u32 index);
static CellActorUnit *ResearchTop_GetUnit(ResearchTop *wk, u32 index);
static CellActor *ResearchTop_GetActor(ResearchTop *wk, u32 index);
static void ResearchTop_StartPaletteAnim(ResearchTop *wk, u32 index);
static void ResearchTop_StopPaletteAnim(ResearchTop *wk, u32 index);
static void ResearchTop_UpdatePaletteAnimes(ResearchTop *wk);
static u8 ResearchTop_CountSurveys(ResearchTop *wk);
static ResearchCommon *ResearchTop_GetCommon(ResearchTop *wk);
static void ResearchTop_SetCommon(ResearchTop *wk, ResearchCommon *common);
static void ResearchTop_SetHeapID(ResearchTop *wk, HeapID heapId);
static BOOL ResearchTop_IsForceExit(ResearchTop *wk);
static ResearchTop *ResearchTop_Alloc(HeapID heapId);
static void ResearchTop_Free(ResearchTop *wk);
static void ResearchTop_InitWork(ResearchTop *wk);
static void ResearchTop_InitCursor(ResearchTop *wk);
static void ResearchTop_ClearFont(ResearchTop *wk);
static void ResearchTop_CreateFont(ResearchTop *wk);
static void ResearchTop_DeleteFont(ResearchTop *wk);
static void ResearchTop_ClearMessageData(ResearchTop *wk);
static void ResearchTop_LoadMessageData(ResearchTop *wk);
static void ResearchTop_FreeMessageData(ResearchTop *wk);
static void ResearchTop_InitButtonRects(ResearchTop *wk);
static void ResearchTop_ClearQueue(ResearchTop *wk);
static void ResearchTop_CreateQueue(ResearchTop *wk);
static void ResearchTop_DeleteQueue(ResearchTop *wk);
static void ResearchTop_InitBG(ResearchTop *wk);
static void ResearchTop_ExitBG(ResearchTop *wk);
static void ResearchTop_LoadSubBG(ResearchTop *wk);
static void ResearchTop_UnloadSubBG(ResearchTop *wk);
static void ResearchTop_InitSubText(ResearchTop *wk);
static void ResearchTop_ExitSubText(ResearchTop *wk);
static void ResearchTop_LoadMainBG(ResearchTop *wk);
static void ResearchTop_UnloadMainBG(ResearchTop *wk);
static void ResearchTop_InitMainText(ResearchTop *wk);
static void ResearchTop_ExitMainText(ResearchTop *wk);
static void ResearchTop_ClearBGFonts(ResearchTop *wk);
static void ResearchTop_CreateBGFonts(ResearchTop *wk);
static void ResearchTop_DeleteBGFonts(ResearchTop *wk);
static void ResearchTop_ClearObjResource(ResearchTop *wk);
static void ResearchTop_LoadSubObjResource(ResearchTop *wk);
static void ResearchTop_FreeSubObjResource(ResearchTop *wk);
static void ResearchTop_LoadMainObjResource(ResearchTop *wk);
static void ResearchTop_FreeMainObjResource(ResearchTop *wk);
static void ResearchTop_ClearUnits(ResearchTop *wk);
static void ResearchTop_CreateUnits(ResearchTop *wk);
static void ResearchTop_DeleteUnits(ResearchTop *wk);
static void ResearchTop_ClearActors(ResearchTop *wk);
static void ResearchTop_CreateActors(ResearchTop *wk);
static void ResearchTop_DeleteActors(ResearchTop *wk);
static void ResearchTop_ClearPaletteAnimes(ResearchTop *wk);
static void ResearchTop_CreatePaletteAnimes(ResearchTop *wk);
static void ResearchTop_DeletePaletteAnimes(ResearchTop *wk);
static void ResearchTop_SetupPaletteAnimes(ResearchTop *wk);
static void ResearchTop_RestorePalettes(ResearchTop *wk);
static void ResearchTop_VBlank(void *data);
static void ResearchTop_SetVBlank(ResearchTop *wk);
static void ResearchTop_ResetVBlank(ResearchTop *wk);
static void ResearchTop_ShowCommIcon(ResearchTop *wk);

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
    { { BG_SUB_TEXT, 0, 17, 32, 6, 0, 16, 15, 3, 4, 0 }, 0, 1, FALSE },
    { { BG_MAIN_TEXT, 2, 0, 28, 4, 0, 4, 14, 3, 4, 0 }, 0, 0, FALSE },
    { { BG_MAIN_TEXT, 3, 5, 26, 5, 0, 16, 14, 1, 2, 0 }, 0, 2, FALSE },
    { { BG_MAIN_TEXT, 3, 12, 26, 5, 0, 16, 14, 1, 2, 0 }, 0, 3, FALSE },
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
    ResearchTop *wk = ResearchTop_Alloc(heapId);

    ResearchTop_InitWork(wk);
    ResearchTop_SetHeapID(wk, heapId);
    ResearchTop_SetCommon(wk, common);
    return wk;
}

void ResearchTop_Delete(ResearchTop *wk) {
    ResearchTop_DeleteQueue(wk);
    ResearchTop_Free(wk);
}

void ResearchTop_Main(ResearchTop *wk) {
    switch (wk->seq) {
    case SEQUENCE_SETUP:
        ResearchTop_SequenceSetup(wk);
        break;
    case SEQUENCE_TOUCH:
        ResearchTop_SequenceTouch(wk);
        break;
    case SEQUENCE_CURSOR:
        ResearchTop_SequenceCursor(wk);
        break;
    case SEQUENCE_WAIT:
        ResearchTop_SequenceWait(wk);
        break;
    case SEQUENCE_FADE_OUT:
        ResearchTop_SequenceFadeOut(wk);
        break;
    case SEQUENCE_TEARDOWN:
        ResearchTop_SequenceTeardown(wk);
        break;
    case SEQUENCE_END:
        return;
    }

    if (!ResearchTop_IsEnd(wk)) {
        ResearchTop_CheckNewResult(wk);
        ResearchTop_UpdatePaletteAnimes(wk);
        ResearchCommon_UpdatePaletteAnim(wk->common);
        CellActorSystem_Draw();
    }
    ResearchTop_CountFrame(wk);
    ResearchTop_UpdateSequence(wk);
}

BOOL ResearchTop_IsEnd(ResearchTop *wk) {
    if (wk->isEnd) {
        return TRUE;
    }
    return FALSE;
}

u32 ResearchTop_GetNext(ResearchTop *wk) {
    return wk->next;
}

static void ResearchTop_SequenceSetup(ResearchTop *wk) {
    u32 startSequence;

    ResearchTop_CreateQueue(wk);
    ResearchTop_CreateFont(wk);
    ResearchTop_LoadMessageData(wk);
    ResearchTop_InitButtonRects(wk);
    ResearchTop_InitCursor(wk);
    ResearchTop_InitBG(wk);
    ResearchTop_LoadSubBG(wk);
    ResearchTop_InitSubText(wk);
    ResearchTop_LoadMainBG(wk);
    ResearchTop_InitMainText(wk);
    ResearchTop_CreateBGFonts(wk);
    ResearchTop_LoadSubObjResource(wk);
    ResearchTop_LoadMainObjResource(wk);
    ResearchTop_CreateUnits(wk);
    ResearchTop_CreateActors(wk);
    ResearchTop_CreatePaletteAnimes(wk);
    ResearchTop_SetupPaletteAnimes(wk);
    ResearchTop_ShowCommIcon(wk);
    ResearchTop_SetVBlank(wk);

    if (!ResearchTop_IsButtonEnabled(wk, BUTTON_LIST)) {
        ResearchTop_DisableListButton(wk);
    }

    startSequence = ResearchTop_GetStartSequence(wk);
    ResearchTop_PushSequence(wk, ResearchTop_GetStartSequence(wk));
    if (startSequence == SEQUENCE_CURSOR) {
        ResearchTop_HighlightButton(wk->cursor);
        ResearchTop_StartPaletteAnim(wk, ANIM_CURSOR);
    }

    ResearchTop_FadeIn();
    ResearchTop_EndSequence(wk);
}

static void ResearchTop_SequenceTouch(ResearchTop *wk) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 button = GFL_HIDGetTouchPressedRect(wk->buttonRects);
    s32 commonButton = GFL_HIDGetTouchPressedRect(ResearchCommon_GetTouchRects(wk->common));

    if (ResearchTop_IsForceExit(wk) || commonButton == RESEARCH_COMMON_BUTTON_RETURN) {
        ResearchTop_SetTouchMode(wk, TRUE);
        ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_EXIT);
        ResearchTop_StartReturnAnim(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(wk);
        ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
        ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
    } else if (keys & PAD_BUTTON_B) {
        ResearchTop_SetTouchMode(wk, FALSE);
        ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_EXIT);
        ResearchTop_StartReturnAnim(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(wk);
        ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
        ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
    } else if ((keys & PAD_KEY_UP) || (keys & PAD_KEY_DOWN) || (keys & PAD_KEY_LEFT) || (keys & PAD_KEY_RIGHT) ||
               (keys & PAD_BUTTON_A)) {
        ResearchTop_HighlightButton(wk->cursor);
        ResearchTop_StartPaletteAnim(wk, ANIM_CURSOR);
        ResearchTop_EndSequence(wk);
        ResearchTop_PushSequence(wk, SEQUENCE_CURSOR);
    } else if (button == BUTTON_LIST) {
        if (ResearchTop_IsButtonEnabled(wk, BUTTON_LIST)) {
            ResearchTop_SetTouchMode(wk, TRUE);
            ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_LIST);
            ResearchTop_MoveCursorTo(wk, BUTTON_LIST);
            ResearchTop_HighlightButton(wk->cursor);
            ResearchTop_StopPaletteAnim(wk, ANIM_CURSOR);
            ResearchTop_StartPaletteAnim(wk, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
            ResearchTop_EndSequence(wk);
            ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
            ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
            ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    } else if (button == BUTTON_GRAPH) {
        if (ResearchTop_IsButtonEnabled(wk, BUTTON_GRAPH)) {
            ResearchTop_SetTouchMode(wk, TRUE);
            ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_GRAPH);
            ResearchTop_MoveCursorTo(wk, BUTTON_GRAPH);
            ResearchTop_HighlightButton(wk->cursor);
            ResearchTop_StopPaletteAnim(wk, ANIM_CURSOR);
            ResearchTop_StartPaletteAnim(wk, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
            ResearchTop_EndSequence(wk);
            ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
            ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
            ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    }
}

static void ResearchTop_SequenceCursor(ResearchTop *wk) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 button = GFL_HIDGetTouchPressedRect(wk->buttonRects);
    s32 commonButton = GFL_HIDGetTouchPressedRect(ResearchCommon_GetTouchRects(wk->common));

    if (ResearchTop_IsForceExit(wk) || commonButton == RESEARCH_COMMON_BUTTON_RETURN) {
        ResearchTop_SetTouchMode(wk, TRUE);
        ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_EXIT);
        ResearchTop_StartReturnAnim(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(wk);
        ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
        ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
        return;
    }

    if (keys & PAD_KEY_UP) {
        ResearchTop_CursorUp(wk);
    }
    if (keys & PAD_KEY_DOWN) {
        ResearchTop_CursorDown(wk);
    }

    if (keys & PAD_BUTTON_A) {
        ResearchTop_SetTouchMode(wk, FALSE);
        ResearchTop_StopPaletteAnim(wk, ANIM_CURSOR);
        ResearchTop_StartPaletteAnim(wk, ANIM_DECIDE);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(wk);
        ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
        ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
        switch (wk->cursor) {
        case BUTTON_LIST:
            ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_LIST);
            break;
        case BUTTON_GRAPH:
            ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_GRAPH);
            break;
        default:
            ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_EXIT);
            break;
        }
    } else if (button == BUTTON_LIST) {
        if (ResearchTop_IsButtonEnabled(wk, BUTTON_LIST)) {
            ResearchTop_SetTouchMode(wk, TRUE);
            ResearchTop_MoveCursorTo(wk, BUTTON_LIST);
            ResearchTop_StopPaletteAnim(wk, ANIM_CURSOR);
            ResearchTop_StartPaletteAnim(wk, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_LIST);
            ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
            ResearchTop_EndSequence(wk);
            ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
            ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
            ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    } else if (button == BUTTON_GRAPH) {
        if (ResearchTop_IsButtonEnabled(wk, BUTTON_GRAPH)) {
            ResearchTop_SetTouchMode(wk, TRUE);
            ResearchTop_MoveCursorTo(wk, BUTTON_GRAPH);
            ResearchTop_StopPaletteAnim(wk, ANIM_CURSOR);
            ResearchTop_StartPaletteAnim(wk, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_GRAPH);
            ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
            ResearchTop_EndSequence(wk);
            ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
            ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
            ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    } else if (keys & PAD_BUTTON_B) {
        ResearchTop_StartReturnAnim(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchTop_SetNext(wk, RESEARCH_TOP_NEXT_EXIT);
        ResearchTop_SetWait(wk, DECIDE_WAIT_FRAMES);
        ResearchTop_EndSequence(wk);
        ResearchTop_PushSequence(wk, SEQUENCE_WAIT);
        ResearchTop_PushSequence(wk, SEQUENCE_FADE_OUT);
        ResearchTop_PushSequence(wk, SEQUENCE_TEARDOWN);
    }
}

static void ResearchTop_SequenceWait(ResearchTop *wk) {
    if (ResearchTop_GetWait(wk) < ResearchTop_GetSequenceFrames(wk)) {
        ResearchTop_EndSequence(wk);
    }
}

enum {
    FADE_OUT_STEP_START = 0,
    FADE_OUT_STEP_WAIT,
};

static void ResearchTop_SequenceFadeOut(ResearchTop *wk) {
    switch (ResearchTop_GetSequenceState(wk)) {
    case FADE_OUT_STEP_START:
        ResearchTop_FadeOut();
        ResearchTop_NextSequenceState(wk);
        break;
    case FADE_OUT_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            ResearchTop_EndSequence(wk);
        }
        break;
    }
}

static void ResearchTop_SequenceTeardown(ResearchTop *wk) {
    ResearchTop_ResetVBlank(wk);
    ResearchCommon_StopPaletteAnim(wk->common);
    ResearchCommon_RestorePalette(wk->common);
    ResearchTop_RestorePalettes(wk);
    ResearchTop_DeletePaletteAnimes(wk);
    ResearchTop_DeleteActors(wk);
    ResearchTop_DeleteUnits(wk);
    ResearchTop_FreeSubObjResource(wk);
    ResearchTop_FreeMainObjResource(wk);
    ResearchTop_DeleteBGFonts(wk);
    ResearchTop_ExitMainText(wk);
    ResearchTop_UnloadMainBG(wk);
    ResearchTop_ExitSubText(wk);
    ResearchTop_UnloadSubBG(wk);
    ResearchTop_ExitBG(wk);
    ResearchTop_FreeMessageData(wk);
    ResearchTop_DeleteFont(wk);
    wk->isEnd = TRUE;
    ResearchTop_PushSequence(wk, SEQUENCE_END);
    ResearchTop_EndSequence(wk);
}

static void ResearchTop_PushSequence(ResearchTop *wk, u32 seq) {
    Queue_Push(wk->queue, seq);
}

static void ResearchTop_EndSequence(ResearchTop *wk) {
    wk->sequenceDone = TRUE;
}

static void ResearchTop_UpdateSequence(ResearchTop *wk) {
    if (wk->sequenceDone && !Queue_IsEmpty(wk->queue)) {
        ResearchTop_SetSequence(wk, Queue_Pop(wk->queue));
    }
}

static void ResearchTop_SetSequence(ResearchTop *wk, u32 seq) {
    wk->seq = seq;
    wk->sequenceState = 0;
    wk->seqFrames = 0;
    wk->sequenceDone = FALSE;
}

static u32 ResearchTop_GetSequenceState(ResearchTop *wk) {
    return wk->sequenceState;
}

static void ResearchTop_NextSequenceState(ResearchTop *wk) {
    wk->sequenceState++;
}

// The sequence the screen starts with: the cursor's, when the screen was entered from another screen without touch
static u32 ResearchTop_GetStartSequence(ResearchTop *wk) {
    ResearchCommon *common = wk->common;
    u32 previousSequence = ResearchCommon_GetPreviousSequence(common);
    BOOL touch = ResearchCommon_GetTouchMode(common);

    if (previousSequence != RESEARCH_SEQUENCE_INIT && !touch) {
        return SEQUENCE_CURSOR;
    }
    return SEQUENCE_TOUCH;
}

static void ResearchTop_SetTouchMode(ResearchTop *wk, BOOL touch) {
    ResearchCommon_SetTouchMode(wk->common, touch);
}

static void ResearchTop_SetNext(ResearchTop *wk, u32 next) {
    wk->next = next;
}

static void ResearchTop_CheckNewResult(ResearchTop *wk) {
    if (!wk->newIconShown && GameBeaconSystem_PopSurveyUpdated() == TRUE) {
        wk->newIconShown = TRUE;
        ResearchTop_ShowNewIcon(wk);
    }
}

static void ResearchTop_CursorUp(ResearchTop *wk) {
    ResearchTop_UnhighlightButton(wk->cursor);
    ResearchTop_MoveCursor(wk, -1);
    ResearchTop_HighlightButton(wk->cursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchTop_StartPaletteAnim(wk, ANIME_MOVE);
}

static void ResearchTop_CursorDown(ResearchTop *wk) {
    ResearchTop_UnhighlightButton(wk->cursor);
    ResearchTop_MoveCursor(wk, 1);
    ResearchTop_HighlightButton(wk->cursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchTop_StartPaletteAnim(wk, ANIME_MOVE);
}

static void ResearchTop_MoveCursorTo(ResearchTop *wk, int pos) {
    ResearchTop_UnhighlightButton(wk->cursor);
    ResearchTop_SetCursor(wk, pos);
    ResearchTop_HighlightButton(wk->cursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchTop_StartPaletteAnim(wk, ANIME_MOVE);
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

static void ResearchTop_DisableListButton(ResearchTop *wk) {
    BGFont_SetPalette(wk->bgFonts[2], 15);
    ResearchTop_StartPaletteAnim(wk, ANIM_DISABLED_1);
    ResearchTop_StartPaletteAnim(wk, ANIM_DISABLED_2);
}

static void ResearchTop_StartReturnAnim(ResearchTop *wk) {
    ResearchCommon_StartPaletteAnim(wk->common, 0);
}

static void ResearchTop_ShowNewIcon(ResearchTop *wk) {
    CellActor *actor = ResearchTop_GetActor(wk, 0);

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

static void ResearchTop_CountFrame(ResearchTop *wk) {
    wk->seqFrames++;
}

static u32 ResearchTop_GetSequenceFrames(ResearchTop *wk) {
    return wk->seqFrames;
}

static void ResearchTop_SetWait(ResearchTop *wk, u32 frames) {
    wk->waitFrames = frames;
}

static u32 ResearchTop_GetWait(ResearchTop *wk) {
    return wk->waitFrames;
}

static void ResearchTop_MoveCursor(ResearchTop *wk, int dir) {
    int pos = wk->cursor;

    do {
        pos = (pos + dir + BUTTON_COUNT) % BUTTON_COUNT;
    } while (!ResearchTop_IsButtonEnabled(wk, pos));
    wk->cursor = pos;
}

static void ResearchTop_SetCursor(ResearchTop *wk, int pos) {
    wk->cursor = pos;
}

static BOOL ResearchTop_IsButtonEnabled(ResearchTop *wk, int button) {
    if (button == BUTTON_LIST) {
        if (ResearchTop_CountSurveys(wk) > 1) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

static u32 ResearchTop_GetObjResource(ResearchTop *wk, u32 index) {
    return wk->objResource[index];
}

static CellActorUnit *ResearchTop_GetUnit(ResearchTop *wk, u32 index) {
    return wk->units[index];
}

static CellActor *ResearchTop_GetActor(ResearchTop *wk, u32 index) {
    return wk->actors[index];
}

static void ResearchTop_StartPaletteAnim(ResearchTop *wk, u32 index) {
    PaletteAnim_Start(wk->animes[index], sTopPaletteAnimes[index].mode, sTopPaletteAnimes[index].color);
}

static void ResearchTop_StopPaletteAnim(ResearchTop *wk, u32 index) {
    PaletteAnim_Stop(wk->animes[index]);
}

static void ResearchTop_UpdatePaletteAnimes(ResearchTop *wk) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Update(wk->animes[i]);
    }
}

static u8 ResearchTop_CountSurveys(ResearchTop *wk) {
    EventWork *eventWork = GameData_GetEventWork(ResearchCommon_GetGameData(wk->common));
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

static ResearchCommon *ResearchTop_GetCommon(ResearchTop *wk) {
    return wk->common;
}

static void ResearchTop_SetCommon(ResearchTop *wk, ResearchCommon *common) {
    wk->common = common;
}

static void ResearchTop_SetHeapID(ResearchTop *wk, HeapID heapId) {
    wk->heapId = heapId;
}

static BOOL ResearchTop_IsForceExit(ResearchTop *wk) {
    return ResearchCommon_IsForceExit(ResearchTop_GetCommon(wk));
}

static ResearchTop *ResearchTop_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(ResearchTop), FALSE, "research_top.c", 1486);
}

static void ResearchTop_Free(ResearchTop *wk) {
    GFL_HeapFree(wk);
}

static void ResearchTop_InitWork(ResearchTop *wk) {
    wk->sequenceDone = FALSE;
    wk->newIconShown = FALSE;
    wk->isEnd = FALSE;
    wk->seq = SEQUENCE_SETUP;
    wk->seqFrames = 0;
    wk->waitFrames = 0;
    wk->cursor = BUTTON_LIST;
    wk->next = RESEARCH_TOP_NEXT_EXIT;
    wk->sequenceState = 0;
    ResearchTop_ClearObjResource(wk);
    ResearchTop_ClearQueue(wk);
    ResearchTop_ClearMessageData(wk);
    ResearchTop_ClearFont(wk);
    ResearchTop_ClearBGFonts(wk);
    ResearchTop_ClearUnits(wk);
    ResearchTop_ClearActors(wk);
    ResearchTop_ClearPaletteAnimes(wk);
}

// Puts the cursor on the button of the screen it came back from, when that wasn't by touch
static void ResearchTop_InitCursor(ResearchTop *wk) {
    ResearchCommon *common = wk->common;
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
        ResearchTop_SetCursor(wk, pos);
        return;
    }

    if (ResearchTop_IsButtonEnabled(wk, BUTTON_LIST)) {
        ResearchTop_SetCursor(wk, BUTTON_LIST);
    } else {
        ResearchTop_SetCursor(wk, BUTTON_GRAPH);
    }
}

static void ResearchTop_ClearFont(ResearchTop *wk) {
    wk->font = NULL;
}

static void ResearchTop_CreateFont(ResearchTop *wk) {
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
}

static void ResearchTop_DeleteFont(ResearchTop *wk) {
    GFL_FontFree(wk->font);
}

static void ResearchTop_ClearMessageData(ResearchTop *wk) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        wk->msgData[i] = NULL;
    }
}

static void ResearchTop_LoadMessageData(ResearchTop *wk) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        wk->msgData[i] = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, sTopMessageFiles[i], wk->heapId);
    }
}

static void ResearchTop_FreeMessageData(ResearchTop *wk) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        GFL_MessageDataFree(wk->msgData[i]);
    }
}

static void ResearchTop_InitButtonRects(ResearchTop *wk) {
    int i;

    for (i = 0; i < BUTTON_RECT_COUNT; i++) {
        wk->buttonRects[i].left = sTopButtonRects[i].left;
        wk->buttonRects[i].right = sTopButtonRects[i].right;
        wk->buttonRects[i].top = sTopButtonRects[i].top;
        wk->buttonRects[i].bottom = sTopButtonRects[i].bottom;
    }
}

static void ResearchTop_ClearQueue(ResearchTop *wk) {
    wk->queue = NULL;
}

static void ResearchTop_CreateQueue(ResearchTop *wk) {
    wk->queue = Queue_Create(10, wk->heapId);
}

static void ResearchTop_DeleteQueue(ResearchTop *wk) {
    Queue_Delete(wk->queue);
}

static void ResearchTop_InitBG(ResearchTop *wk) {
    GFL_BGSystemSetLCDConfig(&sTopLCDConfig);
    GFL_BGSystemCreateBG(BG_SUB_TITLE, &sTopBGSubTitle, BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_SUB_TEXT, &sTopBGSubText, BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_MAIN_BUTTONS, &sTopBGMainButtons, BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_MAIN_TEXT, &sTopBGMainText, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_SUB_BACK, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_SUB_PATTERN, TRUE);
    GFL_BGSystemSetBGEnabled(BG_SUB_TITLE, TRUE);
    GFL_BGSystemSetBGEnabled(BG_SUB_TEXT, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_MAIN_FRAME, TRUE);
    GFL_BGSystemSetBGEnabled(BG_MAIN_BUTTONS, TRUE);
    GFL_BGSystemSetBGEnabled(BG_MAIN_TEXT, TRUE);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 7, 15);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG1, 16, 5);
    BmpWindow_InitAllocator(wk->heapId);
}

static void ResearchTop_ExitBG(ResearchTop *wk) {
    BmpWindow_FreeAllocator();
    GFL_BGSystemReleaseBG(BG_MAIN_TEXT);
    GFL_BGSystemReleaseBG(BG_MAIN_BUTTONS);
    GFL_BGSystemReleaseBG(BG_SUB_TEXT);
    GFL_BGSystemReleaseBG(BG_SUB_TITLE);
}

static void ResearchTop_LoadSubBG(ResearchTop *wk) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, wk->heapId);
    void *file = GFL_ArcToolReadHeapNew(handle, 13, wk->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(BG_SUB_TITLE, screen->rawData, 0, 0, 32, 24);
    GFL_BGSystemLoadScript(BG_SUB_TITLE);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchTop_UnloadSubBG(ResearchTop *wk) {
}

static void ResearchTop_InitSubText(ResearchTop *wk) {
    GFL_BGSystemFillChar(BG_SUB_TEXT, 0, 1, 0);
    GFL_BGSystemClearScript(BG_SUB_TEXT);
}

static void ResearchTop_ExitSubText(ResearchTop *wk) {
    GFL_BGSystemFreeFilledChar(BG_SUB_TEXT, 1, 0);
}

static void ResearchTop_LoadMainBG(ResearchTop *wk) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, wk->heapId);
    void *file = GFL_ArcToolReadHeapNew(handle, 4, wk->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(BG_MAIN_BUTTONS, screen->rawData, 0, 0, 32, 24);
    GFL_BGSystemLoadScript(BG_MAIN_BUTTONS);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchTop_UnloadMainBG(ResearchTop *wk) {
}

static void ResearchTop_InitMainText(ResearchTop *wk) {
    GFL_BGSystemFillChar(BG_MAIN_TEXT, 0, 1, 0);
    GFL_BGSystemClearScript(BG_MAIN_TEXT);
}

static void ResearchTop_ExitMainText(ResearchTop *wk) {
    GFL_BGSystemFreeFilledChar(BG_MAIN_TEXT, 1, 0);
}

static void ResearchTop_ClearBGFonts(ResearchTop *wk) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        wk->bgFonts[i] = NULL;
    }
}

static void ResearchTop_CreateBGFonts(ResearchTop *wk) {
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
        wk->bgFonts[i] = BGFont_Create(&setup, wk->font, wk->msgData[sTopBGFonts[i].messageDataIndex], wk->heapId);
        BGFont_PrintMessage(wk->bgFonts[i], sTopBGFonts[i].stringId);
    }
}

static void ResearchTop_DeleteBGFonts(ResearchTop *wk) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        BGFont_Delete(wk->bgFonts[i]);
        wk->bgFonts[i] = NULL;
    }
}

static void ResearchTop_ClearObjResource(ResearchTop *wk) {
    int i;

    for (i = 0; i < OBJ_RESOURCE_COUNT; i++) {
        wk->objResource[i] = 0;
    }
}

static void ResearchTop_LoadSubObjResource(ResearchTop *wk) {
    HeapID heapId = wk->heapId;
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, heapId);
    u32 chars = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
    u32 palette = CellActorSystem_LoadPltt(handle, 16, CELL_ACTOR_VRAM_SUB, 0, heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(handle, 14, 17, heapId);

    wk->objResource[OBJ_RESOURCE_SUB_CHARS] = chars;
    wk->objResource[OBJ_RESOURCE_SUB_PALETTE] = palette;
    wk->objResource[OBJ_RESOURCE_SUB_CELL_ANIMS] = cellAnims;
    GFL_ArcToolFree(handle);
}

static void ResearchTop_FreeSubObjResource(ResearchTop *wk) {
    CellActorSystem_FreeChars(wk->objResource[OBJ_RESOURCE_SUB_CHARS]);
    CellActorSystem_FreePltt(wk->objResource[OBJ_RESOURCE_SUB_PALETTE]);
    CellActorSystem_FreeCellAnims(wk->objResource[OBJ_RESOURCE_SUB_CELL_ANIMS]);
}

static void ResearchTop_LoadMainObjResource(ResearchTop *wk) {
    HeapID heapId = wk->heapId;
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, heapId);
    u32 chars = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    u32 palette = CellActorSystem_LoadPlttRange(handle, 16, CELL_ACTOR_VRAM_MAIN, 0xc0, 0, 4, heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(handle, 14, 17, heapId);

    wk->objResource[OBJ_RESOURCE_MAIN_CHARS] = chars;
    wk->objResource[OBJ_RESOURCE_MAIN_PALETTE] = palette;
    wk->objResource[OBJ_RESOURCE_MAIN_CELL_ANIMS] = cellAnims;
    GFL_ArcToolFree(handle);
}

static void ResearchTop_FreeMainObjResource(ResearchTop *wk) {
    CellActorSystem_FreeChars(wk->objResource[OBJ_RESOURCE_MAIN_CHARS]);
    CellActorSystem_FreePltt(wk->objResource[OBJ_RESOURCE_MAIN_PALETTE]);
    CellActorSystem_FreeCellAnims(wk->objResource[OBJ_RESOURCE_MAIN_CELL_ANIMS]);
}

static void ResearchTop_ClearUnits(ResearchTop *wk) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        wk->units[i] = NULL;
    }
}

static void ResearchTop_CreateUnits(ResearchTop *wk) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        wk->units[i] = CellActorUnit_Create(sTopUnitCounts[i], sTopUnitPriorities[i], wk->heapId);
    }
}

static void ResearchTop_DeleteUnits(ResearchTop *wk) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        CellActorUnit_Delete(wk->units[i]);
    }
}

static void ResearchTop_ClearActors(ResearchTop *wk) {
    wk->actors[0] = NULL;
}

static void ResearchTop_CreateActors(ResearchTop *wk) {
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
        unit = ResearchTop_GetUnit(wk, entry->unit);
        chars = ResearchTop_GetObjResource(wk, entry->chars);
        palette = ResearchTop_GetObjResource(wk, entry->palette);
        cellAnims = ResearchTop_GetObjResource(wk, entry->cellAnims);
        wk->actors[i] = CellActor_Create(unit, chars, palette, cellAnims, &setup, entry->surface, wk->heapId);
        CellActor_SetVisible(wk->actors[i], FALSE);
    }
}

static void ResearchTop_DeleteActors(ResearchTop *wk) {
    CellActor_Delete(wk->actors[0]);
}

static void ResearchTop_ClearPaletteAnimes(ResearchTop *wk) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        wk->animes[i] = NULL;
    }
}

static void ResearchTop_CreatePaletteAnimes(ResearchTop *wk) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        wk->animes[i] = PaletteAnim_Create(wk->heapId);
    }
}

static void ResearchTop_DeletePaletteAnimes(ResearchTop *wk) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Delete(wk->animes[i]);
    }
}

static void ResearchTop_SetupPaletteAnimes(ResearchTop *wk) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Setup(wk->animes[i], sTopPaletteAnimes[i].dst, sTopPaletteAnimes[i].src,
                          sTopPaletteAnimes[i].count);
    }
}

static void ResearchTop_RestorePalettes(ResearchTop *wk) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Restore(wk->animes[i]);
    }
}

static void ResearchTop_VBlank(void *data) {
    CellActorSystem_VBlank();
}

static void ResearchTop_SetVBlank(ResearchTop *wk) {
    GFL_VBlankSetCallback(ResearchTop_VBlank, NULL);
}

static void ResearchTop_ResetVBlank(ResearchTop *wk) {
    GFL_VBlankResetCallback();
}

static void ResearchTop_ShowCommIcon(ResearchTop *wk) {
    GFL_NetSetIconScreen(TRUE, wk->heapId);
}
