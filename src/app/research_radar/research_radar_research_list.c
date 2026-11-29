// The ROM names this file research_list.c.
#include "types.h"
#include "app/research_radar/research_radar_bg_font.h"
#include "app/research_radar/research_radar_palette_anim.h"
#include "app/research_radar/research_radar_queue.h"
#include "app/research_radar/research_radar_research_common.h"
#include "app/research_radar/research_radar_research_list.h"
#include "app/research_radar/research_radar_research_list_recovery.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "field/event/event_survey.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/game/game_event_work.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"

// The Research Radar's list of surveys, one for each that is unlocked, which scrolls by dragging its bar or with the
// cursor. Choosing a survey other than the one being run asks whether to run it instead, and running it makes it the
// survey of the save. The survey being run is drawn a tile to the left of the others, with an icon

// The sequences of the screen, which run one after another from a queue
enum {
    SEQUENCE_SETUP,
    SEQUENCE_TOUCH,
    SEQUENCE_CURSOR,
    // Moves the cursor to the next survey, scrolling the list to it
    SEQUENCE_CURSOR_SCROLL,
    // Scrolls the list while its bar is held, and on after it is released
    SEQUENCE_DRAG,
    SEQUENCE_RETURN_TOUCH,
    SEQUENCE_RETURN_CURSOR,
    // Scrolls the chosen survey to the middle and asks whether to run it
    SEQUENCE_CONFIRM_OPEN_TOUCH,
    SEQUENCE_CONFIRM_TOUCH,
    SEQUENCE_CONFIRM_OPEN_CURSOR,
    SEQUENCE_CONFIRM_CURSOR,
    SEQUENCE_CONFIRM_CANCEL,
    // Runs the chosen survey
    SEQUENCE_DECIDE,
    SEQUENCE_TEARDOWN,
    SEQUENCE_END,
};

// The BGs: the main engine's frame on BG 0, the list on BG 2 and its text on BG 3, and the sub engine's title on BG 6
// and its text on BG 7, in front of the proc's BGs
#define BG_MAIN_FRAME 0
#define BG_MAIN_LIST 2

// The objects' resources: the main engine's, the palette of the buttons, which comes from the graphics the apps
// share, and the sub engine's
enum {
    OBJ_RESOURCE_MAIN_CHARS,
    OBJ_RESOURCE_MAIN_PALETTE,
    OBJ_RESOURCE_MAIN_CELL_ANIMS,
    OBJ_RESOURCE_BUTTON_PALETTE,
    OBJ_RESOURCE_SUB_CHARS,
    OBJ_RESOURCE_SUB_PALETTE,
    OBJ_RESOURCE_SUB_CELL_ANIMS,
    OBJ_RESOURCE_COUNT,
};

// The units of the actors, and the one of the bitmaps' actors
#define UNIT_COUNT 3
#define UNIT_BMP_OAM 2

// The actors: the scroll bar's knob, an animation at the middle of the screen, and the icon of the survey being run
enum {
    ACTOR_SCROLL_BAR,
    ACTOR_CENTER,
    ACTOR_CURRENT,
    ACTOR_COUNT,
};

// The bitmaps shown as actors: the question whether to run a survey, its answers, and the message that it runs
enum {
    BMP_QUESTION,
    BMP_YES,
    BMP_NUMBER,
    BMP_DECIDED,
    BMP_COUNT,
};

// The buttons of the question, in the order of its cursor
enum {
    BUTTON_YES,
    BUTTON_NUMBER,
    BUTTON_COUNT,
};

// The palette animations: the list's cursor, a cursor move and a survey chosen, and the same for the question's
// buttons
enum {
    ANIM_CURSOR,
    ANIM_MOVE,
    ANIM_DECIDE,
    ANIM_BUTTON_CURSOR,
    ANIM_BUTTON_MOVE,
    ANIM_BUTTON_DECIDE,
    ANIM_COUNT,
};

// The texts of the sub screen: its title and help, and the chosen survey's name, description and three questions
enum {
    BG_FONT_TITLE,
    BG_FONT_HELP,
    BG_FONT_NAME,
    BG_FONT_DESCRIPTION,
    BG_FONT_QUESTION_1,
    BG_FONT_QUESTION_2,
    BG_FONT_QUESTION_3,
    BG_FONT_COUNT,
};

#define MESSAGE_DATA_COUNT 2
#define SURVEY_COUNT 10
#define QUESTION_COUNT 3
#define BUTTON_RECT_COUNT 3
#define LIST_RECT_COUNT 11
#define SCROLL_RECT_COUNT 2

// The value of a survey index when there is none
#define SURVEY_NONE 0xff

// The list's layout: each survey is 24 pixels high, 3 rows of tiles, and the list shows from y 24 to 168
#define ITEM_HEIGHT 24
#define ITEM_ROWS 3
#define VIEW_TOP 24
#define VIEW_BOTTOM 168
// The BG scroll that shows the end of the list of all the surveys, which the saved scroll is kept within
#define MAX_BG_SCROLL (SURVEY_COUNT * ITEM_HEIGHT - VIEW_BOTTOM)

// The scroll bar's knob moves between these y
#define BAR_TOP 32
#define BAR_BOTTOM 160

// The fastest the list goes on scrolling after its bar is released
#define DRAG_SPEED_MAX 9

// The frames a direction is held before the cursor repeats
#define KEY_REPEAT_FRAMES 10

// The frames after a survey is run before the screen fades out
#define DECIDE_WAIT_FRAMES 60

// The first survey is always there, and each of these event flags unlocks one more
#define FIRST_SURVEY_FLAG 0xbf
#define LAST_SURVEY_FLAG 0xc7

// A text color of the text renderer, from each color's index

struct ResearchList {
    ResearchCommon *common;
    ResearchListRecovery *recovery;
    HeapID heapId;
    Font *font;
    MessageData *messageData[MESSAGE_DATA_COUNT];
    Queue *queue;
    u32 seq;
    u32 sequenceState;
    u32 seqFrames;
    u32 waitFrames;
    // The cursor of the question whether to run a survey
    int buttonCursor;
    u8 surveyCount;
    // The survey chosen, and the one being run once the screen ends
    u8 selected;
    u8 cursor;
    // Where the cursor goes when it scrolls the list
    u8 cursorTarget;
    // The y in the list that the view follows, and its last value
    int scrollY;
    int previousScrollY;
    // A scroll in progress, from scrollFrom to scrollTo over scrollFrames frames
    int scrollFrom;
    int scrollTo;
    int scrollFrames;
    int scrollFrame;
    // The speed the list goes on scrolling at after its bar is released, and how it slows down
    int dragSpeed;
    int dragAccel;
    u32 keyRepeatFrames;
    TouchRect buttonRects[BUTTON_RECT_COUNT];
    TouchRect listRects[LIST_RECT_COUNT];
    TouchRect scrollRects[SCROLL_RECT_COUNT];
    PaletteFade *paletteFade;
    PaletteAnim *animes[ANIM_COUNT];
    BGFont *itemFonts[SURVEY_COUNT];
    BGFont *bgFonts[BG_FONT_COUNT];
    u32 objResource[OBJ_RESOURCE_COUNT];
    CellActorUnit *units[UNIT_COUNT];
    CellActor *actors[ACTOR_COUNT];
    BmpOamSystem *bmpOamSystem;
    BmpOamActor *bmpOamActors[BMP_COUNT];
    GFLBitmap *bitmaps[BMP_COUNT];
    TCBManager *tcbManager;
    TCB *vblankTask;
    BOOL sequenceDone;
    // Whether the rest of the screen is darkened, behind the question
    BOOL darkened;
    BOOL cursorShown;
    BOOL isEnd;
    u32 next;
};

typedef struct {
    BGFontWindow window;
    u32 messageDataIndex;
    u32 stringId;
    BOOL centered;
} BGFontEntry;

// A bitmap shown as an actor, with the text drawn into it, over a picture loaded from an archive when hasBase is set
typedef struct {
    u32 width;
    u32 height;
    u32 tileSize;
    u32 messageDataIndex;
    u32 stringId;
    u32 textX;
    u32 textY;
    u8 letterColor;
    u8 shadowColor;
    u8 backColor;
    u32 arcId;
    u32 fileId;
    BOOL hasBase;
} BitmapEntry;

// The actor of a bitmap: where it is, and its palette resource and offset
typedef struct {
    s16 x;
    s16 y;
    u32 palette;
    u32 paletteOffset;
    u8 priority;
    u8 bgPriority;
    u16 surface;
    u32 vramType;
} BmpOamEntry;

static void ResearchList_SequenceSetup(ResearchList *work);
static void ResearchList_SequenceTouch(ResearchList *work);
static void ResearchList_SequenceCursor(ResearchList *work);
static void ResearchList_SequenceCursorScroll(ResearchList *work);
static void ResearchList_SequenceDrag(ResearchList *work);
static void ResearchList_SequenceConfirmTouch(ResearchList *work);
static void ResearchList_SequenceConfirmCursor(ResearchList *work);
static void ResearchList_SequenceConfirmOpenTouch(ResearchList *work);
static void ResearchList_SequenceConfirmOpenCursor(ResearchList *work);
static void ResearchList_SequenceDecide(ResearchList *work);
static void ResearchList_SequenceReturnCursor(ResearchList *work);
static void ResearchList_SequenceReturnTouch(ResearchList *work);
static void ResearchList_SequenceConfirmCancel(ResearchList *work);
static void ResearchList_SequenceTeardown(ResearchList *work);
static void ResearchList_CountFrame(ResearchList *work);
static void ResearchList_PushSequence(ResearchList *work, u32 seq);
static void ResearchList_EndSequence(ResearchList *work);
static BOOL ResearchList_GetTouchMode(ResearchList *work);
static void ResearchList_SetTouchMode(ResearchList *work, BOOL touch);
static void ResearchList_SetNext(ResearchList *work, u32 next);
static u32 ResearchList_GetWait(ResearchList *work);
static void ResearchList_UpdateSequence(ResearchList *work);
static u32 ResearchList_GetSequence(ResearchList *work);
static void ResearchList_SetSequence(ResearchList *work, u32 seq);
static u32 ResearchList_GetSequenceState(ResearchList *work);
static void ResearchList_NextSequenceState(ResearchList *work);
static void ResearchList_ResetSequenceState(ResearchList *work);
static void ResearchList_ButtonCursorUp(ResearchList *work);
static void ResearchList_ButtonCursorDown(ResearchList *work);
static void ResearchList_MoveButtonCursorTo(ResearchList *work, int pos);
static void ResearchList_FollowScroll(ResearchList *work);
static void ResearchList_MoveCursorTo(ResearchList *work, u8 pos);
static void ResearchList_StartReturnAnim(ResearchList *work);
static void ResearchList_StartCursorScroll(ResearchList *work);
static void ResearchList_StartScrollBack(ResearchList *work);
static void ResearchList_StartScrollToCursor(ResearchList *work);
static u8 ResearchList_GetCurrentSurvey(ResearchList *work);
static void ResearchList_SetCurrentSurvey(ResearchList *work);
static void ResearchList_MoveButtonCursor(ResearchList *work, int dir);
static void ResearchList_SetButtonCursor(ResearchList *work, int pos);
static void ResearchList_HighlightButton(ResearchList *work, u32 button);
static void ResearchList_UnhighlightButton(ResearchList *work, u32 button);
static void ResearchList_SetCursor(ResearchList *work, u8 pos);
static void ResearchList_SetCursorTarget(ResearchList *work, int dir);
static void ResearchList_ShowCursor(ResearchList *work);
static void ResearchList_HideCursor(ResearchList *work);
static void ResearchList_IndentItem(ResearchList *work, u8 index);
static void ResearchList_UnindentItem(ResearchList *work, u8 index);
static u8 ResearchList_GetItemColumn(ResearchList *work, u8 index);
static u8 ResearchList_GetItemRow(ResearchList *work, u8 index);
static int ResearchList_GetItemScreenX(ResearchList *work, u8 index);
static int ResearchList_GetItemScreenTop(ResearchList *work, u8 index);
static int ResearchList_GetItemScreenBottom(ResearchList *work, u8 index);
static void ResearchList_UpdateWindow(ResearchList *work);
static void ResearchList_UpdateCurrentIcon(ResearchList *work);
static void ResearchList_PrintCursorSurvey(ResearchList *work);
static void ResearchList_PrintSurvey(ResearchList *work, u8 index);
static void ResearchList_HideSurvey(ResearchList *work);
static void ResearchList_ShowSurvey(ResearchList *work);
static void ResearchList_UpdateScrollBar(ResearchList *work);
static int ResearchList_GetBarY(ResearchList *work);
static int ResearchList_BarYToScroll(ResearchList *work, int y);
static void ResearchList_SlowDrag(ResearchList *work);
static BOOL ResearchList_IsDragging(ResearchList *work);
static void ResearchList_SetDragSpeed(ResearchList *work);
static void ResearchList_ReleaseDrag(ResearchList *work);
static void ResearchList_SetDragAccel(ResearchList *work);
static void ResearchList_StartScroll(ResearchList *work, int from, int to, int frames);
static void ResearchList_UpdateScroll(ResearchList *work);
static BOOL ResearchList_IsScrollEnd(ResearchList *work);
static void ResearchList_DragTo(ResearchList *work, int y);
static void ResearchList_SetScrollY(ResearchList *work, int y);
static void ResearchList_ScrollToView(ResearchList *work);
static void ResearchList_ScrollToDrag(ResearchList *work);
static int ResearchList_GetBGScroll(void);
static void ResearchList_SetBGScroll(int y);
static int ResearchList_GetViewTop(void);
static int ResearchList_GetViewBottom(void);
static int ResearchList_GetItemAt(int y);
static int ResearchList_GetItemTop(int index);
static int ResearchList_GetItemBottom(int index);
static int ResearchList_GetMaxBGScroll(ResearchList *work);
static int ResearchList_GetListHeight(ResearchList *work);
static BOOL ResearchList_CanScroll(ResearchList *work);
static void ResearchList_UpdateListRects(ResearchList *work);
static void ResearchList_FadeIn(void);
static void ResearchList_FadeOut(void);
static BOOL ResearchList_IsFadeDone(void);
static void ResearchList_Darken(ResearchList *work);
static void ResearchList_Brighten(ResearchList *work);
static void ResearchList_BrightenCurrentIcon(ResearchList *work);
static BOOL ResearchList_IsPaletteFadeDone(ResearchList *work);
static void ResearchList_StartCommonPaletteAnim(ResearchList *work, u32 index);
static void ResearchList_StartPaletteAnim(ResearchList *work, u32 index);
static void ResearchList_StopPaletteAnim(ResearchList *work, u32 index);
static BOOL ResearchList_IsPaletteAnimEnd(ResearchList *work, u32 index);
static void ResearchList_UpdatePaletteAnimes(ResearchList *work);
static void ResearchList_UpdateCommonPaletteAnim(ResearchList *work);
static u32 ResearchList_GetKeyRepeatFrames(ResearchList *work);
static void ResearchList_CountKeyRepeat(ResearchList *work);
static void ResearchList_ResetKeyRepeat(ResearchList *work);
static void ResearchList_VBlank(TCB *tcb, void *data);
static GameData *ResearchList_GetGameData(ResearchList *work);
static void ResearchList_SetHeapID(ResearchList *work, HeapID heapId);
static void ResearchList_SetCommon(ResearchList *work, ResearchCommon *common);
static ResearchCommon *ResearchList_GetCommon(ResearchList *work);
static void ResearchList_SetRecovery(ResearchList *work, ResearchListRecovery *recovery);
static void ResearchList_LoadRecovery(ResearchList *work);
static void ResearchList_SaveRecovery(ResearchList *work);
static BOOL ResearchList_IsForceExit(ResearchList *work);
static u8 ResearchList_GetSurveyCount(ResearchList *work);
static u8 ResearchList_GetSelected(ResearchList *work);
static void ResearchList_SetSelected(ResearchList *work, u8 index);
static BOOL ResearchList_IsSurvey(ResearchList *work, u8 index);
static u32 ResearchList_GetObjResource(ResearchList *work, u32 index);
static CellActorUnit *ResearchList_GetUnit(ResearchList *work, u32 index);
static CellActor *ResearchList_GetActor(ResearchList *work, u32 index);
static void ResearchList_SetBmpOamVisible(ResearchList *work, u32 index, BOOL visible);
static BmpOamActor *ResearchList_GetButtonBmpOam(ResearchList *work, u32 button);
static ResearchList *ResearchList_Alloc(HeapID heapId);
static void ResearchList_InitWork(ResearchList *work);
static void ResearchList_Free(ResearchList *work);
static void ResearchList_CountSurveys(ResearchList *work);
static void ResearchList_CreateFont(ResearchList *work);
static void ResearchList_ClearFont(ResearchList *work);
static void ResearchList_DeleteFont(ResearchList *work);
static void ResearchList_LoadMessageData(ResearchList *work);
static void ResearchList_ClearMessageData(ResearchList *work);
static void ResearchList_FreeMessageData(ResearchList *work);
static void ResearchList_CreateQueue(ResearchList *work);
static void ResearchList_ClearQueue(ResearchList *work);
static void ResearchList_DeleteQueue(ResearchList *work);
static void ResearchList_InitTouchRects(ResearchList *work);
static void ResearchList_InitBG(ResearchList *work);
static void ResearchList_ExitBG(ResearchList *work);
static void ResearchList_LoadSubBG(ResearchList *work);
static void ResearchList_UnloadSubBG(ResearchList *work);
static void ResearchList_InitSubText(ResearchList *work);
static void ResearchList_ExitSubText(ResearchList *work);
static void ResearchList_LoadFrameBG(ResearchList *work);
static void ResearchList_UnloadFrameBG(ResearchList *work);
static void ResearchList_LoadListBG(ResearchList *work);
static void ResearchList_UnloadListBG(ResearchList *work);
static void ResearchList_InitMainText(ResearchList *work);
static void ResearchList_ExitMainText(ResearchList *work);
static void ResearchList_CreateBGFonts(ResearchList *work);
static void ResearchList_ClearBGFonts(ResearchList *work);
static void ResearchList_DeleteBGFonts(ResearchList *work);
static void ResearchList_ClearObjResource(ResearchList *work);
static void ResearchList_LoadSubObjResource(ResearchList *work);
static void ResearchList_FreeSubObjResource(ResearchList *work);
static void ResearchList_LoadMainObjResource(ResearchList *work);
static void ResearchList_FreeMainObjResource(ResearchList *work);
static void ResearchList_ClearUnits(ResearchList *work);
static void ResearchList_CreateUnits(ResearchList *work);
static void ResearchList_DeleteUnits(ResearchList *work);
static void ResearchList_ClearActors(ResearchList *work);
static void ResearchList_CreateActors(ResearchList *work);
static void ResearchList_DeleteActors(ResearchList *work);
static void ResearchList_ClearBitmaps(ResearchList *work);
static void ResearchList_CreateBitmaps(ResearchList *work);
static void ResearchList_DrawBitmaps(ResearchList *work);
static void ResearchList_DrawYesButton(ResearchList *work);
static void ResearchList_DrawNoButton(ResearchList *work);
static void ResearchList_FreeBitmaps(ResearchList *work);
static void ResearchList_CreateBmpOam(ResearchList *work);
static void ResearchList_DeleteBmpOam(ResearchList *work);
static void ResearchList_CreateBmpOamActors(ResearchList *work);
static void ResearchList_DeleteBmpOamActors(ResearchList *work);
static void ResearchList_ClearPaletteFade(ResearchList *work);
static void ResearchList_CreatePaletteFade(ResearchList *work);
static void ResearchList_DeletePaletteFade(ResearchList *work);
static void ResearchList_CreatePaletteAnimes(ResearchList *work);
static void ResearchList_ClearPaletteAnimes(ResearchList *work);
static void ResearchList_DeletePaletteAnimes(ResearchList *work);
static void ResearchList_SetupPaletteAnimes(ResearchList *work);
static void ResearchList_RestorePalettes(ResearchList *work);
static void ResearchList_ShowCenterActor(ResearchList *work);
static void ResearchList_ShowCommIcon(ResearchList *work);
static void ResearchList_SetVBlank(ResearchList *work);
static void ResearchList_ResetVBlank(ResearchList *work);

static const u8 sListUnitPriorities[UNIT_COUNT] = { 0, 0, 0 };

static const u16 sListUnitCounts[UNIT_COUNT] = { 10, 10, 60 };

// The scroll bar
static const ResearchRect sListScrollRects[SCROLL_RECT_COUNT] = {
    { 232, 255, VIEW_TOP, VIEW_BOTTOM },
#ifdef BUGFIX
    { 0, 0, TOUCH_RECT_END, 0 },
#else
    // BUG: As in research_top.c, the end of the table is written as a TouchRect, so the copy in the work has no end
    { TOUCH_RECT_END, 0, 0, 0 },
#endif
};

static const u32 sListMessageFiles[MESSAGE_DATA_COUNT] = { 0x168, 0x163 };

static const u32 sListButtonBmpOams[BUTTON_COUNT] = { BMP_YES, BMP_NUMBER };

// The three questions of each survey
static const u8 sListSurveyQuestions2[SURVEY_COUNT] = { 8, 25, 7, 5, 6, 13, 21, 16, 19, 18 };

static const u8 sListSurveyQuestions1[SURVEY_COUNT] = { 0, 1, 2, 3, 4, 12, 20, 10, 9, 15 };

static const u8 sListSurveyNames[SURVEY_COUNT] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

static const u8 sListSurveyQuestions3[SURVEY_COUNT] = { 29, 26, 28, 11, 14, 24, 22, 17, 23, 27 };

static const u8 sListSurveyDescriptions[SURVEY_COUNT] = { 10, 11, 12, 13, 14, 15, 16, 17, 18, 19 };

// The buttons of the question
static const ResearchRect sListButtonRects[BUTTON_RECT_COUNT] = {
    { 160, 240, 142, 166 },
    { 160, 240, 168, 192 },
#ifdef BUGFIX
    { 0, 0, TOUCH_RECT_END, 0 },
#else
    // BUG: The same as sListScrollRects' end
    { TOUCH_RECT_END, 0, 0, 0 },
#endif
};

static const BGSystemLCDConfig sListLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

// The message of each question
static const u8 sListQuestionMsgs[30] = { 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34,
                                          35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49 };

static const BGSetup sListBGMainFrame = { 0,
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

static const BGSetup sListBGSubTitle = { 0,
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

static const BGSetup sListBGSubText = { 0,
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

static const BGSetup sListBGMainList = { 0,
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

static const BGSetup sListBGMainText = { 0,
                                         0,
                                         0x800,
                                         0,
                                         BGRES_256x256,
                                         GX_BG_COLORMODE_16,
                                         GX_BG_SCRBASE(0x1800),
                                         GX_BG_CHARBASE(0x10000),
                                         0x8000,
                                         GX_BG_EXTPLTT_01,
                                         1,
                                         GX_BG_AREAOVER_XLU,
                                         FALSE };

// The surveys, which ResearchList_UpdateListRects fills in as the list scrolls
static const ResearchRect sListItemRects[LIST_RECT_COUNT] = {
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
#ifdef BUGFIX
    { 0, 0, TOUCH_RECT_END, 0 },
#else
    // BUG: The same as sListScrollRects' end
    { TOUCH_RECT_END, 0, 0, 0 },
#endif
};

static const BmpOamEntry sListBmpOams[BMP_COUNT] = {
    { 0, 144, OBJ_RESOURCE_MAIN_PALETTE, 2, 0, 0, 0, CELL_ACTOR_VRAM_MAIN },
    { 160, 142, OBJ_RESOURCE_BUTTON_PALETTE, 1, 0, 0, 0, CELL_ACTOR_VRAM_MAIN },
    { 160, 168, OBJ_RESOURCE_BUTTON_PALETTE, 1, 0, 0, 0, CELL_ACTOR_VRAM_MAIN },
    { 0, 76, OBJ_RESOURCE_MAIN_PALETTE, 2, 0, 0, 0, CELL_ACTOR_VRAM_MAIN },
};

static const ResearchActorSetup sListActors[ACTOR_COUNT] = {
    { 0, 0, 7, 3, 0, 1, OBJ_RESOURCE_MAIN_CHARS, OBJ_RESOURCE_MAIN_PALETTE, OBJ_RESOURCE_MAIN_CELL_ANIMS, 0 },
    { 0, 0, 14, 3, 0, 1, OBJ_RESOURCE_MAIN_CHARS, OBJ_RESOURCE_MAIN_PALETTE, OBJ_RESOURCE_MAIN_CELL_ANIMS, 0 },
    { 0, 0, 4, 0, 2, 1, OBJ_RESOURCE_MAIN_CHARS, OBJ_RESOURCE_MAIN_PALETTE, OBJ_RESOURCE_MAIN_CELL_ANIMS, 0 },
};

static const ResearchPaletteAnimSetup sListPaletteAnimes[ANIM_COUNT] = {
    { (u16 *)(HW_BG_PLTT + 0x146), (const u16 *)(HW_BG_PLTT + 0x146), 3, 0, 0xffff },
    { (u16 *)(HW_BG_PLTT + 0x140), (const u16 *)(HW_BG_PLTT + 0x140), 16, 4, 0xffff },
    { (u16 *)(HW_BG_PLTT + 0x140), (const u16 *)(HW_BG_PLTT + 0x140), 16, 3, 0xffff },
    { (u16 *)(HW_OBJ_PLTT + 0x8c), (const u16 *)(HW_OBJ_PLTT + 0x8c), 1, 0, 0xffff },
    { (u16 *)(HW_OBJ_PLTT + 0x80), (const u16 *)(HW_OBJ_PLTT + 0x80), 16, 4, 0xffff },
    { (u16 *)(HW_OBJ_PLTT + 0x80), (const u16 *)(HW_OBJ_PLTT + 0x80), 16, 3, 0xffff },
};

static const BGFontEntry sListBGFonts[BG_FONT_COUNT] = {
    { { RESEARCH_RADAR_BG_SUB_TEXT, 2, 0, 28, 3, 0, 3, 15, 3, 4, 0 }, 0, 4, FALSE },
    { { RESEARCH_RADAR_BG_SUB_TEXT, 0, 18, 32, 6, 0, 5, 15, 3, 4, 0 }, 0, 5, FALSE },
    { { RESEARCH_RADAR_BG_SUB_TEXT, 0, 3, 32, 3, 0, 0, 15, 3, 4, 0 }, 1, 0, TRUE },
    { { RESEARCH_RADAR_BG_SUB_TEXT, 0, 6, 32, 4, 0, 0, 15, 3, 4, 0 }, 1, 0, TRUE },
    { { RESEARCH_RADAR_BG_SUB_TEXT, 3, 11, 30, 2, 0, 0, 15, 1, 2, 0 }, 1, 0, FALSE },
    { { RESEARCH_RADAR_BG_SUB_TEXT, 3, 13, 30, 2, 0, 0, 15, 1, 2, 0 }, 1, 0, FALSE },
    { { RESEARCH_RADAR_BG_SUB_TEXT, 3, 15, 30, 2, 0, 0, 15, 1, 2, 0 }, 1, 0, FALSE },
};

static const BitmapEntry sListBitmaps[BMP_COUNT] = {
    { 20, 6, 0x20, 0, 6, 10, 8, 15, 14, 0, ARCID_RESEARCH_RADAR, 18, TRUE },
    { 10, 3, 0x20, 0, 7, 10, 5, 14, 15, 0, ARCID_APP_MENU_COMMON, 32, FALSE },
    { 10, 3, 0x20, 0, 8, 10, 5, 14, 15, 0, ARCID_APP_MENU_COMMON, 32, FALSE },
    { 32, 4, 0x20, 0, 9, 0, 9, 15, 14, 0, ARCID_RESEARCH_RADAR, 21, TRUE },
};

// The names of the surveys in the list
static const BGFontEntry sListItemFonts[SURVEY_COUNT] = {
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 0, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 0, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 3, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 1, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 6, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 2, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 9, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 3, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 12, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 4, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 15, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 5, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 18, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 6, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 21, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 7, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 24, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 8, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 27, 28, 3, 8, 5, 15, 1, 2, 0 }, 1, 9, FALSE },
};

ResearchList *ResearchList_Create(ResearchCommon *common, ResearchListRecovery *recovery) {
    HeapID heapId = ResearchCommon_GetHeapID(common);
    ResearchList *work = ResearchList_Alloc(heapId);

    ResearchList_InitWork(work);
    ResearchList_SetHeapID(work, heapId);
    ResearchList_SetCommon(work, common);
    ResearchList_SetRecovery(work, recovery);
    return work;
}

void ResearchList_Delete(ResearchList *work) {
    ResearchList_DeleteQueue(work);
    ResearchList_Free(work);
}

void ResearchList_Main(ResearchList *work) {
    switch (ResearchList_GetSequence(work)) {
    case SEQUENCE_SETUP:
        ResearchList_SequenceSetup(work);
        break;
    case SEQUENCE_TOUCH:
        ResearchList_SequenceTouch(work);
        break;
    case SEQUENCE_CURSOR:
        ResearchList_SequenceCursor(work);
        break;
    case SEQUENCE_CURSOR_SCROLL:
        ResearchList_SequenceCursorScroll(work);
        break;
    case SEQUENCE_DRAG:
        ResearchList_SequenceDrag(work);
        break;
    case SEQUENCE_RETURN_CURSOR:
        ResearchList_SequenceReturnCursor(work);
        break;
    case SEQUENCE_RETURN_TOUCH:
        ResearchList_SequenceReturnTouch(work);
        break;
    case SEQUENCE_CONFIRM_OPEN_TOUCH:
        ResearchList_SequenceConfirmOpenTouch(work);
        break;
    case SEQUENCE_CONFIRM_TOUCH:
        ResearchList_SequenceConfirmTouch(work);
        break;
    case SEQUENCE_CONFIRM_OPEN_CURSOR:
        ResearchList_SequenceConfirmOpenCursor(work);
        break;
    case SEQUENCE_CONFIRM_CURSOR:
        ResearchList_SequenceConfirmCursor(work);
        break;
    case SEQUENCE_CONFIRM_CANCEL:
        ResearchList_SequenceConfirmCancel(work);
        break;
    case SEQUENCE_DECIDE:
        ResearchList_SequenceDecide(work);
        break;
    case SEQUENCE_TEARDOWN:
        ResearchList_SequenceTeardown(work);
        break;
    case SEQUENCE_END:
        break;
    }

    if (!ResearchList_IsEnd(work)) {
        ResearchList_UpdateCommonPaletteAnim(work);
        ResearchList_UpdatePaletteAnimes(work);
        CellActorSystem_Draw();
    }
    ResearchList_CountFrame(work);
    ResearchList_UpdateSequence(work);
}

BOOL ResearchList_IsEnd(ResearchList *work) {
    return work->isEnd;
}

u32 ResearchList_GetNext(ResearchList *work) {
    return work->next;
}

static void ResearchList_SequenceSetup(ResearchList *work) {
    u8 current;

    ResearchList_CreateQueue(work);
    ResearchList_CreateFont(work);
    ResearchList_LoadMessageData(work);
    ResearchList_InitTouchRects(work);
    ResearchList_UpdateListRects(work);
    ResearchList_CountSurveys(work);
    ResearchList_InitBG(work);
    ResearchList_LoadSubBG(work);
    ResearchList_InitSubText(work);
    ResearchList_LoadFrameBG(work);
    ResearchList_LoadListBG(work);
    ResearchList_InitMainText(work);
    ResearchList_CreateBGFonts(work);
    ResearchList_LoadSubObjResource(work);
    ResearchList_LoadMainObjResource(work);
    ResearchList_CreateUnits(work);
    ResearchList_CreateActors(work);
    ResearchList_CreateBitmaps(work);
    ResearchList_DrawBitmaps(work);
    ResearchList_DrawYesButton(work);
    ResearchList_DrawNoButton(work);
    ResearchList_CreateBmpOam(work);
    ResearchList_CreateBmpOamActors(work);
    ResearchList_CreatePaletteFade(work);
    ResearchList_CreatePaletteAnimes(work);
    ResearchList_SetupPaletteAnimes(work);
    ResearchList_SetVBlank(work);
    ResearchList_ShowCommIcon(work);
    ResearchList_ShowCenterActor(work);
    ResearchList_StartPaletteAnim(work, ANIM_CURSOR);
    ResearchList_SetBmpOamVisible(work, BMP_QUESTION, FALSE);
    ResearchList_SetBmpOamVisible(work, BMP_YES, FALSE);
    ResearchList_SetBmpOamVisible(work, BMP_NUMBER, FALSE);
    ResearchList_LoadRecovery(work);

    current = ResearchList_GetCurrentSurvey(work);
    if (current != SURVEY_NONE) {
        ResearchList_IndentItem(work, current);
        ResearchList_SetSelected(work, current);
        ResearchList_UpdateCurrentIcon(work);
    }

    ResearchList_UpdateListRects(work);
    ResearchList_UpdateScrollBar(work);
    ResearchList_UpdateCurrentIcon(work);
    ResearchList_UpdateWindow(work);
    ResearchList_PrintCursorSurvey(work);

    if (!ResearchList_GetTouchMode(work)) {
        ResearchList_ShowCursor(work);
        ResearchList_ShowSurvey(work);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_CURSOR);
    } else {
        ResearchList_HideCursor(work);
        ResearchList_HideSurvey(work);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_TOUCH);
    }

    ResearchList_FadeIn();
}

static void ResearchList_SequenceTouch(ResearchList *work) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 item = GFL_HIDGetTouchPressedRect(work->listRects);
    s32 commonButton = GFL_HIDGetTouchPressedRect(ResearchCommon_GetTouchRects(work->common));
    u32 x, y;

    GFL_HIDGetTouchHeldPoint(&x, &y);

    if (ResearchList_IsForceExit(work) || commonButton == RESEARCH_COMMON_BUTTON_RETURN) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchList_StartReturnAnim(work);
        ResearchList_SetTouchMode(work, TRUE);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_RETURN_TOUCH);
    } else if (keys & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchList_StartReturnAnim(work);
        ResearchList_SetTouchMode(work, FALSE);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_RETURN_TOUCH);
    } else if ((keys & PAD_KEY_UP) || (keys & PAD_KEY_DOWN) || (keys & PAD_KEY_LEFT) || (keys & PAD_KEY_RIGHT) ||
               (keys & PAD_BUTTON_A)) {
        ResearchList_ShowCursor(work);
        ResearchList_ShowSurvey(work);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_CURSOR);
    } else if (item >= 0 && item <= SURVEY_COUNT - 1) {
        if (y >= VIEW_TOP && y <= VIEW_BOTTOM && ResearchList_IsSurvey(work, item) == TRUE) {
            ResearchList_MoveCursorTo(work, item);
            ResearchList_SetSelected(work, work->cursor);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchList_StartPaletteAnim(work, ANIM_DECIDE);
            ResearchList_PrintCursorSurvey(work);
            ResearchList_ShowSurvey(work);
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_CONFIRM_OPEN_TOUCH);
        }
    } else if ((GFL_HIDGetTouchHeldRect(work->scrollRects) == 0 ||
                GFL_HIDGetTouchPressedRect(work->scrollRects) == 0) &&
               ResearchList_CanScroll(work) == TRUE) {
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_DRAG);
        ResearchList_PushSequence(work, SEQUENCE_TOUCH);
    }
}

static void ResearchList_SequenceCursor(ResearchList *work) {
    u32 held = GCTX_HIDGetHeldKeys();
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 item = GFL_HIDGetTouchPressedRect(work->listRects);
    s32 commonButton = GFL_HIDGetTouchPressedRect(ResearchCommon_GetTouchRects(work->common));
    u32 x, y;

    GFL_HIDGetTouchHeldPoint(&x, &y);

    if (held & (PAD_KEY_UP | PAD_KEY_DOWN)) {
        ResearchList_CountKeyRepeat(work);
    } else {
        ResearchList_ResetKeyRepeat(work);
    }

    if (ResearchList_IsForceExit(work) || commonButton == RESEARCH_COMMON_BUTTON_RETURN) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchList_StartReturnAnim(work);
        ResearchList_SetTouchMode(work, TRUE);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_RETURN_CURSOR);
    } else if ((keys & PAD_KEY_UP) || ((held & PAD_KEY_UP) && work->cursor != 0 &&
                                       ResearchList_GetKeyRepeatFrames(work) > KEY_REPEAT_FRAMES)) {
        ResearchList_HideCursor(work);
        ResearchList_SetCursorTarget(work, -1);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_CURSOR_SCROLL);
        ResearchList_PushSequence(work, SEQUENCE_CURSOR);
    } else if ((keys & PAD_KEY_DOWN) ||
               ((held & PAD_KEY_DOWN) && work->cursor < ResearchList_GetSurveyCount(work) - 1 &&
                ResearchList_GetKeyRepeatFrames(work) > KEY_REPEAT_FRAMES)) {
        ResearchList_HideCursor(work);
        ResearchList_SetCursorTarget(work, 1);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_CURSOR_SCROLL);
        ResearchList_PushSequence(work, SEQUENCE_CURSOR);
    } else if (keys & PAD_BUTTON_A) {
        ResearchList_StartPaletteAnim(work, ANIM_DECIDE);
        ResearchList_SetSelected(work, work->cursor);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        ResearchList_PushSequence(work, SEQUENCE_CONFIRM_OPEN_CURSOR);
        ResearchList_EndSequence(work);
    } else if (item >= 0 && item <= SURVEY_COUNT - 1) {
        if (y >= VIEW_TOP && y <= VIEW_BOTTOM && ResearchList_IsSurvey(work, item) == TRUE) {
            ResearchList_MoveCursorTo(work, item);
            ResearchList_SetSelected(work, work->cursor);
            ResearchList_StartPaletteAnim(work, ANIM_DECIDE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ResearchList_PrintCursorSurvey(work);
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_CONFIRM_OPEN_TOUCH);
        }
    } else if (keys & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchList_StartReturnAnim(work);
        ResearchList_SetTouchMode(work, FALSE);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_RETURN_CURSOR);
    } else if ((GFL_HIDGetTouchHeldRect(work->scrollRects) == 0 ||
                GFL_HIDGetTouchPressedRect(work->scrollRects) == 0) &&
               ResearchList_CanScroll(work) == TRUE) {
        ResearchList_HideCursor(work);
        ResearchList_HideSurvey(work);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_DRAG);
        ResearchList_PushSequence(work, SEQUENCE_TOUCH);
    }
}

enum {
    CURSOR_SCROLL_STEP_START = 0,
    CURSOR_SCROLL_STEP_SCROLL,
};

static void ResearchList_SequenceCursorScroll(ResearchList *work) {
    switch (ResearchList_GetSequenceState(work)) {
    case CURSOR_SCROLL_STEP_START:
        ResearchList_StartCursorScroll(work);
        ResearchList_MoveCursorTo(work, work->cursorTarget);
        ResearchList_PrintCursorSurvey(work);
        ResearchList_NextSequenceState(work);
        break;
    case CURSOR_SCROLL_STEP_SCROLL:
        ResearchList_UpdateScroll(work);
        ResearchList_ScrollToView(work);
        ResearchList_UpdateListRects(work);
        ResearchList_UpdateScrollBar(work);
        ResearchList_UpdateCurrentIcon(work);
        ResearchList_UpdateWindow(work);
        if (ResearchList_IsScrollEnd(work)) {
            ResearchList_UpdateWindow(work);
            ResearchList_EndSequence(work);
        }
        break;
    }
}

enum {
    DRAG_STEP_HOLD = 0,
    DRAG_STEP_COAST,
};

static void ResearchList_SequenceDrag(ResearchList *work) {
    u32 x, y;
    BOOL touching = GFL_HIDGetTouchHeldPoint(&x, &y);

    switch (ResearchList_GetSequenceState(work)) {
    case DRAG_STEP_HOLD:
        if (!touching) {
            ResearchList_ReleaseDrag(work);
            ResearchList_SetDragAccel(work);
            ResearchList_NextSequenceState(work);
        } else {
            ResearchList_DragTo(work, ResearchList_BarYToScroll(work, y));
            ResearchList_ScrollToDrag(work);
            ResearchList_UpdateListRects(work);
            ResearchList_UpdateScrollBar(work);
            ResearchList_UpdateCurrentIcon(work);
            ResearchList_SetDragSpeed(work);
        }
        break;
    case DRAG_STEP_COAST:
        ResearchList_DragTo(work, work->scrollY + work->dragSpeed);
        ResearchList_ScrollToDrag(work);
        ResearchList_UpdateListRects(work);
        ResearchList_UpdateScrollBar(work);
        ResearchList_UpdateCurrentIcon(work);
        ResearchList_SlowDrag(work);
        if (!ResearchList_IsDragging(work)) {
            ResearchList_PrintCursorSurvey(work);
            ResearchList_EndSequence(work);
        }
        break;
    }

    ResearchList_FollowScroll(work);
}

static void ResearchList_SequenceConfirmTouch(ResearchList *work) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 button = GFL_HIDGetTouchPressedRect(work->buttonRects);

    if ((keys & PAD_KEY_UP) || (keys & PAD_KEY_DOWN) || (keys & PAD_KEY_LEFT) || (keys & PAD_KEY_RIGHT) ||
        (keys & PAD_BUTTON_A)) {
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_CONFIRM_OPEN_CURSOR);
    } else if (button == BUTTON_YES) {
        ResearchList_MoveButtonCursorTo(work, BUTTON_YES);
        ResearchList_StopPaletteAnim(work, ANIM_BUTTON_CURSOR);
        ResearchList_StartPaletteAnim(work, ANIM_BUTTON_DECIDE);
        ResearchList_SetTouchMode(work, TRUE);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_DECIDE);
    } else if (ResearchList_IsForceExit(work) || (keys & PAD_BUTTON_B) || button == BUTTON_NUMBER) {
        ResearchList_MoveButtonCursorTo(work, BUTTON_NUMBER);
        ResearchList_StopPaletteAnim(work, ANIM_BUTTON_CURSOR);
        ResearchList_StartPaletteAnim(work, ANIM_BUTTON_DECIDE);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_CONFIRM_CANCEL);
        ResearchList_PushSequence(work, SEQUENCE_CURSOR);
    }
}

static void ResearchList_SequenceConfirmCursor(ResearchList *work) {
    u32 keys = GCTX_HIDGetPressedKeys();
    s32 button = GFL_HIDGetTouchPressedRect(work->buttonRects);

    if (keys & PAD_KEY_UP) {
        ResearchList_ButtonCursorUp(work);
    }
    if (keys & PAD_KEY_DOWN) {
        ResearchList_ButtonCursorDown(work);
    }

    if (keys & PAD_BUTTON_A) {
        ResearchList_StopPaletteAnim(work, ANIM_BUTTON_CURSOR);
        ResearchList_StartPaletteAnim(work, ANIM_BUTTON_DECIDE);
        switch (work->buttonCursor) {
        case BUTTON_YES:
            ResearchList_SetTouchMode(work, FALSE);
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_DECIDE);
            break;
        case BUTTON_NUMBER:
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_CONFIRM_CANCEL);
            ResearchList_PushSequence(work, SEQUENCE_CURSOR);
            break;
        }
    } else if (button == BUTTON_YES) {
        ResearchList_MoveButtonCursorTo(work, BUTTON_YES);
        ResearchList_StopPaletteAnim(work, ANIM_BUTTON_CURSOR);
        ResearchList_StartPaletteAnim(work, ANIM_BUTTON_DECIDE);
        ResearchList_SetTouchMode(work, TRUE);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_DECIDE);
    } else if (ResearchList_IsForceExit(work) || (keys & PAD_BUTTON_B) || button == BUTTON_NUMBER) {
        ResearchList_MoveButtonCursorTo(work, BUTTON_NUMBER);
        ResearchList_StopPaletteAnim(work, ANIM_BUTTON_CURSOR);
        ResearchList_StartPaletteAnim(work, ANIM_BUTTON_DECIDE);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchList_EndSequence(work);
        ResearchList_PushSequence(work, SEQUENCE_CONFIRM_CANCEL);
        ResearchList_PushSequence(work, SEQUENCE_CURSOR);
    }
}

enum {
    CONFIRM_OPEN_TOUCH_STEP_START = 0,
    CONFIRM_OPEN_TOUCH_STEP_SCROLL,
};

static void ResearchList_SequenceConfirmOpenTouch(ResearchList *work) {
    switch (ResearchList_GetSequenceState(work)) {
    case CONFIRM_OPEN_TOUCH_STEP_START:
        ResearchList_UnhighlightButton(work, BUTTON_NUMBER);
        ResearchList_UnhighlightButton(work, BUTTON_YES);
        ResearchList_SetBmpOamVisible(work, BMP_QUESTION, TRUE);
        ResearchList_SetBmpOamVisible(work, BMP_YES, TRUE);
        ResearchList_SetBmpOamVisible(work, BMP_NUMBER, TRUE);
        if (!work->darkened) {
            BGFont_SetPalette(work->itemFonts[work->cursor], 14);
            ResearchList_Darken(work);
        }
        ResearchList_StartScrollToCursor(work);
        ResearchList_NextSequenceState(work);
        break;
    case CONFIRM_OPEN_TOUCH_STEP_SCROLL:
        ResearchList_UpdateScroll(work);
        ResearchList_ScrollToView(work);
        ResearchList_UpdateListRects(work);
        ResearchList_UpdateScrollBar(work);
        ResearchList_UpdateCurrentIcon(work);
        ResearchList_UpdateWindow(work);
        if (ResearchList_IsScrollEnd(work)) {
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_CONFIRM_TOUCH);
        }
        break;
    }
}

enum {
    CONFIRM_OPEN_CURSOR_STEP_START = 0,
    CONFIRM_OPEN_CURSOR_STEP_SCROLL,
};

static void ResearchList_SequenceConfirmOpenCursor(ResearchList *work) {
    switch (ResearchList_GetSequenceState(work)) {
    case CONFIRM_OPEN_CURSOR_STEP_START:
        ResearchList_SetButtonCursor(work, BUTTON_YES);
        ResearchList_UnhighlightButton(work, BUTTON_NUMBER);
        ResearchList_HighlightButton(work, BUTTON_YES);
        ResearchList_StartPaletteAnim(work, ANIM_BUTTON_CURSOR);
        ResearchList_SetBmpOamVisible(work, BMP_QUESTION, TRUE);
        ResearchList_SetBmpOamVisible(work, BMP_YES, TRUE);
        ResearchList_SetBmpOamVisible(work, BMP_NUMBER, TRUE);
        if (!work->darkened) {
            BGFont_SetPalette(work->itemFonts[work->cursor], 14);
            ResearchList_Darken(work);
        }
        ResearchList_StartScrollToCursor(work);
        ResearchList_NextSequenceState(work);
        break;
    case CONFIRM_OPEN_CURSOR_STEP_SCROLL:
        ResearchList_UpdateScroll(work);
        ResearchList_ScrollToView(work);
        ResearchList_UpdateListRects(work);
        ResearchList_UpdateScrollBar(work);
        ResearchList_UpdateCurrentIcon(work);
        ResearchList_UpdateWindow(work);
        if (ResearchList_IsScrollEnd(work)) {
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_CONFIRM_CURSOR);
        }
        break;
    }
}

enum {
    DECIDE_STEP_MARK = 0,
    DECIDE_STEP_WAIT,
    DECIDE_STEP_FADE_WAIT,
    DECIDE_STEP_PALETTE_WAIT,
};

static void ResearchList_SequenceDecide(ResearchList *work) {
    switch (ResearchList_GetSequenceState(work)) {
    case DECIDE_STEP_MARK:
        ResearchList_BrightenCurrentIcon(work);
        ResearchList_UnindentItem(work, ResearchList_GetCurrentSurvey(work));
        ResearchList_SetCurrentSurvey(work);
        ResearchList_IndentItem(work, ResearchList_GetSelected(work));
        ResearchList_UpdateCurrentIcon(work);
        ResearchList_SetBmpOamVisible(work, BMP_DECIDED, TRUE);
        GFL_SoundSEPlay(SEQ_SE_SYS_80);
        ResearchList_NextSequenceState(work);
        break;
    case DECIDE_STEP_WAIT:
        if (work->seqFrames >= DECIDE_WAIT_FRAMES) {
            ResearchList_FadeOut();
            ResearchList_NextSequenceState(work);
        }
        break;
    case DECIDE_STEP_FADE_WAIT:
        if (ResearchList_IsFadeDone()) {
            ResearchList_Brighten(work);
            ResearchList_NextSequenceState(work);
        }
        break;
    case DECIDE_STEP_PALETTE_WAIT:
        if (ResearchList_IsPaletteFadeDone(work)) {
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_TEARDOWN);
        }
        break;
    }
}

enum {
    RETURN_CURSOR_STEP_WAIT = 0,
    RETURN_CURSOR_STEP_FADE_WAIT,
    RETURN_CURSOR_STEP_PALETTE_WAIT,
};

static void ResearchList_SequenceReturnCursor(ResearchList *work) {
    switch (ResearchList_GetSequenceState(work)) {
    case RETURN_CURSOR_STEP_WAIT:
        if (ResearchList_GetWait(work) < work->seqFrames) {
            ResearchList_FadeOut();
            ResearchList_NextSequenceState(work);
        }
        break;
    case RETURN_CURSOR_STEP_FADE_WAIT:
        if (ResearchList_IsFadeDone()) {
            ResearchList_Brighten(work);
            ResearchList_NextSequenceState(work);
        }
        break;
    case RETURN_CURSOR_STEP_PALETTE_WAIT:
        if (ResearchList_IsPaletteFadeDone(work)) {
            BGFont_SetPalette(work->itemFonts[work->cursor], 15);
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_TEARDOWN);
        }
        break;
    }
}

enum {
    RETURN_TOUCH_STEP_WAIT = 0,
    RETURN_TOUCH_STEP_FADE_WAIT,
    RETURN_TOUCH_STEP_PALETTE_WAIT,
};

static void ResearchList_SequenceReturnTouch(ResearchList *work) {
    switch (ResearchList_GetSequenceState(work)) {
    case RETURN_TOUCH_STEP_WAIT:
        if (ResearchList_GetWait(work) < work->seqFrames) {
            ResearchList_FadeOut();
            ResearchList_NextSequenceState(work);
        }
        break;
    case RETURN_TOUCH_STEP_FADE_WAIT:
        if (ResearchList_IsFadeDone()) {
            ResearchList_Brighten(work);
            ResearchList_NextSequenceState(work);
        }
        break;
    case RETURN_TOUCH_STEP_PALETTE_WAIT:
        if (ResearchList_IsPaletteFadeDone(work)) {
            BGFont_SetPalette(work->itemFonts[work->cursor], 15);
            ResearchList_EndSequence(work);
            ResearchList_PushSequence(work, SEQUENCE_TEARDOWN);
        }
        break;
    }
}

enum {
    CONFIRM_CANCEL_STEP_START = 0,
    CONFIRM_CANCEL_STEP_SCROLL,
    CONFIRM_CANCEL_STEP_ANIM_WAIT,
    CONFIRM_CANCEL_STEP_PALETTE_WAIT,
};

static void ResearchList_SequenceConfirmCancel(ResearchList *work) {
    switch (ResearchList_GetSequenceState(work)) {
    case CONFIRM_CANCEL_STEP_START:
        ResearchList_StartScrollBack(work);
        ResearchList_NextSequenceState(work);
        break;
    case CONFIRM_CANCEL_STEP_SCROLL:
        ResearchList_UpdateScroll(work);
        ResearchList_ScrollToView(work);
        ResearchList_UpdateListRects(work);
        ResearchList_UpdateScrollBar(work);
        ResearchList_UpdateCurrentIcon(work);
        ResearchList_UpdateWindow(work);
        if (ResearchList_IsScrollEnd(work)) {
            ResearchList_NextSequenceState(work);
        }
        break;
    case CONFIRM_CANCEL_STEP_ANIM_WAIT:
        if (ResearchList_IsPaletteAnimEnd(work, ANIM_BUTTON_DECIDE)) {
            ResearchList_SetBmpOamVisible(work, BMP_QUESTION, FALSE);
            ResearchList_SetBmpOamVisible(work, BMP_YES, FALSE);
            ResearchList_SetBmpOamVisible(work, BMP_NUMBER, FALSE);
            ResearchList_UpdateWindow(work);
            ResearchList_Brighten(work);
            ResearchList_NextSequenceState(work);
        }
        break;
    case CONFIRM_CANCEL_STEP_PALETTE_WAIT:
        if (ResearchList_IsPaletteFadeDone(work)) {
            BGFont_SetPalette(work->itemFonts[work->cursor], 15);
            ResearchList_EndSequence(work);
        }
        break;
    }
}

static void ResearchList_SequenceTeardown(ResearchList *work) {
    ResearchList_SaveRecovery(work);
    ResearchList_ResetVBlank(work);
    ResearchList_RestorePalettes(work);
    ResearchList_DeletePaletteAnimes(work);
    ResearchCommon_StopPaletteAnim(work->common);
    ResearchCommon_RestorePalette(work->common);
    ResearchList_DeletePaletteFade(work);
    ResearchList_FreeBitmaps(work);
    ResearchList_DeleteBmpOamActors(work);
    ResearchList_DeleteBmpOam(work);
    ResearchList_DeleteActors(work);
    ResearchList_DeleteUnits(work);
    ResearchList_FreeSubObjResource(work);
    ResearchList_FreeMainObjResource(work);
    ResearchList_DeleteBGFonts(work);
    ResearchList_ExitMainText(work);
    ResearchList_UnloadFrameBG(work);
    ResearchList_UnloadListBG(work);
    ResearchList_ExitSubText(work);
    ResearchList_UnloadSubBG(work);
    ResearchList_ExitBG(work);
    ResearchList_FreeMessageData(work);
    ResearchList_DeleteFont(work);
    ResearchList_SetNext(work, RESEARCH_LIST_NEXT_TOP);
    ResearchList_EndSequence(work);
    ResearchList_PushSequence(work, SEQUENCE_END);
    work->isEnd = TRUE;
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
}

static void ResearchList_CountFrame(ResearchList *work) {
    work->seqFrames++;
}

static void ResearchList_PushSequence(ResearchList *work, u32 seq) {
    Queue_Push(work->queue, seq);
}

static void ResearchList_EndSequence(ResearchList *work) {
    work->sequenceDone = TRUE;
}

static BOOL ResearchList_GetTouchMode(ResearchList *work) {
    return ResearchCommon_GetTouchMode(work->common);
}

static void ResearchList_SetTouchMode(ResearchList *work, BOOL touch) {
    ResearchCommon_SetTouchMode(work->common, touch);
}

static void ResearchList_SetNext(ResearchList *work, u32 next) {
    work->next = next;
}

static u32 ResearchList_GetWait(ResearchList *work) {
    return work->waitFrames;
}

static void ResearchList_UpdateSequence(ResearchList *work) {
    if (work->sequenceDone && !Queue_IsEmpty(work->queue)) {
        ResearchList_SetSequence(work, Queue_Pop(work->queue));
    }
}

static u32 ResearchList_GetSequence(ResearchList *work) {
    return work->seq;
}

static void ResearchList_SetSequence(ResearchList *work, u32 seq) {
    work->seq = seq;
    work->seqFrames = 0;
    work->sequenceDone = FALSE;
    ResearchList_ResetSequenceState(work);
}

static u32 ResearchList_GetSequenceState(ResearchList *work) {
    return work->sequenceState;
}

static void ResearchList_NextSequenceState(ResearchList *work) {
    work->sequenceState++;
}

static void ResearchList_ResetSequenceState(ResearchList *work) {
    work->sequenceState = 0;
}

static void ResearchList_ButtonCursorUp(ResearchList *work) {
    ResearchList_UnhighlightButton(work, work->buttonCursor);
    ResearchList_MoveButtonCursor(work, -1);
    ResearchList_HighlightButton(work, work->buttonCursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchList_StartPaletteAnim(work, ANIM_BUTTON_MOVE);
}

static void ResearchList_ButtonCursorDown(ResearchList *work) {
    ResearchList_UnhighlightButton(work, work->buttonCursor);
    ResearchList_MoveButtonCursor(work, 1);
    ResearchList_HighlightButton(work, work->buttonCursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchList_StartPaletteAnim(work, ANIM_BUTTON_MOVE);
}

static void ResearchList_MoveButtonCursorTo(ResearchList *work, int pos) {
    ResearchList_UnhighlightButton(work, work->buttonCursor);
    ResearchList_SetButtonCursor(work, pos);
    ResearchList_HighlightButton(work, work->buttonCursor);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchList_StartPaletteAnim(work, ANIM_BUTTON_MOVE);
}

// Keeps the cursor on a survey in the view, moving it to the next one in when the view scrolls past it
static void ResearchList_FollowScroll(ResearchList *work) {
    int top = ResearchList_GetViewTop();
    int bottom = ResearchList_GetViewBottom();
    int itemTop = ResearchList_GetItemTop(work->cursor);
    int itemBottom = ResearchList_GetItemBottom(work->cursor);
    u8 pos;

    if (itemBottom <= top) {
        pos = ResearchList_GetItemAt(itemBottom + 1);
        if (work->cursorShown) {
            ResearchList_MoveCursorTo(work, pos);
        } else {
            ResearchList_SetCursor(work, pos);
        }
    }

    if (bottom <= itemTop) {
        pos = ResearchList_GetItemAt(itemTop - 1);
        if (work->cursorShown) {
            ResearchList_MoveCursorTo(work, pos);
        } else {
            ResearchList_SetCursor(work, pos);
        }
    }
}

static void ResearchList_MoveCursorTo(ResearchList *work, u8 pos) {
    ResearchList_HideCursor(work);
    ResearchList_SetCursor(work, pos);
    ResearchList_ShowCursor(work);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchList_StartPaletteAnim(work, ANIM_MOVE);
}

static void ResearchList_StartReturnAnim(ResearchList *work) {
    ResearchList_StartCommonPaletteAnim(work, 0);
}

// Scrolls from the view's edge to the survey the cursor moves to, at once when both are in the view
static void ResearchList_StartCursorScroll(ResearchList *work) {
    int from = work->scrollY;
    int to;
    int top;
    int bottom;
    int frames;

    if (work->cursor < work->cursorTarget) {
        to = ResearchList_GetItemBottom(work->cursorTarget) + 1;
    } else {
        to = ResearchList_GetItemTop(work->cursorTarget);
    }

    top = ResearchList_GetViewTop();
    bottom = ResearchList_GetViewBottom();
    if (to < top || bottom < to) {
        if (from < to) {
            from = bottom;
        } else {
            from = top;
        }
    }

    frames = (MATH_MAX(from, to) - MATH_MIN(from, to)) / 4;
    top = ResearchList_GetViewTop();
    bottom = ResearchList_GetViewBottom();
    if (top <= from && from <= bottom && top <= to && to <= bottom) {
        frames = 0;
    }
    ResearchList_StartScroll(work, from, to, frames);
}

// Scrolls the list back inside its ends after the question
static void ResearchList_StartScrollBack(ResearchList *work) {
    int from = work->scrollY;
    int to = from;
    int top;
    int bottom;
    int frames;

    if (ResearchList_GetListHeight(work) < from) {
        to = ResearchList_GetMaxBGScroll(work) + VIEW_TOP;
    } else if (from < 0) {
        to = VIEW_BOTTOM - VIEW_TOP;
    }

    top = ResearchList_GetViewTop();
    bottom = ResearchList_GetViewBottom();
    if (to < top || bottom < to) {
        if (from < to) {
            from = bottom;
        } else {
            from = top;
        }
    }

    frames = (MATH_MAX(from, to) - MATH_MIN(from, to)) / 3;
    top = ResearchList_GetViewTop();
    bottom = ResearchList_GetViewBottom();
    if (top <= from && from <= bottom && top <= to && to <= bottom) {
        frames = 1;
    }
    ResearchList_StartScroll(work, from, to, frames);
}

// Scrolls the survey of the cursor to the middle of the view
static void ResearchList_StartScrollToCursor(ResearchList *work) {
    int center = (ResearchList_GetViewTop() + ResearchList_GetViewBottom()) / 2;
    int y = ResearchList_GetItemRow(work, work->cursor) * 8;
    int from;
    int to;

    if (center < y) {
        from = ResearchList_GetViewBottom();
        to = ResearchList_GetViewBottom() + (y - center);
    } else {
        from = ResearchList_GetViewTop();
        to = ResearchList_GetViewTop() - (center - y);
    }
    ResearchList_StartScroll(work, from, to, (MATH_MAX(from, to) - MATH_MIN(from, to)) / 3);
}

// The survey being run, from its questions in the save
static u8 ResearchList_GetCurrentSurvey(ResearchList *work) {
    u8 questions[QUESTION_COUNT];
    int i;
    void *survey = SurveySave_Get(GameData_GetSaveControl(ResearchList_GetGameData(work)));
    u8 index;

    for (i = 0; i < QUESTION_COUNT; i++) {
        questions[i] = SurveySave_GetQuestion(survey, i);
    }

    for (index = 0; index < SURVEY_COUNT; index++) {
        if (questions[0] == sListSurveyQuestions1[index] && questions[1] == sListSurveyQuestions2[index] &&
            questions[2] == sListSurveyQuestions3[index]) {
            return index;
        }
    }
    // Questions of no survey give the first, though some callers check for SURVEY_NONE. Returning SURVEY_NONE instead
    // would not fix it: ResearchList_SequenceDecide passes the result on to ResearchList_UnindentItem unchecked
    return 0;
}

// Makes the chosen survey the one being run
static void ResearchList_SetCurrentSurvey(ResearchList *work) {
    u8 index = ResearchList_GetSelected(work);
    void *survey = SurveySave_Get(GameData_GetSaveControl(ResearchList_GetGameData(work)));

    SurveySave_SetQuestion(survey, sListSurveyQuestions1[index], 0);
    SurveySave_SetQuestion(survey, sListSurveyQuestions2[index], 1);
    SurveySave_SetQuestion(survey, sListSurveyQuestions3[index], 2);
}

static void ResearchList_MoveButtonCursor(ResearchList *work, int dir) {
    work->buttonCursor = (work->buttonCursor + dir + BUTTON_COUNT) % BUTTON_COUNT;
}

static void ResearchList_SetButtonCursor(ResearchList *work, int pos) {
    work->buttonCursor = pos;
}

static void ResearchList_HighlightButton(ResearchList *work, u32 button) {
    BmpOam_ActorSetPaletteOffset(ResearchList_GetButtonBmpOam(work, button), 0);
}

static void ResearchList_UnhighlightButton(ResearchList *work, u32 button) {
    BmpOam_ActorSetPaletteOffset(ResearchList_GetButtonBmpOam(work, button), 1);
}

static void ResearchList_SetCursor(ResearchList *work, u8 pos) {
    work->cursor = pos;
}

static void ResearchList_SetCursorTarget(ResearchList *work, int dir) {
    u8 cursor = work->cursor;

    work->cursorTarget = (cursor + dir + ResearchList_GetSurveyCount(work)) % ResearchList_GetSurveyCount(work);
}

static void ResearchList_ShowCursor(ResearchList *work) {
    u8 cursor = work->cursor;

    GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_LIST, ResearchList_GetItemColumn(work, cursor),
                                       ResearchList_GetItemRow(work, cursor), 28, ITEM_ROWS, 10);
    GFL_BGSystemQueueScriptLoad(BG_MAIN_LIST);
    work->cursorShown = TRUE;
}

static void ResearchList_HideCursor(ResearchList *work) {
    u8 cursor = work->cursor;

    GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_LIST, ResearchList_GetItemColumn(work, cursor),
                                       ResearchList_GetItemRow(work, cursor), 28, ITEM_ROWS, 9);
    GFL_BGSystemQueueScriptLoad(BG_MAIN_LIST);
    work->cursorShown = FALSE;
}

// Moves a survey's tiles a tile to the left, as the survey being run is drawn
static void ResearchList_IndentItem(ResearchList *work, u8 index) {
    u16 *listScreen = GFL_BGSystemIsScriptHeapExists(BG_MAIN_LIST);
    u16 *textScreen = GFL_BGSystemIsScriptHeapExists(RESEARCH_RADAR_BG_MAIN_TEXT);
    int top;
    int i;
    int x;
    int src;
    int dst;

    for (i = 0; i < ITEM_ROWS; i++) {
        for (x = 0; x < 28; x++) {
            top = ResearchList_GetItemRow(work, index);
            src = (x + 2) + (top + i) * 32;
            dst = src - 1;
            listScreen[dst] = listScreen[src];
            textScreen[dst] = textScreen[src];
        }
    }

    top = ResearchList_GetItemRow(work, index);
    listScreen[top * 32 + 29] = listScreen[0];
    textScreen[top * 32 + 29] = textScreen[0];
    listScreen[(top + 1) * 32 + 29] = listScreen[0];
    textScreen[(top + 1) * 32 + 29] = textScreen[0];
    listScreen[(top + 2) * 32 + 29] = listScreen[0];
    textScreen[(top + 2) * 32 + 29] = textScreen[0];
    GFL_BGSystemQueueScriptLoad(BG_MAIN_LIST);
    GFL_BGSystemQueueScriptLoad(RESEARCH_RADAR_BG_MAIN_TEXT);
}

static void ResearchList_UnindentItem(ResearchList *work, u8 index) {
    u16 *listScreen = GFL_BGSystemIsScriptHeapExists(BG_MAIN_LIST);
    u16 *textScreen = GFL_BGSystemIsScriptHeapExists(RESEARCH_RADAR_BG_MAIN_TEXT);
    int top;
    int i;
    int x;
    int src;
    int dst;

    for (i = ITEM_ROWS - 1; i >= 0; i--) {
        for (x = 27; x >= 0; x--) {
            top = ResearchList_GetItemRow(work, index);
            src = (x + 1) + (top + i) * 32;
            dst = src + 1;
            listScreen[dst] = listScreen[src];
            textScreen[dst] = textScreen[src];
        }
    }

    top = ResearchList_GetItemRow(work, index);
    listScreen[top * 32 + 1] = listScreen[0];
    textScreen[top * 32 + 1] = textScreen[0];
    listScreen[(top + 1) * 32 + 1] = listScreen[0];
    textScreen[(top + 1) * 32 + 1] = textScreen[0];
    listScreen[(top + 2) * 32 + 1] = listScreen[0];
    textScreen[(top + 2) * 32 + 1] = textScreen[0];
    GFL_BGSystemQueueScriptLoad(BG_MAIN_LIST);
    GFL_BGSystemQueueScriptLoad(RESEARCH_RADAR_BG_MAIN_TEXT);
}

// The tile column of a survey in the list, a tile to the left for the survey being run
static u8 ResearchList_GetItemColumn(ResearchList *work, u8 index) {
    u8 x = 2;

    if (index == ResearchList_GetCurrentSurvey(work)) {
        x--;
    }
    return x;
}

static u8 ResearchList_GetItemRow(ResearchList *work, u8 index) {
    return index * ITEM_ROWS;
}

static int ResearchList_GetItemScreenX(ResearchList *work, u8 index) {
    int x = ResearchList_GetItemColumn(work, index) * 8;

    return x - GFL_BGSystemGetBGOffsetX2(BG_MAIN_LIST);
}

static int ResearchList_GetItemScreenTop(ResearchList *work, u8 index) {
    int y = ResearchList_GetItemRow(work, index) * 8;

    return y - ResearchList_GetBGScroll();
}

static int ResearchList_GetItemScreenBottom(ResearchList *work, u8 index) {
    int y = ResearchList_GetItemRow(work, index) * 8 + ITEM_HEIGHT - 1;

    return y - ResearchList_GetBGScroll();
}

// Shows the parts of the screen above and below the list, where it has been scrolled off its ends, without the list
static void ResearchList_UpdateWindow(ResearchList *work) {
    BOOL enable = FALSE;
    int top = ResearchList_GetItemScreenTop(work, 0);
    int bottom = ResearchList_GetItemScreenBottom(work, SURVEY_COUNT - 1);
    int x1, y1, x2, y2;

    if (top > 0) {
        enable = TRUE;
        x1 = 0;
        x2 = 240;
        y1 = 0;
        y2 = top - 1;
    } else if (bottom < 192) {
        enable = TRUE;
        x1 = 0;
        x2 = 240;
        y1 = bottom + 1;
        y2 = 192;
    }

    if (enable) {
        GX_SetVisibleWnd(GX_WNDMASK_W0);
        G2_SetWnd0Position(x1, y1, x2, y2);
        G2_SetWndOutsidePlane(GX_PLANEMASK_ALL, TRUE);
        G2_SetWnd0InsidePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_OBJ, TRUE);
    } else {
        GX_SetVisibleWnd(GX_WNDMASK_NONE);
    }
}

static void ResearchList_UpdateCurrentIcon(ResearchList *work) {
    int current = ResearchList_GetCurrentSurvey(work);
    CellActor *actor = ResearchList_GetActor(work, ACTOR_CURRENT);
    CellActorPosition pos;

    if (current == SURVEY_NONE) {
        CellActor_SetVisible(actor, FALSE);
        return;
    }

    pos.x = ResearchList_GetItemScreenX(work, current);
    pos.y = ResearchList_GetItemScreenTop(work, current) + 10;
    CellActor_SetSurfacePosition(actor, &pos, 0);
    CellActor_SetAutoAnim(actor, TRUE);
    CellActor_SetVisible(actor, TRUE);
}

static void ResearchList_PrintCursorSurvey(ResearchList *work) {
    ResearchList_PrintSurvey(work, work->cursor);
}

static void ResearchList_PrintSurvey(ResearchList *work, u8 index) {
    BGFont_PrintMessage(work->bgFonts[BG_FONT_NAME], sListSurveyNames[index]);
    BGFont_PrintMessage(work->bgFonts[BG_FONT_DESCRIPTION], sListSurveyDescriptions[index]);
    BGFont_PrintMessage(work->bgFonts[BG_FONT_QUESTION_1], sListQuestionMsgs[sListSurveyQuestions1[index]]);
    BGFont_PrintMessage(work->bgFonts[BG_FONT_QUESTION_2], sListQuestionMsgs[sListSurveyQuestions2[index]]);
    BGFont_PrintMessage(work->bgFonts[BG_FONT_QUESTION_3], sListQuestionMsgs[sListSurveyQuestions3[index]]);
}

static void ResearchList_HideSurvey(ResearchList *work) {
    BGFont_SetVisible(work->bgFonts[BG_FONT_NAME], FALSE);
    BGFont_SetVisible(work->bgFonts[BG_FONT_DESCRIPTION], FALSE);
    BGFont_SetVisible(work->bgFonts[BG_FONT_QUESTION_1], FALSE);
    BGFont_SetVisible(work->bgFonts[BG_FONT_QUESTION_2], FALSE);
    BGFont_SetVisible(work->bgFonts[BG_FONT_QUESTION_3], FALSE);
}

static void ResearchList_ShowSurvey(ResearchList *work) {
    BGFont_SetVisible(work->bgFonts[BG_FONT_NAME], TRUE);
    BGFont_SetVisible(work->bgFonts[BG_FONT_DESCRIPTION], TRUE);
    BGFont_SetVisible(work->bgFonts[BG_FONT_QUESTION_1], TRUE);
    BGFont_SetVisible(work->bgFonts[BG_FONT_QUESTION_2], TRUE);
    BGFont_SetVisible(work->bgFonts[BG_FONT_QUESTION_3], TRUE);
}

static void ResearchList_UpdateScrollBar(ResearchList *work) {
    CellActor *actor = ResearchList_GetActor(work, ACTOR_SCROLL_BAR);
    CellActorPosition pos;

    if (!ResearchList_CanScroll(work)) {
        CellActor_SetVisible(actor, FALSE);
        return;
    }

    pos.x = 248;
    pos.y = ResearchList_GetBarY(work);
    CellActor_SetSurfacePosition(actor, &pos, 0);
    CellActor_SetVisible(actor, TRUE);
}

static int ResearchList_GetBarY(ResearchList *work) {
    int scroll = ResearchList_GetBGScroll();
    int max = ResearchList_GetMaxBGScroll(work);
    f32 ratio;
    int y;

    scroll += VIEW_TOP;
    max += VIEW_TOP;
    ratio = (f32)scroll / (f32)max;
    y = ratio * (BAR_BOTTOM - BAR_TOP) + BAR_TOP;
    if (y < BAR_TOP) {
        y = BAR_TOP;
    }
    if (y > BAR_BOTTOM) {
        y = BAR_BOTTOM;
    }
    return y;
}

static int ResearchList_BarYToScroll(ResearchList *work, int y) {
    f32 ratio;
    int min;
    int max;

    if (y < BAR_TOP) {
        y = BAR_TOP;
    }
    if (y > BAR_BOTTOM) {
        y = BAR_BOTTOM;
    }

    ratio = (f32)(y - BAR_TOP) / (BAR_BOTTOM - BAR_TOP);
    min = 0;
    max = ResearchList_GetMaxBGScroll(work) + VIEW_TOP;
    return min + ratio * (max - min);
}

static void ResearchList_SlowDrag(ResearchList *work) {
    int speed = work->dragSpeed + work->dragAccel;

    if (work->dragSpeed * speed <= 0) {
        speed = 0;
    }
    work->dragSpeed = speed;
}

static BOOL ResearchList_IsDragging(ResearchList *work) {
    if (work->dragSpeed != 0) {
        return TRUE;
    }
    return FALSE;
}

static void ResearchList_SetDragSpeed(ResearchList *work) {
    work->dragSpeed = work->scrollY - work->previousScrollY;
}

static void ResearchList_ReleaseDrag(ResearchList *work) {
    work->dragSpeed *= 1.5;
    if (work->dragSpeed > DRAG_SPEED_MAX) {
        work->dragSpeed = DRAG_SPEED_MAX;
    } else if (work->dragSpeed < -DRAG_SPEED_MAX) {
        work->dragSpeed = -DRAG_SPEED_MAX;
    }
}

static void ResearchList_SetDragAccel(ResearchList *work) {
    if (work->dragSpeed < 0) {
        work->dragAccel = 1;
    } else {
        work->dragAccel = -1;
    }
}

static void ResearchList_StartScroll(ResearchList *work, int from, int to, int frames) {
    work->scrollFrom = from;
    work->scrollTo = to;
    work->scrollFrames = frames;
    work->scrollFrame = 0;
}

static void ResearchList_UpdateScroll(ResearchList *work) {
    work->scrollFrame++;
    ResearchList_SetScrollY(work, work->scrollFrom +
                                      (work->scrollTo - work->scrollFrom) * work->scrollFrame / work->scrollFrames);
}

static BOOL ResearchList_IsScrollEnd(ResearchList *work) {
    if (work->scrollFrames <= work->scrollFrame) {
        return TRUE;
    }
    return FALSE;
}

static void ResearchList_DragTo(ResearchList *work, int y) {
    if (y < 0) {
        y = 0;
    }
    if (ResearchList_GetListHeight(work) < y) {
        y = ResearchList_GetListHeight(work);
    }
    work->previousScrollY = work->scrollY;
    work->scrollY = y;
}

static void ResearchList_SetScrollY(ResearchList *work, int y) {
    work->previousScrollY = y;
    work->scrollY = y;
}

// Scrolls the view to scrollY when it is outside
static void ResearchList_ScrollToView(ResearchList *work) {
    int y = work->scrollY;
    int top = ResearchList_GetViewTop();
    int bottom = ResearchList_GetViewBottom();
    int bgY;

    if (y < top) {
        bgY = y - VIEW_TOP;
        GFL_BGSystemMoveBGRequest(BG_MAIN_LIST, BG_MOVE_SET_Y, bgY);
        GFL_BGSystemMoveBGRequest(RESEARCH_RADAR_BG_MAIN_TEXT, BG_MOVE_SET_Y, bgY);
    } else if (bottom < y) {
        bgY = y - VIEW_BOTTOM;
        GFL_BGSystemMoveBGRequest(BG_MAIN_LIST, BG_MOVE_SET_Y, bgY);
        GFL_BGSystemMoveBGRequest(RESEARCH_RADAR_BG_MAIN_TEXT, BG_MOVE_SET_Y, bgY);
    }
}

static void ResearchList_ScrollToDrag(ResearchList *work) {
    int y = work->scrollY - VIEW_TOP;

    if (y < -VIEW_TOP) {
        y = -VIEW_TOP;
    }
    if (ResearchList_GetMaxBGScroll(work) < y) {
        y = ResearchList_GetMaxBGScroll(work);
    }
    ResearchList_SetBGScroll(y);
}

static int ResearchList_GetBGScroll(void) {
    return GFL_BGSystemGetBGOffsetY(BG_MAIN_LIST);
}

static void ResearchList_SetBGScroll(int y) {
    GFL_BGSystemMoveBG(BG_MAIN_LIST, BG_MOVE_SET_Y, y);
    GFL_BGSystemMoveBG(RESEARCH_RADAR_BG_MAIN_TEXT, BG_MOVE_SET_Y, y);
}

static int ResearchList_GetViewTop(void) {
    return ResearchList_GetBGScroll() + VIEW_TOP;
}

static int ResearchList_GetViewBottom(void) {
    return ResearchList_GetBGScroll() + VIEW_BOTTOM;
}

static int ResearchList_GetItemAt(int y) {
    return y / ITEM_HEIGHT;
}

static int ResearchList_GetItemTop(int index) {
    return index * ITEM_HEIGHT;
}

static int ResearchList_GetItemBottom(int index) {
    return ResearchList_GetItemTop(index) + ITEM_HEIGHT - 1;
}

static int ResearchList_GetMaxBGScroll(ResearchList *work) {
    return ResearchList_GetSurveyCount(work) * ITEM_HEIGHT - VIEW_BOTTOM;
}

static int ResearchList_GetListHeight(ResearchList *work) {
    return ResearchList_GetMaxBGScroll(work) + VIEW_BOTTOM;
}

static BOOL ResearchList_CanScroll(ResearchList *work) {
    if (ResearchList_GetSurveyCount(work) * ITEM_HEIGHT > VIEW_BOTTOM - VIEW_TOP) {
        return TRUE;
    }
    return FALSE;
}

// Moves the surveys' touch rectangles with the list, clipped at the screen's top and left
static void ResearchList_UpdateListRects(ResearchList *work) {
    int i;

    for (i = 0; i <= SURVEY_COUNT - 1; i++) {
        int x = ResearchList_GetItemScreenX(work, i);
        int y = ResearchList_GetItemScreenTop(work, i);
        int left = x;
        int right;
        int top;
        int bottom;

        if (x < 0) {
            left = 0;
        }
        right = x + 216;
        if (right < 0) {
            right = 0;
        }
        top = y;
        if (y < 0) {
            top = 0;
        }
        bottom = y + ITEM_HEIGHT;
        if (bottom < 0) {
            bottom = 0;
        }
        work->listRects[i].left = left;
        work->listRects[i].right = right;
        work->listRects[i].top = top;
        work->listRects[i].bottom = bottom;
    }
}

static void ResearchList_FadeIn(void) {
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
}

static void ResearchList_FadeOut(void) {
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
}

static BOOL ResearchList_IsFadeDone(void) {
    if (!GFL_FadeIsRunning()) {
        return TRUE;
    }
    return FALSE;
}

// Darkens the main engine's BG palettes but the list's and its cursor's, and its OBJ palettes but the question's and
// the icon of the survey being run, unless that is the one chosen
static void ResearchList_Darken(ResearchList *work) {
    u16 objMask;

    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 0xbbff, 2, 0, 10, 0, work->tcbManager);
    if (ResearchList_GetCurrentSurvey(work) == ResearchList_GetSelected(work)) {
        objMask = 0xcf;
    } else {
        objMask = 0x4cf;
    }
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, objMask, 2, 0, 10, 0, work->tcbManager);
    work->darkened = TRUE;
}

static void ResearchList_Brighten(ResearchList *work) {
    u16 objMask;

    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 0xbbff, 2, 10, 0, 0, work->tcbManager);
    if (ResearchList_GetCurrentSurvey(work) == ResearchList_GetSelected(work)) {
        objMask = 0xcf;
    } else {
        objMask = 0x4cf;
    }
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, objMask, 2, 10, 0, 0, work->tcbManager);
    work->darkened = FALSE;
}

static void ResearchList_BrightenCurrentIcon(ResearchList *work) {
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 0x400, 0, 10, 0, 0, work->tcbManager);
}

static BOOL ResearchList_IsPaletteFadeDone(ResearchList *work) {
    if (!PaletteFade_GetActiveMask(work->paletteFade)) {
        return TRUE;
    }
    return FALSE;
}

static void ResearchList_StartCommonPaletteAnim(ResearchList *work, u32 index) {
    ResearchCommon_StartPaletteAnim(work->common, index);
}

static void ResearchList_StartPaletteAnim(ResearchList *work, u32 index) {
    PaletteAnim_Start(work->animes[index], sListPaletteAnimes[index].mode, sListPaletteAnimes[index].color);
}

static void ResearchList_StopPaletteAnim(ResearchList *work, u32 index) {
    PaletteAnim_Stop(work->animes[index]);
}

static BOOL ResearchList_IsPaletteAnimEnd(ResearchList *work, u32 index) {
    if (!PaletteAnim_IsActive(work->animes[index])) {
        return TRUE;
    }
    return FALSE;
}

static void ResearchList_UpdatePaletteAnimes(ResearchList *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Update(work->animes[i]);
    }
}

static void ResearchList_UpdateCommonPaletteAnim(ResearchList *work) {
    ResearchCommon_UpdatePaletteAnim(work->common);
}

static u32 ResearchList_GetKeyRepeatFrames(ResearchList *work) {
    return work->keyRepeatFrames;
}

static void ResearchList_CountKeyRepeat(ResearchList *work) {
    work->keyRepeatFrames++;
}

static void ResearchList_ResetKeyRepeat(ResearchList *work) {
    work->keyRepeatFrames = 0;
}

static void ResearchList_VBlank(TCB *tcb, void *data) {
    ResearchList *work = data;

    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    PaletteFade_Transfer(work->paletteFade);
}

static GameData *ResearchList_GetGameData(ResearchList *work) {
    return ResearchCommon_GetGameData(work->common);
}

static void ResearchList_SetHeapID(ResearchList *work, HeapID heapId) {
    work->heapId = heapId;
}

static void ResearchList_SetCommon(ResearchList *work, ResearchCommon *common) {
    work->common = common;
}

static ResearchCommon *ResearchList_GetCommon(ResearchList *work) {
    return work->common;
}

static void ResearchList_SetRecovery(ResearchList *work, ResearchListRecovery *recovery) {
    work->recovery = recovery;
}

// Puts the list back where it was when another screen was shown
static void ResearchList_LoadRecovery(ResearchList *work) {
    int bgScroll;
    int scrollY;

    if (work->recovery != NULL) {
        bgScroll = ResearchListRecovery_GetBGScroll(work->recovery);
        if (bgScroll < -VIEW_TOP) {
            bgScroll = -VIEW_TOP;
        }
        if (bgScroll > MAX_BG_SCROLL) {
            bgScroll = MAX_BG_SCROLL;
        }
        ResearchList_SetBGScroll(bgScroll);

        scrollY = ResearchListRecovery_GetScrollY(work->recovery);
        if (scrollY < 0) {
            scrollY = 0;
        }
        if (scrollY > SURVEY_COUNT * ITEM_HEIGHT) {
            scrollY = SURVEY_COUNT * ITEM_HEIGHT;
        }
        work->scrollY = scrollY;
        work->cursor = ResearchListRecovery_GetCursor(work->recovery);
    }
}

static void ResearchList_SaveRecovery(ResearchList *work) {
    int bgScroll;
    int scrollY;

    if (work->recovery != NULL) {
        bgScroll = ResearchList_GetBGScroll();
        if (bgScroll < -VIEW_TOP) {
            bgScroll = -VIEW_TOP;
        }
        if (bgScroll > MAX_BG_SCROLL) {
            bgScroll = MAX_BG_SCROLL;
        }
        ResearchListRecovery_SetBGScroll(work->recovery, bgScroll);

        scrollY = work->scrollY;
        if (scrollY < 0) {
            scrollY = 0;
        }
        if (scrollY > SURVEY_COUNT * ITEM_HEIGHT) {
            scrollY = SURVEY_COUNT * ITEM_HEIGHT;
        }
        ResearchListRecovery_SetScrollY(work->recovery, scrollY);
        ResearchListRecovery_SetCursor(work->recovery, work->cursor);
    }
}

static BOOL ResearchList_IsForceExit(ResearchList *work) {
    return ResearchCommon_IsForceExit(ResearchList_GetCommon(work));
}

static u8 ResearchList_GetSurveyCount(ResearchList *work) {
    return work->surveyCount;
}

static u8 ResearchList_GetSelected(ResearchList *work) {
    return work->selected;
}

static void ResearchList_SetSelected(ResearchList *work, u8 index) {
    work->selected = index;
}

static BOOL ResearchList_IsSurvey(ResearchList *work, u8 index) {
    if (index < ResearchList_GetSurveyCount(work)) {
        return TRUE;
    }
    return FALSE;
}

static u32 ResearchList_GetObjResource(ResearchList *work, u32 index) {
    return work->objResource[index];
}

static CellActorUnit *ResearchList_GetUnit(ResearchList *work, u32 index) {
    return work->units[index];
}

static CellActor *ResearchList_GetActor(ResearchList *work, u32 index) {
    return work->actors[index];
}

static void ResearchList_SetBmpOamVisible(ResearchList *work, u32 index, BOOL visible) {
    BmpOam_ActorSetDrawEnable(work->bmpOamActors[index], visible);
}

static BmpOamActor *ResearchList_GetButtonBmpOam(ResearchList *work, u32 button) {
    return work->bmpOamActors[sListButtonBmpOams[button]];
}

static ResearchList *ResearchList_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(ResearchList), FALSE, "research_list.c", 3780);
}

static void ResearchList_InitWork(ResearchList *work) {
    work->recovery = NULL;
    work->seq = SEQUENCE_SETUP;
    work->seqFrames = 0;
    work->sequenceDone = FALSE;
    work->waitFrames = 15;
    work->cursor = 0;
    work->cursorTarget = 0;
    work->surveyCount = 0;
    work->buttonCursor = BUTTON_YES;
    work->selected = SURVEY_NONE;
    work->tcbManager = GFL_VBlankGetTCBManager();
    work->scrollY = 0;
    work->previousScrollY = 0;
    work->scrollFrom = 0;
    work->scrollTo = 0;
    work->scrollFrames = 0;
    work->scrollFrame = 0;
    work->darkened = FALSE;
    work->cursorShown = FALSE;
    work->next = RESEARCH_LIST_NEXT_TOP;
    work->isEnd = FALSE;
    work->vblankTask = NULL;
    ResearchList_ClearQueue(work);
    ResearchList_ClearMessageData(work);
    ResearchList_ClearFont(work);
    ResearchList_ClearBGFonts(work);
    ResearchList_ClearUnits(work);
    ResearchList_ClearActors(work);
    ResearchList_ClearObjResource(work);
    ResearchList_ClearPaletteFade(work);
    ResearchList_ClearBitmaps(work);
    ResearchList_ClearPaletteAnimes(work);
}

static void ResearchList_Free(ResearchList *work) {
    GFL_HeapFree(work);
}

static void ResearchList_CountSurveys(ResearchList *work) {
    EventWork *eventWork = GameData_GetEventWork(ResearchList_GetGameData(work));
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
    work->surveyCount = count;
}

static void ResearchList_CreateFont(ResearchList *work) {
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
}

static void ResearchList_ClearFont(ResearchList *work) {
    work->font = NULL;
}

static void ResearchList_DeleteFont(ResearchList *work) {
    GFL_FontFree(work->font);
}

static void ResearchList_LoadMessageData(ResearchList *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        work->messageData[i] =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, sListMessageFiles[i], work->heapId);
    }
}

static void ResearchList_ClearMessageData(ResearchList *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        work->messageData[i] = NULL;
    }
}

static void ResearchList_FreeMessageData(ResearchList *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        GFL_MessageDataFree(work->messageData[i]);
    }
}

static void ResearchList_CreateQueue(ResearchList *work) {
    work->queue = Queue_Create(10, work->heapId);
}

static void ResearchList_ClearQueue(ResearchList *work) {
    work->queue = NULL;
}

static void ResearchList_DeleteQueue(ResearchList *work) {
    Queue_Delete(work->queue);
}

static void ResearchList_InitTouchRects(ResearchList *work) {
    int i;

    for (i = 0; i < BUTTON_RECT_COUNT; i++) {
        work->buttonRects[i].left = sListButtonRects[i].left;
        work->buttonRects[i].right = sListButtonRects[i].right;
        work->buttonRects[i].top = sListButtonRects[i].top;
        work->buttonRects[i].bottom = sListButtonRects[i].bottom;
    }
    for (i = 0; i < LIST_RECT_COUNT; i++) {
        work->listRects[i].left = sListItemRects[i].left;
        work->listRects[i].right = sListItemRects[i].right;
        work->listRects[i].top = sListItemRects[i].top;
        work->listRects[i].bottom = sListItemRects[i].bottom;
    }
    for (i = 0; i < SCROLL_RECT_COUNT; i++) {
        work->scrollRects[i].left = sListScrollRects[i].left;
        work->scrollRects[i].right = sListScrollRects[i].right;
        work->scrollRects[i].top = sListScrollRects[i].top;
        work->scrollRects[i].bottom = sListScrollRects[i].bottom;
    }
}

static void ResearchList_InitBG(ResearchList *work) {
    GFL_BGSystemSetLCDConfig(&sListLCDConfig);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_SUB_TITLE, &sListBGSubTitle, BGMODE_TEXT);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_SUB_TEXT, &sListBGSubText, BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_MAIN_FRAME, &sListBGMainFrame, BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_MAIN_LIST, &sListBGMainList, BGMODE_TEXT);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_MAIN_TEXT, &sListBGMainText, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_SUB_BACK, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_SUB_PATTERN, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_SUB_TITLE, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_SUB_TEXT, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_MAIN_FRAME, TRUE);
    GFL_BGSystemSetBGEnabled(BG_MAIN_FRAME, TRUE);
    GFL_BGSystemSetBGEnabled(BG_MAIN_LIST, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_MAIN_TEXT, TRUE);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 16, 5);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG1, 16, 5);
    BmpWindow_InitAllocator(work->heapId);
}

static void ResearchList_ExitBG(ResearchList *work) {
    BmpWindow_FreeAllocator();
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_MAIN_TEXT);
    GFL_BGSystemReleaseBG(BG_MAIN_LIST);
    GFL_BGSystemReleaseBG(BG_MAIN_FRAME);
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_SUB_TEXT);
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_SUB_TITLE);
}

static void ResearchList_LoadSubBG(ResearchList *work) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, HEAPID_TAIL(work->heapId));
    void *file = GFL_ArcToolReadHeapNew(handle, 13, work->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(RESEARCH_RADAR_BG_SUB_TITLE, screen->rawData, 0, 0, 32, 24);
    GFL_BGSystemQueueScriptLoad(RESEARCH_RADAR_BG_SUB_TITLE);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchList_UnloadSubBG(ResearchList *work) {
}

static void ResearchList_InitSubText(ResearchList *work) {
    GFL_BGSystemFillChar(RESEARCH_RADAR_BG_SUB_TEXT, 0, 1, 0);
    GFL_BGSystemClearScript(RESEARCH_RADAR_BG_SUB_TEXT);
}

static void ResearchList_ExitSubText(ResearchList *work) {
    GFL_BGSystemFreeFilledChar(RESEARCH_RADAR_BG_SUB_TEXT, 1, 0);
}

static void ResearchList_LoadFrameBG(ResearchList *work) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, HEAPID_TAIL(work->heapId));
    void *file = GFL_ArcToolReadHeapNew(handle, 3, work->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(BG_MAIN_FRAME, screen->rawData, 0, 0, 32, 24);
    GFL_BGSystemQueueScriptLoad(BG_MAIN_FRAME);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchList_UnloadFrameBG(ResearchList *work) {
}

// Loads the rows of the list's screen for the surveys that are unlocked
static void ResearchList_LoadListBG(ResearchList *work) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, HEAPID_TAIL(work->heapId));
    int rows = ResearchList_GetSurveyCount(work) * ITEM_ROWS;
    void *file = GFL_ArcToolReadHeapNew(handle, 5, work->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(BG_MAIN_LIST, screen->rawData, 0, 0, 32, rows);
    GFL_BGSystemQueueScriptLoad(BG_MAIN_LIST);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchList_UnloadListBG(ResearchList *work) {
}

static void ResearchList_InitMainText(ResearchList *work) {
    GFL_BGSystemFillChar(RESEARCH_RADAR_BG_MAIN_TEXT, 0, 1, 0);
    GFL_BGSystemClearScript(RESEARCH_RADAR_BG_MAIN_TEXT);
}

static void ResearchList_ExitMainText(ResearchList *work) {
    GFL_BGSystemFreeFilledChar(RESEARCH_RADAR_BG_MAIN_TEXT, 1, 0);
}

static void ResearchList_CreateBGFonts(ResearchList *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        BGFontSetup setup;

        setup.window.bg = sListBGFonts[i].window.bg;
        setup.window.x = sListBGFonts[i].window.x;
        setup.window.y = sListBGFonts[i].window.y;
        setup.window.width = sListBGFonts[i].window.width;
        setup.window.height = sListBGFonts[i].window.height;
        setup.window.textX = sListBGFonts[i].window.textX;
        setup.window.textY = sListBGFonts[i].window.textY;
        setup.window.palette = sListBGFonts[i].window.palette;
        setup.window.letterColor = sListBGFonts[i].window.letterColor;
        setup.window.shadowColor = sListBGFonts[i].window.shadowColor;
        setup.window.backColor = sListBGFonts[i].window.backColor;
        setup.centered = sListBGFonts[i].centered;
        work->bgFonts[i] =
            BGFont_Create(&setup, work->font, work->messageData[sListBGFonts[i].messageDataIndex], work->heapId);
        BGFont_PrintMessage(work->bgFonts[i], sListBGFonts[i].stringId);
    }

    for (i = 0; i < ResearchList_GetSurveyCount(work); i++) {
        BGFontSetup setup;

        setup.window.bg = sListItemFonts[i].window.bg;
        setup.window.x = sListItemFonts[i].window.x;
        setup.window.y = sListItemFonts[i].window.y;
        setup.window.width = sListItemFonts[i].window.width;
        setup.window.height = sListItemFonts[i].window.height;
        setup.window.textX = sListItemFonts[i].window.textX;
        setup.window.textY = sListItemFonts[i].window.textY;
        setup.window.palette = sListItemFonts[i].window.palette;
        setup.window.letterColor = sListItemFonts[i].window.letterColor;
        setup.window.shadowColor = sListItemFonts[i].window.shadowColor;
        setup.window.backColor = sListItemFonts[i].window.backColor;
        setup.centered = sListItemFonts[i].centered;
        work->itemFonts[i] =
            BGFont_Create(&setup, work->font, work->messageData[sListItemFonts[i].messageDataIndex], work->heapId);
        BGFont_PrintMessage(work->itemFonts[i], sListItemFonts[i].stringId);
    }
}

static void ResearchList_ClearBGFonts(ResearchList *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        work->bgFonts[i] = NULL;
    }
    for (i = 0; i < SURVEY_COUNT; i++) {
        work->itemFonts[i] = NULL;
    }
}

static void ResearchList_DeleteBGFonts(ResearchList *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        BGFont_Delete(work->bgFonts[i]);
        work->bgFonts[i] = NULL;
    }
    for (i = 0; i < ResearchList_GetSurveyCount(work); i++) {
        BGFont_Delete(work->itemFonts[i]);
        work->itemFonts[i] = NULL;
    }
}

static void ResearchList_ClearObjResource(ResearchList *work) {
    int i;

    for (i = 0; i < OBJ_RESOURCE_COUNT; i++) {
        work->objResource[i] = 0;
    }
}

static void ResearchList_LoadSubObjResource(ResearchList *work) {
    HeapID heapId = work->heapId;
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, HEAPID_TAIL(heapId));
    u32 chars = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
    u32 palette = CellActorSystem_LoadPltt(handle, 16, CELL_ACTOR_VRAM_SUB, 0, heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(handle, 14, 17, heapId);

    work->objResource[OBJ_RESOURCE_SUB_CHARS] = chars;
    work->objResource[OBJ_RESOURCE_SUB_PALETTE] = palette;
    work->objResource[OBJ_RESOURCE_SUB_CELL_ANIMS] = cellAnims;
    GFL_ArcToolFree(handle);
}

static void ResearchList_FreeSubObjResource(ResearchList *work) {
    CellActorSystem_FreeChars(work->objResource[OBJ_RESOURCE_SUB_CHARS]);
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_SUB_PALETTE]);
    CellActorSystem_FreeCellAnims(work->objResource[OBJ_RESOURCE_SUB_CELL_ANIMS]);
}

static void ResearchList_LoadMainObjResource(ResearchList *work) {
    HeapID heapId = work->heapId;
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, HEAPID_TAIL(heapId));
    u32 chars = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    u32 palette = CellActorSystem_LoadPlttRange(handle, 16, CELL_ACTOR_VRAM_MAIN, 0xc0, 0, 5, heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(handle, 14, 17, heapId);
    ArcTool *commonHandle;
    u32 buttonPalette;

    GFL_ArcToolFree(handle);

    commonHandle = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, heapId);
    buttonPalette = CellActorSystem_LoadPlttRange(commonHandle, 31, CELL_ACTOR_VRAM_MAIN, 0x80, 0, 2, heapId);
    GFL_ArcToolFree(commonHandle);

    work->objResource[OBJ_RESOURCE_MAIN_CHARS] = chars;
    work->objResource[OBJ_RESOURCE_MAIN_PALETTE] = palette;
    work->objResource[OBJ_RESOURCE_MAIN_CELL_ANIMS] = cellAnims;
    work->objResource[OBJ_RESOURCE_BUTTON_PALETTE] = buttonPalette;
}

static void ResearchList_FreeMainObjResource(ResearchList *work) {
    CellActorSystem_FreeChars(work->objResource[OBJ_RESOURCE_MAIN_CHARS]);
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_MAIN_PALETTE]);
    CellActorSystem_FreeCellAnims(work->objResource[OBJ_RESOURCE_MAIN_CELL_ANIMS]);
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_BUTTON_PALETTE]);
}

static void ResearchList_ClearUnits(ResearchList *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        work->units[i] = NULL;
    }
}

static void ResearchList_CreateUnits(ResearchList *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        work->units[i] = CellActorUnit_Create(sListUnitCounts[i], sListUnitPriorities[i], work->heapId);
    }
}

static void ResearchList_DeleteUnits(ResearchList *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        CellActorUnit_Delete(work->units[i]);
    }
}

static void ResearchList_ClearActors(ResearchList *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        work->actors[i] = NULL;
    }
}

static void ResearchList_CreateActors(ResearchList *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        const ResearchActorSetup *entry = &sListActors[i];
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
        unit = ResearchList_GetUnit(work, entry->unit);
        chars = ResearchList_GetObjResource(work, entry->chars);
        palette = ResearchList_GetObjResource(work, entry->palette);
        cellAnims = ResearchList_GetObjResource(work, entry->cellAnims);
        work->actors[i] = CellActor_Create(unit, chars, palette, cellAnims, &setup, entry->surface, work->heapId);
        CellActor_SetVisible(work->actors[i], FALSE);
    }
}

static void ResearchList_DeleteActors(ResearchList *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
}

static void ResearchList_ClearBitmaps(ResearchList *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        work->bitmaps[i] = NULL;
    }
}

static void ResearchList_CreateBitmaps(ResearchList *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        work->bitmaps[i] =
            GFL_BitmapCreate(sListBitmaps[i].width, sListBitmaps[i].height, sListBitmaps[i].tileSize, work->heapId);
    }
}

static void ResearchList_DrawBitmaps(ResearchList *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        const BitmapEntry *entry = &sListBitmaps[i];

        if (entry->hasBase) {
            GFLBitmap *base = GFL_G2DIOLoadBitmap(entry->arcId, entry->fileId, FALSE, work->heapId);
            u16 color;
            StringBuf *str;

            GFL_BitmapCopyArea(base, work->bitmaps[i], 0, 0, 0, 0, entry->width * 8, entry->height * 8,
                               entry->backColor);
            color = PRINT_COLOR(entry->letterColor, entry->shadowColor, entry->backColor);
            str = GFL_MessageDataLoadStringBufferNew(work->messageData[entry->messageDataIndex], entry->stringId);
            GFL_TextRendererDrawToBitmapEx(work->bitmaps[i], entry->textX, entry->textY, str, work->font, color);
            GFL_HeapFree(str);
            GFL_BitmapFree(base);
        }
    }
}

// Draws the Yes button from the tiles of the apps' button, 3 by 3 of them for its corners, edges and middle
static void ResearchList_DrawYesButton(ResearchList *work) {
    int tiles[3][10] = {
        { 0, 1, 1, 1, 1, 1, 1, 1, 1, 2 },
        { 3, 4, 4, 4, 4, 4, 4, 4, 4, 5 },
        { 6, 7, 7, 7, 7, 7, 7, 7, 7, 8 },
    };
    const BitmapEntry *entry = &sListBitmaps[BMP_YES];
    int x, y;
    GFLBitmap *base;
    u16 color;
    StringBuf *str;

    base = GFL_G2DIOLoadBitmap(entry->arcId, entry->fileId, FALSE, work->heapId);
    for (y = 0; y < 3; y++) {
        for (x = 0; x < 10; x++) {
            GFL_BitmapCopyArea(base, work->bitmaps[BMP_YES], tiles[y][x] % 3 * 8, tiles[y][x] / 3 * 8, x * 8, y * 8, 8,
                               8, 0);
        }
    }
    GFL_BitmapFree(base);

    color = PRINT_COLOR(entry->letterColor, entry->shadowColor, entry->backColor);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData[entry->messageDataIndex], entry->stringId);
    GFL_TextRendererDrawToBitmapEx(work->bitmaps[BMP_YES], entry->textX, entry->textY, str, work->font, color);
    GFL_HeapFree(str);
}

static void ResearchList_DrawNoButton(ResearchList *work) {
    int tiles[3][10] = {
        { 0, 1, 1, 1, 1, 1, 1, 1, 1, 2 },
        { 3, 4, 4, 4, 4, 4, 4, 4, 4, 5 },
        { 6, 7, 7, 7, 7, 7, 7, 7, 7, 8 },
    };
    const BitmapEntry *entry = &sListBitmaps[BMP_NUMBER];
    int x, y;
    GFLBitmap *base;
    u16 color;
    StringBuf *str;

    base = GFL_G2DIOLoadBitmap(entry->arcId, entry->fileId, FALSE, work->heapId);
    for (y = 0; y < 3; y++) {
        for (x = 0; x < 10; x++) {
            GFL_BitmapCopyArea(base, work->bitmaps[BMP_NUMBER], tiles[y][x] % 3 * 8, tiles[y][x] / 3 * 8, x * 8, y * 8,
                               8, 8, 0);
        }
    }
    GFL_BitmapFree(base);

    color = PRINT_COLOR(entry->letterColor, entry->shadowColor, entry->backColor);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData[entry->messageDataIndex], entry->stringId);
    GFL_TextRendererDrawToBitmapEx(work->bitmaps[BMP_NUMBER], entry->textX, entry->textY, str, work->font, color);
    GFL_HeapFree(str);
}

static void ResearchList_FreeBitmaps(ResearchList *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        GFL_BitmapFree(work->bitmaps[i]);
    }
}

static void ResearchList_CreateBmpOam(ResearchList *work) {
    work->bmpOamSystem = BmpOam_Init(work->heapId, work->units[UNIT_BMP_OAM]);
}

static void ResearchList_DeleteBmpOam(ResearchList *work) {
    BmpOam_Exit(work->bmpOamSystem);
}

static void ResearchList_CreateBmpOamActors(ResearchList *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        BmpOamActorSetup setup;

        setup.bitmap = work->bitmaps[i];
        setup.x = sListBmpOams[i].x;
        setup.y = sListBmpOams[i].y;
        setup.palette = ResearchList_GetObjResource(work, sListBmpOams[i].palette);
        setup.paletteOffset = sListBmpOams[i].paletteOffset;
        setup.priority = sListBmpOams[i].priority;
        setup.bgPriority = sListBmpOams[i].bgPriority;
        setup.surface = sListBmpOams[i].surface;
        setup.vramType = sListBmpOams[i].vramType;
        work->bmpOamActors[i] = BmpOam_ActorAdd(work->bmpOamSystem, &setup);
        BmpOam_ActorSetDrawEnable(work->bmpOamActors[i], FALSE);
        BmpOam_ActorBmpTrans(work->bmpOamActors[i]);
    }
}

static void ResearchList_DeleteBmpOamActors(ResearchList *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        BmpOam_ActorDel(work->bmpOamActors[i]);
    }
}

static void ResearchList_ClearPaletteFade(ResearchList *work) {
    work->paletteFade = NULL;
}

static void ResearchList_CreatePaletteFade(ResearchList *work) {
    work->paletteFade = PaletteFade_Create(work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG, 0x200, work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0x200, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_MAIN_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_MAIN_OBJ, 0, 0x200);
}

static void ResearchList_DeletePaletteFade(ResearchList *work) {
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_Free(work->paletteFade);
}

static void ResearchList_CreatePaletteAnimes(ResearchList *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        work->animes[i] = PaletteAnim_Create(work->heapId);
    }
}

static void ResearchList_ClearPaletteAnimes(ResearchList *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        work->animes[i] = NULL;
    }
}

static void ResearchList_DeletePaletteAnimes(ResearchList *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Delete(work->animes[i]);
    }
}

static void ResearchList_SetupPaletteAnimes(ResearchList *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Setup(work->animes[i], sListPaletteAnimes[i].dst, sListPaletteAnimes[i].src,
                          sListPaletteAnimes[i].count);
    }
}

static void ResearchList_RestorePalettes(ResearchList *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Restore(work->animes[i]);
    }
}

static void ResearchList_ShowCenterActor(ResearchList *work) {
    CellActor *actor = ResearchList_GetActor(work, ACTOR_CENTER);
    CellActorPosition pos;

    pos.x = 128;
    pos.y = 96;
    CellActor_SetSurfacePosition(actor, &pos, 0);
    CellActor_SetVisible(actor, TRUE);
}

static void ResearchList_ShowCommIcon(ResearchList *work) {
    GFL_NetSetIconScreen(TRUE, work->heapId);
}

static void ResearchList_SetVBlank(ResearchList *work) {
    work->vblankTask = GFL_VBlankTCBAdd(ResearchList_VBlank, work, 0);
}

static void ResearchList_ResetVBlank(ResearchList *work) {
    GFL_TCBRemove(work->vblankTask);
    work->vblankTask = NULL;
}
