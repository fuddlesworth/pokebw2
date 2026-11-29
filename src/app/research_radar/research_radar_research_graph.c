// The ROM names this file research_graph.c.
#include "types.h"
#include "app/research_radar/research_radar_arrow.h"
#include "app/research_radar/research_radar_bg_font.h"
#include "app/research_radar/research_radar_circle_graph.h"
#include "app/research_radar/research_radar_palette_anim.h"
#include "app/research_radar/research_radar_percentage.h"
#include "app/research_radar/research_radar_queue.h"
#include "app/research_radar/research_radar_research_common.h"
#include "app/research_radar/research_radar_research_data.h"
#include "app/research_radar/research_radar_research_graph.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "field/event/event_survey.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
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
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The Research Radar's graph of the survey being run: a circle graph of the answers to each of its three questions,
// today's or in all, with the answer chosen pointed at by an arrow, and the player's own answer marked. The results are
// hidden until the player opens them, and they are updated when new ones come in by beacon. The screen is used by touch
// or with a cursor, which moves between the question, the answer, the player's answer, the count and the button that
// opens the results

// The sequences of the screen, which run one after another from a queue
enum {
    SEQUENCE_SETUP,
    // Restarts the beacon communication, which brings in new results
    SEQUENCE_RESTART_COMM,
    SEQUENCE_TOUCH,
    SEQUENCE_CURSOR,
    // Shows the results for the first time, growing the graph
    SEQUENCE_OPEN,
    // Shows the percentages of the answers one after another
    SEQUENCE_SHOW_PERCENTAGES,
    // Flashes the screen white and back
    SEQUENCE_FLASH_IN,
    SEQUENCE_FLASH_OUT,
    // Shows the results updated by new ones, growing the new graph over the old one
    SEQUENCE_UPDATE_TOUCH,
    SEQUENCE_UPDATE_CURSOR,
    SEQUENCE_FADE_OUT,
    SEQUENCE_WAIT,
    SEQUENCE_TEARDOWN,
    SEQUENCE_END,
};

// The BGs: the graph on the main engine's BG 0, in 3D, its frame on BG 2 and its text on BG 3, and the sub engine's
// title on BG 6 and its text on BG 7, in front of the proc's BGs
#define BG_MAIN_3D 0
#define BG_MAIN_GRAPH 2

// The palettes of the graph's BG for the areas of the cursor, and for the one the cursor is on
#define BG_PALETTE_NORMAL 6
#define BG_PALETTE_CURSOR 10

// The objects' resources: the main engine's, the palette of the button, which comes from the graphics the apps share,
// and the sub engine's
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

// The units: the actors', the bitmaps' and the percentages'
enum {
    UNIT_ACTORS = 1,
    UNIT_BMP_OAM,
    UNIT_PERCENTAGES,
    UNIT_COUNT,
};

// The actors: the arrows on either side of the cursor, and the mark of the player's answer in the graph, with the one
// that explains it
enum {
    ACTOR_LEFT,
    ACTOR_RIGHT,
    ACTOR_LEGEND,
    ACTOR_MARKER,
    ACTOR_COUNT,
};

// The bitmaps shown as actors: the message shown while the graph grows, and the button that opens the results
enum {
    BMP_MESSAGE,
    BMP_BUTTON,
    BMP_COUNT,
};

// The texts: the sub screen's title, survey and question, and the main screen's question, answer, player's answer,
// count of people, the message that nobody has answered, and the one that the results are being updated
enum {
    BG_FONT_TITLE,
    BG_FONT_SURVEY,
    BG_FONT_QUESTION,
    BG_FONT_QUESTION_TITLE,
    BG_FONT_ANSWER,
    BG_FONT_PLAYER_ANSWER,
    BG_FONT_TOTAL,
    BG_FONT_NO_ANSWERS,
    BG_FONT_UPDATING,
    BG_FONT_COUNT,
};

// The palette animations: the cursor, a cursor move and the button pressed, the cursor on the button and moved to
// it, the button disabled and enabled, and the frame
enum {
    ANIM_CURSOR,
    ANIM_MOVE,
    ANIM_DECIDE,
    ANIM_BUTTON_CURSOR,
    ANIM_BUTTON_MOVE,
    ANIM_BUTTON_DISABLE,
    ANIM_BUTTON_ENABLE,
    ANIM_FRAME,
    ANIM_COUNT,
};

// The places of the cursor, in its order
enum {
    CURSOR_QUESTION,
    CURSOR_ANSWER,
    CURSOR_PLAYER_ANSWER,
    CURSOR_MODE,
    CURSOR_BUTTON,
    CURSOR_COUNT,
};

// The touch rectangles: the arrows on either side of the cursor, which move with it, the places of the cursor, the
// graph and the button
enum {
    TOUCH_LEFT,
    TOUCH_RIGHT,
    TOUCH_QUESTION,
    TOUCH_ANSWER,
    TOUCH_PLAYER_ANSWER,
    TOUCH_MODE,
    TOUCH_GRAPH,
    TOUCH_BUTTON,
    TOUCH_END,
    TOUCH_RECT_COUNT,
};

// The counts the graph shows: today's answers or all of them
enum {
    MODE_TODAY,
    MODE_TOTAL,
    MODE_COUNT,
};

#define MESSAGE_DATA_COUNT 3
#define MESSAGE_DATA_ANSWERS 2
#define PERCENTAGE_COUNT 10
#define SURVEY_COUNT 10

// The answers' IDs, which index the colors of their slices
#define ANSWER_ID_COUNT 148

// The counts are shown up to this
#define COUNT_MAX 999999

// A percentage under this isn't shown on the graph
#define PERCENTAGE_MIN 10

// The question of the time played, whose answer the player doesn't give: it is worked out from the hours played, one
// answer for each 10 hours up to 100
#define QUESTION_PLAY_TIME 29
#define ANSWER_PLAY_TIME_FIRST 0x87

// The frames the graph grows for when it is opened and updated, playing a drum roll
#define OPEN_FRAMES 120
#define UPDATE_FRAMES 60

// The frames after the results are updated before new results are shown
#define UPDATE_WAIT_FRAMES 240

// The frames between two percentages being shown
#define PERCENTAGE_INTERVAL 10

struct ResearchGraph {
    ResearchCommon *common;
    HeapID heapId;
    Font *font;
    MessageData *messageData[MESSAGE_DATA_COUNT];
    WordSet *wordSet;
    Queue *queue;
    u32 seq;
    u32 sequenceState;
    u32 seqFrames;
    u32 waitFrames;
    // The frames since the results were last updated, up to UPDATE_WAIT_FRAMES
    u32 updateFrames;
    int cursor;
    ResearchData data;
    // The question shown and its answer chosen, by their indices in the data
    u8 question;
    u8 answer;
    // The graph of each mode, and the graphs that grow over them when the results are updated
    CircleGraph *graphs[MODE_COUNT];
    CircleGraph *nextGraphs[MODE_COUNT];
    u32 mode;
    Arrow *arrow;
    Percentage *percentages[PERCENTAGE_COUNT];
    // How many percentages are set up, and how many of them are shown
    u8 percentageCount;
    u8 percentagesShown;
    TouchRect touchRects[TOUCH_RECT_COUNT];
    PaletteAnim *animes[ANIM_COUNT];
    BGFont *bgFonts[BG_FONT_COUNT];
    u32 objResource[OBJ_RESOURCE_COUNT];
    CellActorUnit *units[UNIT_COUNT];
    CellActor *actors[ACTOR_COUNT];
    BmpOamSystem *bmpOamSystem;
    BmpOamActor *bmpOamActors[BMP_COUNT];
    GFLBitmap *bitmaps[BMP_COUNT];
    PaletteFade *paletteFade;
    TCBManager *tcbManager;
    TCB *vblankTask;
    // Whether the graphs are drawn and animated, while the screen is set up
    BOOL active;
    // Whether the results have been opened
    BOOL resultsShown;
    // Whether they were opened by touch
    BOOL touchOpened;
    // Whether the results are being updated
    BOOL updating;
    // Whether UPDATE_WAIT_FRAMES have passed since the last update, and whether new results came in
    BOOL updateReady;
    BOOL newResults;
    BOOL sequenceDone;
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

// A place of the cursor: the area of the graph's BG it highlights, in tiles, its rectangle in pixels, and where the
// arrows on either side of it go, from the rectangle's corner
typedef struct {
    u8 tileX;
    u8 tileY;
    u8 tileWidth;
    u8 tileHeight;
    int x;
    int y;
    int width;
    int height;
    int leftX;
    int leftY;
    int rightX;
    int rightY;
} CursorEntry;

static void ResearchGraph_SequenceSetup(ResearchGraph *work);
static void ResearchGraph_SequenceRestartComm(ResearchGraph *work);
static void ResearchGraph_SequenceTouch(ResearchGraph *work);
static void ResearchGraph_SequenceCursor(ResearchGraph *work);
static void ResearchGraph_SequenceOpen(ResearchGraph *work);
static void ResearchGraph_SequenceShowPercentages(ResearchGraph *work);
static void ResearchGraph_SequenceFlashIn(ResearchGraph *work);
static void ResearchGraph_SequenceFlashOut(ResearchGraph *work);
static void ResearchGraph_SequenceUpdateTouch(ResearchGraph *work);
static void ResearchGraph_SequenceUpdateCursor(ResearchGraph *work);
static void ResearchGraph_SequenceFadeOut(ResearchGraph *work);
static void ResearchGraph_SequenceWait(ResearchGraph *work);
static void ResearchGraph_SequenceTeardown(ResearchGraph *work);
static void ResearchGraph_EndSequence(ResearchGraph *work);
static void ResearchGraph_SetTouchMode(ResearchGraph *work, BOOL touch);
static void ResearchGraph_SetNext(ResearchGraph *work, u32 next);
static u32 ResearchGraph_GetWait(ResearchGraph *work);
static u32 ResearchGraph_GetStartSequence(ResearchGraph *work);
static void ResearchGraph_CountFrame(ResearchGraph *work);
static void ResearchGraph_PushSequence(ResearchGraph *work, u32 seq);
static void ResearchGraph_UpdateSequence(ResearchGraph *work);
static void ResearchGraph_SetSequence(ResearchGraph *work, u32 seq);
static u32 ResearchGraph_GetSequenceState(ResearchGraph *work);
static void ResearchGraph_NextSequenceState(ResearchGraph *work);
static void ResearchGraph_CursorUp(ResearchGraph *work);
static void ResearchGraph_CursorDown(ResearchGraph *work);
static void ResearchGraph_SelectCursor(ResearchGraph *work, int pos);
static void ResearchGraph_MoveCursorTo(ResearchGraph *work, int pos);
static void ResearchGraph_NextQuestion(ResearchGraph *work);
static void ResearchGraph_PreviousQuestion(ResearchGraph *work);
static void ResearchGraph_NextAnswer(ResearchGraph *work);
static void ResearchGraph_PreviousAnswer(ResearchGraph *work);
static void ResearchGraph_ResetAnswer(ResearchGraph *work);
static void ResearchGraph_SelectFirstAnswer(ResearchGraph *work);
static void ResearchGraph_ToggleMode(ResearchGraph *work);
static void ResearchGraph_FadeIn(void);
static void ResearchGraph_FadeOut(void);
static void ResearchGraph_MoveCursor(ResearchGraph *work, int dir);
static void ResearchGraph_SetCursor(ResearchGraph *work, int pos);
static void ResearchGraph_HighlightCursor(ResearchGraph *work);
static void ResearchGraph_UnhighlightCursor(ResearchGraph *work);
static void ResearchGraph_ChangeQuestion(ResearchGraph *work, int dir);
static void ResearchGraph_SetFirstAnswer(ResearchGraph *work);
static void ResearchGraph_ChangeAnswer(ResearchGraph *work, int dir);
static void ResearchGraph_SetFirstAnswerIndex(ResearchGraph *work);
static void ResearchGraph_UpdateButton(ResearchGraph *work);
static void ResearchGraph_PressButton(ResearchGraph *work);
static void ResearchGraph_FadeButtons(ResearchGraph *work, BOOL restore);
static void ResearchGraph_HighlightButton(ResearchGraph *work);
static void ResearchGraph_UnhighlightButton(ResearchGraph *work);
static void ResearchGraph_MoveToButton(ResearchGraph *work);
static void ResearchGraph_EnableButton(ResearchGraph *work);
static void ResearchGraph_DisableButton(ResearchGraph *work);
static void ResearchGraph_StartReturnAnim(ResearchGraph *work);
static void ResearchGraph_SwapGraphs(ResearchGraph *work);
static void ResearchGraph_SetCenterColor(CircleGraphData *item);
static void ResearchGraph_SetGraphDepths(ResearchGraph *work);
static void ResearchGraph_SetGraphData(ResearchGraph *work, u32 mode);
static void ResearchGraph_SetNextGraphData(ResearchGraph *work, u32 mode);
static void ResearchGraph_UpdateGraphs(ResearchGraph *work);
static void ResearchGraph_DrawGraphs(ResearchGraph *work);
static void ResearchGraph_DrawAnswerColor(ResearchGraph *work);
static void ResearchGraph_ShowArrow(ResearchGraph *work);
static void ResearchGraph_SetupPercentages(ResearchGraph *work);
static void ResearchGraph_HidePercentages(ResearchGraph *work);
static void ResearchGraph_ShowPercentage(ResearchGraph *work, u8 index);
static void ResearchGraph_ShowPercentages(ResearchGraph *work);
static void ResearchGraph_UpdateArrowRects(ResearchGraph *work);
static void ResearchGraph_LoadGraphBG(ResearchGraph *work);
static void ResearchGraph_PrintSurvey(ResearchGraph *work);
static void ResearchGraph_PrintQuestion(ResearchGraph *work);
static void ResearchGraph_PrintQuestionTitle(ResearchGraph *work);
static void ResearchGraph_PrintAnswer(ResearchGraph *work);
static void ResearchGraph_PrintPlayerAnswer(ResearchGraph *work);
static void ResearchGraph_PrintTotal(ResearchGraph *work);
static void ResearchGraph_ShowNoAnswers(ResearchGraph *work);
static void ResearchGraph_ShowUpdating(ResearchGraph *work);
static void ResearchGraph_UpdateArrows(ResearchGraph *work);
static void ResearchGraph_SetArrowsVisible(ResearchGraph *work, BOOL visible);
static void ResearchGraph_UpdateLegend(ResearchGraph *work);
static void ResearchGraph_UpdateMarker(ResearchGraph *work);
static void ResearchGraph_ShowButton(ResearchGraph *work);
static void ResearchGraph_ShowMessage(ResearchGraph *work);
static void ResearchGraph_HideMessage(ResearchGraph *work);
static void ResearchGraph_SetBmpOamVisible(ResearchGraph *work, u32 index, BOOL visible);
static void ResearchGraph_StartPaletteAnim(ResearchGraph *work, u32 index);
static void ResearchGraph_StopPaletteAnim(ResearchGraph *work, u32 index);
static BOOL ResearchGraph_IsPaletteAnimActive(ResearchGraph *work, u32 index);
static void ResearchGraph_UpdatePaletteAnimes(ResearchGraph *work);
static void ResearchGraph_UpdateCommonPaletteAnim(ResearchGraph *work);
static void ResearchGraph_FlashIn(ResearchGraph *work);
static void ResearchGraph_FlashOut(ResearchGraph *work);
static BOOL ResearchGraph_IsPaletteFadeDone(ResearchGraph *work);
static void ResearchGraph_VBlank(TCB *tcb, void *data);
static void ResearchGraph_CheckNewResults(ResearchGraph *work);
static void ResearchGraph_ClearNewResults(ResearchGraph *work);
static void ResearchGraph_CountUpdateFrames(ResearchGraph *work);
static void ResearchGraph_ResetUpdateFrames(ResearchGraph *work);
static GameSystem *ResearchGraph_GetGameSystem(ResearchGraph *work);
static GameData *ResearchGraph_GetGameData(ResearchGraph *work);
static void ResearchGraph_SetHeapID(ResearchGraph *work, HeapID heapId);
static ResearchCommon *ResearchGraph_GetCommon(ResearchGraph *work);
static void ResearchGraph_SetCommon(ResearchGraph *work, ResearchCommon *common);
static BOOL ResearchGraph_IsForceExit(ResearchGraph *work);
static void ResearchGraph_SetMode(ResearchGraph *work, u32 mode);
static CircleGraph *ResearchGraph_GetGraph(ResearchGraph *work);
static CircleGraph *ResearchGraph_GetNextGraph(ResearchGraph *work);
static BOOL ResearchGraph_AreGraphsStill(ResearchGraph *work);
static u8 ResearchGraph_GetQuestionID(ResearchGraph *work);
static u8 ResearchGraph_GetAnswerCount(ResearchGraph *work);
static u16 ResearchGraph_GetAnswerID(ResearchGraph *work);
static u32 ResearchGraph_GetQuestionTotal(ResearchGraph *work);
static u32 ResearchGraph_GetQuestionTodayTotal(ResearchGraph *work);
static u32 ResearchGraph_GetQuestionAllTotal(ResearchGraph *work);
static u32 ResearchGraph_GetAnswerTotal(ResearchGraph *work);
static u32 ResearchGraph_GetAnswerTodayTotal(ResearchGraph *work);
static u32 ResearchGraph_GetAnswerAllTotal(ResearchGraph *work);
static u8 ResearchGraph_GetSurveyID(ResearchGraph *work);
static u8 ResearchGraph_GetPlayerAnswer(ResearchGraph *work);
static u8 ResearchGraph_GetPlayTimeAnswer(ResearchGraph *work);
static u32 ResearchGraph_GetSavedTodayTotal(ResearchGraph *work);
static u32 ResearchGraph_GetObjResource(ResearchGraph *work, u32 index);
static CellActorUnit *ResearchGraph_GetUnit(ResearchGraph *work, u32 index);
static CellActor *ResearchGraph_GetActor(ResearchGraph *work, u32 index);
static ResearchGraph *ResearchGraph_Alloc(HeapID heapId);
static void ResearchGraph_InitWork(ResearchGraph *work);
static void ResearchGraph_Free(ResearchGraph *work);
static void ResearchGraph_ClearQueue(ResearchGraph *work);
static void ResearchGraph_CreateQueue(ResearchGraph *work);
static void ResearchGraph_DeleteQueue(ResearchGraph *work);
static void ResearchGraph_ClearFont(ResearchGraph *work);
static void ResearchGraph_CreateFont(ResearchGraph *work);
static void ResearchGraph_DeleteFont(ResearchGraph *work);
static void ResearchGraph_ClearMessageData(ResearchGraph *work);
static void ResearchGraph_LoadMessageData(ResearchGraph *work);
static void ResearchGraph_FreeMessageData(ResearchGraph *work);
static void ResearchGraph_ClearWordSet(ResearchGraph *work);
static void ResearchGraph_CreateWordSet(ResearchGraph *work);
static void ResearchGraph_DeleteWordSet(ResearchGraph *work);
static void ResearchGraph_ClearGraphs(ResearchGraph *work);
static void ResearchGraph_CreateGraphs(ResearchGraph *work);
static void ResearchGraph_DeleteGraphs(ResearchGraph *work);
static void ResearchGraph_ClearData(ResearchGraph *work);
static void ResearchGraph_LoadData(ResearchGraph *work);
static void ResearchGraph_InitTouchRects(ResearchGraph *work);
static void ResearchGraph_ClearArrow(ResearchGraph *work);
static void ResearchGraph_CreateArrow(ResearchGraph *work);
static void ResearchGraph_DeleteArrow(ResearchGraph *work);
static void ResearchGraph_ClearPercentages(ResearchGraph *work);
static void ResearchGraph_CreatePercentages(ResearchGraph *work);
static void ResearchGraph_DeletePercentages(ResearchGraph *work);
static void ResearchGraph_Init3D(void);
static void ResearchGraph_InitBG(ResearchGraph *work);
static void ResearchGraph_ExitBG(ResearchGraph *work);
static void ResearchGraph_LoadSubBG(ResearchGraph *work);
static void ResearchGraph_UnloadSubBG(ResearchGraph *work);
static void ResearchGraph_InitSubText(ResearchGraph *work);
static void ResearchGraph_ExitSubText(ResearchGraph *work);
static void ResearchGraph_LoadMainBG(ResearchGraph *work);
static void ResearchGraph_UnloadMainBG(ResearchGraph *work);
static void ResearchGraph_InitMainText(ResearchGraph *work);
static void ResearchGraph_ExitMainText(ResearchGraph *work);
static void ResearchGraph_ClearBGFonts(ResearchGraph *work);
static void ResearchGraph_CreateBGFonts(ResearchGraph *work);
static void ResearchGraph_DeleteBGFonts(ResearchGraph *work);
static void ResearchGraph_LoadSubObjResource(ResearchGraph *work);
static void ResearchGraph_FreeSubObjResource(ResearchGraph *work);
static void ResearchGraph_LoadMainObjResource(ResearchGraph *work);
static void ResearchGraph_FreeMainObjResource(ResearchGraph *work);
static void ResearchGraph_ClearUnits(ResearchGraph *work);
static void ResearchGraph_CreateUnits(ResearchGraph *work);
static void ResearchGraph_DeleteUnits(ResearchGraph *work);
static void ResearchGraph_ClearActors(ResearchGraph *work);
static void ResearchGraph_CreateActors(ResearchGraph *work);
static void ResearchGraph_DeleteActors(ResearchGraph *work);
static void ResearchGraph_ClearBitmaps(ResearchGraph *work);
static void ResearchGraph_CreateBitmaps(ResearchGraph *work);
static void ResearchGraph_DrawBitmaps(ResearchGraph *work);
static void ResearchGraph_DrawButton(ResearchGraph *work);
static void ResearchGraph_FreeBitmaps(ResearchGraph *work);
static void ResearchGraph_CreateBmpOam(ResearchGraph *work);
static void ResearchGraph_DeleteBmpOam(ResearchGraph *work);
static void ResearchGraph_CreateBmpOamActors(ResearchGraph *work);
static void ResearchGraph_DeleteBmpOamActors(ResearchGraph *work);
static void ResearchGraph_ClearPaletteFade(ResearchGraph *work);
static void ResearchGraph_CreatePaletteFade(ResearchGraph *work);
static void ResearchGraph_DeletePaletteFade(ResearchGraph *work);
static void ResearchGraph_ClearPaletteAnimes(ResearchGraph *work);
static void ResearchGraph_CreatePaletteAnimes(ResearchGraph *work);
static void ResearchGraph_DeletePaletteAnimes(ResearchGraph *work);
static void ResearchGraph_SetupPaletteAnimes(ResearchGraph *work);
static void ResearchGraph_RestorePalettes(ResearchGraph *work);
static void ResearchGraph_ShowCommIcon(ResearchGraph *work);
static void ResearchGraph_SetVBlank(ResearchGraph *work);
static void ResearchGraph_ResetVBlank(ResearchGraph *work);
static u8 ResearchGraph_ClampU8(int value);
static void ResearchGraph_RequestCommRestart(ResearchGraph *work);
static BOOL ResearchGraph_RestartComm(ResearchGraph *work);
static void ResearchGraph_EndComm(ResearchGraph *work);

// Not referenced
const u32 ResearchGraph_Unused1 = 31;

static const u8 sGraphUnitPriorities[UNIT_COUNT] = { 0, 1, 0, 0 };

static const u16 sGraphUnitCounts[UNIT_COUNT] = { 1, 4, 34, 68 };

// Not referenced; see research_graph.h
const u32 ResearchGraph_Unused2[2] = { 3, 0 };

// The names of the surveys
static const u8 sGraphSurveyNames[SURVEY_COUNT] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };

// The three questions of each survey
static const u8 sGraphSurveyQuestions1[SURVEY_COUNT] = { 0, 1, 2, 3, 4, 12, 20, 10, 9, 15 };

static const u8 sGraphSurveyQuestions2[SURVEY_COUNT] = { 8, 25, 7, 5, 6, 13, 21, 16, 19, 18 };

static const u8 sGraphSurveyQuestions3[SURVEY_COUNT] = { 29, 26, 28, 11, 14, 24, 22, 17, 23, 27 };

static const u32 sGraphMessageFiles[MESSAGE_DATA_COUNT] = { 0x168, 0x163, 0 };

static const GXRgb sGraphEdgeColors[8] = { 0 };

static const BGSystemLCDConfig sGraphLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };

// The titles of the questions, and their texts, by their IDs
static const u8 sGraphQuestionTitles[30] = { 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34,
                                             35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49 };

static const u8 sGraphQuestionTexts[30] = { 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64,
                                            65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79 };

static const BGSetup sGraphBGSubTitle = { 0,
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

static const BGSetup sGraphBGSubText = { 0,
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

static const BGSetup sGraphBGMainGraph = { 0,
                                           0,
                                           0x800,
                                           0,
                                           BGRES_256x256,
                                           GX_BG_COLORMODE_16,
                                           GX_BG_SCRBASE(0x0800),
                                           GX_BG_CHARBASE(0x04000),
                                           0x8000,
                                           GX_BG_EXTPLTT_01,
                                           1,
                                           GX_BG_AREAOVER_XLU,
                                           FALSE };

static const BGSetup sGraphBGMainText = { 0,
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

// The arrows' rectangles are set from the cursor
static const ResearchRect sGraphTouchRects[TOUCH_RECT_COUNT] = {
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
    { 16, 240, 0, 32 },
    { 104, 255, 32, 88 },
    { 136, 255, 88, 128 },
    { 104, 255, 128, 168 },
    { 8, 112, 48, 152 },
    { 0, 160, 160, 192 },
#ifdef BUGFIX
    { 0, 0, TOUCH_RECT_END, 0 },
#else
    // BUG: The end of the table is written as a TouchRect, with TOUCH_RECT_END in the first field, which is left here,
    // so the copy in the work has no end and the touch panel goes on reading the work after it
    { TOUCH_RECT_END, 0, 0, 0 },
#endif
};

static const BmpOamEntry sGraphBmpOams[BMP_COUNT] = {
    { 0, 76, OBJ_RESOURCE_MAIN_PALETTE, 2, 0, 0, 0, CELL_ACTOR_VRAM_MAIN },
    { 0, 168, OBJ_RESOURCE_BUTTON_PALETTE, 1, 0, 0, 0, CELL_ACTOR_VRAM_MAIN },
};

static const BitmapEntry sGraphBitmaps[BMP_COUNT] = {
    { 32, 5, 0x20, 0, 11, 0, 9, 15, 14, 0, ARCID_RESEARCH_RADAR, 21, TRUE },
    { 20, 3, 0x20, 0, 20, 0, 4, 14, 15, 0, ARCID_APP_MENU_COMMON, 32, FALSE },
};

static const ResearchActorSetup sGraphActors[ACTOR_COUNT] = {
    { 0, 0, 9, 0, 0, UNIT_ACTORS, OBJ_RESOURCE_MAIN_CHARS, OBJ_RESOURCE_MAIN_PALETTE, OBJ_RESOURCE_MAIN_CELL_ANIMS, 0 },
    { 0, 0, 8, 0, 0, UNIT_ACTORS, OBJ_RESOURCE_MAIN_CHARS, OBJ_RESOURCE_MAIN_PALETTE, OBJ_RESOURCE_MAIN_CELL_ANIMS, 0 },
    { 138, 108, 6, 0, 0, UNIT_ACTORS, OBJ_RESOURCE_MAIN_CHARS, OBJ_RESOURCE_MAIN_PALETTE, OBJ_RESOURCE_MAIN_CELL_ANIMS,
      0 },
    { 0, 0, 6, 0, 0, UNIT_ACTORS, OBJ_RESOURCE_MAIN_CHARS, OBJ_RESOURCE_MAIN_PALETTE, OBJ_RESOURCE_MAIN_CELL_ANIMS, 0 },
};

// The colors of the answers' slices, by the answers' IDs
static const u8 sGraphAnswerReds[ANSWER_ID_COUNT] = {
    31, 7,  21, 0,  31, 31, 0,  0,  16, 16, 0,  0,  16, 0,  31, 0,  31, 16, 31, 0,  0,  31, 0,  31, 21,
    7,  31, 31, 0,  0,  31, 0,  31, 0,  21, 7,  31, 31, 31, 0,  31, 31, 31, 0,  31, 0,  31, 0,  31, 0,
    31, 0,  31, 0,  20, 14, 9,  3,  0,  31, 31, 0,  0,  0,  31, 0,  29, 18, 18, 0,  31, 0,  29, 31, 0,
    29, 18, 31, 5,  31, 0,  31, 0,  0,  29, 31, 0,  31, 0,  18, 31, 0,  31, 16, 0,  0,  31, 0,  16, 0,
    0,  0,  31, 0,  31, 29, 16, 16, 16, 0,  16, 17, 0,  0,  0,  31, 31, 31, 16, 31, 0,  16, 0,  0,  16,
    16, 17, 0,  29, 0,  10, 3,  0,  3,  18, 20, 18, 16, 14, 12, 10, 9,  7,  5,  3,  0,  0,  0,
};

static const u8 sGraphAnswerGreens[ANSWER_ID_COUNT] = {
    31, 7,  21, 0,  0,  16, 16, 0,  31, 0,  16, 16, 16, 0,  16, 0,  0,  0,  0,  0,  31, 0,  0,  31, 21,
    7,  31, 16, 31, 0,  0,  0,  22, 31, 21, 7,  31, 31, 0,  0,  17, 22, 0,  0,  22, 16, 0,  0,  22, 31,
    0,  0,  22, 31, 20, 14, 9,  3,  0,  0,  22, 31, 16, 31, 0,  0,  0,  18, 18, 16, 0,  0,  0,  0,  0,
    0,  18, 22, 5,  0,  0,  22, 31, 16, 0,  0,  0,  22, 31, 18, 31, 14, 17, 0,  16, 0,  0,  16, 16, 31,
    16, 16, 0,  0,  17, 0,  16, 16, 0,  16, 16, 16, 14, 0,  0,  31, 31, 31, 16, 0,  0,  16, 31, 16, 0,
    0,  16, 14, 0,  16, 10, 9,  0,  3,  18, 20, 18, 16, 14, 12, 10, 9,  7,  5,  3,  0,  0,  0,
};

static const u8 sGraphAnswerBlues[ANSWER_ID_COUNT] = {
    31, 7,  21, 31, 0,  0,  0,  16, 0,  0,  31, 31, 0,  31, 16, 31, 31, 31, 0,  31, 0,  0,  31, 31, 21,
    7,  31, 16, 0,  31, 0,  31, 0,  0,  21, 7,  31, 31, 0,  31, 17, 0,  0,  31, 0,  0,  0,  31, 0,  0,
    0,  31, 0,  0,  20, 14, 9,  3,  31, 0,  0,  0,  31, 0,  0,  31, 31, 18, 18, 31, 0,  31, 31, 0,  31,
    31, 18, 0,  5,  0,  31, 0,  0,  31, 31, 0,  31, 0,  0,  18, 31, 31, 17, 0,  16, 31, 0,  31, 16, 0,
    0,  31, 0,  31, 17, 31, 16, 16, 16, 0,  0,  11, 31, 16, 31, 31, 31, 31, 16, 0,  31, 0,  0,  31, 0,
    16, 11, 31, 31, 0,  10, 10, 16, 3,  18, 20, 18, 16, 14, 12, 10, 9,  7,  5,  3,  0,  0,  0,
};

static const ResearchPaletteAnimSetup sGraphPaletteAnimes[ANIM_COUNT] = {
    { (u16 *)(HW_BG_PLTT + 0x146), (const u16 *)(HW_BG_PLTT + 0x146), 3, 0, 0xffff },
    { (u16 *)(HW_BG_PLTT + 0x140), (const u16 *)(HW_BG_PLTT + 0x140), 16, 4, 0xffff },
    { (u16 *)(HW_OBJ_PLTT + 0x80), (const u16 *)(HW_OBJ_PLTT + 0x80), 16, 3, 0xffff },
    { (u16 *)(HW_OBJ_PLTT + 0x8c), (const u16 *)(HW_OBJ_PLTT + 0x8c), 1, 0, 0xffff },
    { (u16 *)(HW_OBJ_PLTT + 0x8c), (const u16 *)(HW_OBJ_PLTT + 0x8c), 1, 4, 0xffff },
    { (u16 *)(HW_OBJ_PLTT + 0xa0), (const u16 *)(HW_OBJ_PLTT + 0xa0), 16, 7, 0 },
    { (u16 *)(HW_OBJ_PLTT + 0xa0), (const u16 *)(HW_OBJ_PLTT + 0xa0), 16, 8, 0 },
    { (u16 *)(HW_BG_PLTT + 0x160), (const u16 *)(HW_BG_PLTT + 0x160), 16, 1, 0xffff },
};

static const CursorEntry sGraphCursors[CURSOR_COUNT] = {
    { 2, 0, 28, 4, 16, 0, 224, 32, -8, 12, 232, 12 },
    { 13, 4, 19, 7, 104, 32, 152, 56, 6, 32, 150, 32 },
    { 17, 11, 15, 5, 136, 88, 120, 40, 0, 20, 120, 20 },
    { 13, 16, 19, 5, 104, 128, 152, 40, 4, 19, 150, 19 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static const BGFontEntry sGraphBGFonts[BG_FONT_COUNT] = {
    { { RESEARCH_RADAR_BG_SUB_TEXT, 2, 0, 28, 3, 0, 4, 15, 3, 4, 0 }, 0, 12, FALSE },
    { { RESEARCH_RADAR_BG_SUB_TEXT, 0, 18, 32, 2, 0, 0, 15, 3, 4, 0 }, 1, 0, TRUE },
    { { RESEARCH_RADAR_BG_SUB_TEXT, 0, 20, 32, 4, 0, 0, 15, 3, 4, 0 }, 1, 0, TRUE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 0, 28, 4, 0, 5, 15, 1, 2, 0 }, 1, 0, TRUE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 13, 4, 19, 7, 0, 4, 15, 1, 2, 0 }, 1, 13, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 17, 11, 15, 5, 248, 4, 15, 1, 2, 0 }, 1, 14, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 13, 16, 19, 5, 38, 4, 15, 1, 2, 0 }, 0, 15, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 2, 10, 11, 4, 2, 0, 15, 1, 2, 0 }, 0, 10, FALSE },
    { { RESEARCH_RADAR_BG_MAIN_TEXT, 12, 5, 20, 5, 15, 4, 15, 1, 2, 0 }, 0, 19, TRUE },
};

ResearchGraph *ResearchGraph_Create(ResearchCommon *common) {
    HeapID heapId = ResearchCommon_GetHeapID(common);
    ResearchGraph *work = ResearchGraph_Alloc(heapId);

    ResearchGraph_InitWork(work);
    ResearchGraph_SetHeapID(work, heapId);
    ResearchGraph_SetCommon(work, common);
    return work;
}

void ResearchGraph_Delete(ResearchGraph *work) {
    ResearchGraph_DeleteQueue(work);
    ResearchGraph_Free(work);
}

void ResearchGraph_Main(ResearchGraph *work) {
    switch (work->seq) {
    case SEQUENCE_SETUP:
        ResearchGraph_SequenceSetup(work);
        break;
    case SEQUENCE_RESTART_COMM:
        ResearchGraph_SequenceRestartComm(work);
        break;
    case SEQUENCE_TOUCH:
        ResearchGraph_SequenceTouch(work);
        break;
    case SEQUENCE_CURSOR:
        ResearchGraph_SequenceCursor(work);
        break;
    case SEQUENCE_OPEN:
        ResearchGraph_SequenceOpen(work);
        break;
    case SEQUENCE_SHOW_PERCENTAGES:
        ResearchGraph_SequenceShowPercentages(work);
        break;
    case SEQUENCE_FLASH_IN:
        ResearchGraph_SequenceFlashIn(work);
        break;
    case SEQUENCE_FLASH_OUT:
        ResearchGraph_SequenceFlashOut(work);
        break;
    case SEQUENCE_UPDATE_TOUCH:
        ResearchGraph_SequenceUpdateTouch(work);
        break;
    case SEQUENCE_UPDATE_CURSOR:
        ResearchGraph_SequenceUpdateCursor(work);
        break;
    case SEQUENCE_FADE_OUT:
        ResearchGraph_SequenceFadeOut(work);
        break;
    case SEQUENCE_WAIT:
        ResearchGraph_SequenceWait(work);
        break;
    case SEQUENCE_TEARDOWN:
        ResearchGraph_SequenceTeardown(work);
        break;
    case SEQUENCE_END:
        return;
    }

    ResearchGraph_CheckNewResults(work);
    ResearchGraph_CountUpdateFrames(work);
    if (work->active) {
        CellActorSystem_Draw();
        ResearchGraph_UpdateGraphs(work);
        Arrow_Update(work->arrow);
        ResearchGraph_UpdateCommonPaletteAnim(work);
        ResearchGraph_UpdatePaletteAnimes(work);
        ResearchGraph_DrawGraphs(work);
        ResearchGraph_DrawAnswerColor(work);
        G3_SwapBuffers(GX_SORTMODE_AUTO, GX_BUFFERMODE_Z);
    }
    ResearchGraph_CountFrame(work);
    ResearchGraph_UpdateSequence(work);
}

BOOL ResearchGraph_IsEnd(ResearchGraph *work) {
    return work->isEnd;
}

u32 ResearchGraph_GetNext(ResearchGraph *work) {
    return work->next;
}

static void ResearchGraph_SequenceSetup(ResearchGraph *work) {
    u32 startSequence;

    ResearchGraph_CreateQueue(work);
    ResearchGraph_CreateFont(work);
    ResearchGraph_LoadMessageData(work);
    ResearchGraph_CreateWordSet(work);
    ResearchGraph_InitTouchRects(work);
    ResearchGraph_UpdateArrowRects(work);
    ResearchGraph_Init3D();
    ResearchGraph_InitBG(work);
    ResearchGraph_LoadSubBG(work);
    ResearchGraph_InitSubText(work);
    ResearchGraph_LoadMainBG(work);
    ResearchGraph_InitMainText(work);
    ResearchGraph_CreateBGFonts(work);
    ResearchGraph_LoadSubObjResource(work);
    ResearchGraph_LoadMainObjResource(work);
    ResearchGraph_CreateUnits(work);
    ResearchGraph_CreateActors(work);
    ResearchGraph_CreateBitmaps(work);
    ResearchGraph_DrawBitmaps(work);
    ResearchGraph_DrawButton(work);
    ResearchGraph_CreateBmpOam(work);
    ResearchGraph_CreateBmpOamActors(work);
    ResearchGraph_LoadData(work);
    ResearchGraph_CreateGraphs(work);
    ResearchGraph_CreateArrow(work);
    ResearchGraph_CreatePercentages(work);
    ResearchGraph_CreatePaletteFade(work);
    ResearchGraph_CreatePaletteAnimes(work);
    ResearchGraph_SetupPaletteAnimes(work);
    ResearchGraph_SetVBlank(work);
    ResearchGraph_ShowCommIcon(work);
    ResearchGraph_PrintSurvey(work);
    ResearchGraph_PrintQuestion(work);
    ResearchGraph_PrintQuestionTitle(work);
    ResearchGraph_PrintAnswer(work);
    ResearchGraph_PrintPlayerAnswer(work);
    ResearchGraph_PrintTotal(work);
    ResearchGraph_ShowNoAnswers(work);
    ResearchGraph_ShowUpdating(work);
    ResearchGraph_UpdateArrows(work);
    ResearchGraph_LoadGraphBG(work);
    ResearchGraph_UpdateLegend(work);
    ResearchGraph_ShowButton(work);
    ResearchGraph_StartPaletteAnim(work, ANIM_CURSOR);
    ResearchGraph_StartPaletteAnim(work, ANIM_FRAME);
    ResearchGraph_UpdateButton(work);
    work->active = TRUE;
    ResearchGraph_FadeIn();

    startSequence = ResearchGraph_GetStartSequence(work);
    ResearchGraph_PushSequence(work, SEQUENCE_RESTART_COMM);
    ResearchGraph_PushSequence(work, startSequence);
    if (startSequence == SEQUENCE_CURSOR) {
        ResearchGraph_HighlightCursor(work);
    }
    ResearchGraph_EndSequence(work);
}

enum {
    RESTART_STEP_REQUEST = 0,
    RESTART_STEP_WAIT,
};

static void ResearchGraph_SequenceRestartComm(ResearchGraph *work) {
    switch (ResearchGraph_GetSequenceState(work)) {
    case RESTART_STEP_REQUEST:
        ResearchGraph_RequestCommRestart(work);
        ResearchGraph_NextSequenceState(work);
        break;
    case RESTART_STEP_WAIT:
        if (ResearchGraph_RestartComm(work)) {
            ResearchGraph_EndSequence(work);
        }
        break;
    }
}

static void ResearchGraph_SequenceTouch(ResearchGraph *work) {
    u32 keys;
    s32 rect;
    s32 commonButton;

    GCTX_HIDGetHeldKeys();
    keys = GCTX_HIDGetPressedKeys();
    rect = GFL_HIDGetTouchPressedRect(work->touchRects);
    commonButton = GFL_HIDGetTouchPressedRect(ResearchCommon_GetTouchRects(work->common));

    if (work->resultsShown && work->newResults && work->updateReady) {
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_UPDATE_TOUCH);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
        ResearchGraph_PushSequence(work, SEQUENCE_TOUCH);
        return;
    }

    if (ResearchGraph_IsForceExit(work) || commonButton == RESEARCH_COMMON_BUTTON_RETURN) {
        ResearchGraph_SetTouchMode(work, TRUE);
        ResearchGraph_StartReturnAnim(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_WAIT);
        ResearchGraph_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_TEARDOWN);
    } else if ((keys & PAD_KEY_UP) || (keys & PAD_KEY_DOWN) || (keys & PAD_KEY_LEFT) || (keys & PAD_KEY_RIGHT) ||
               (keys & PAD_BUTTON_A)) {
        ResearchGraph_HighlightCursor(work);
        ResearchGraph_UpdateButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_CURSOR);
    } else if (rect == TOUCH_GRAPH && !work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
        work->touchOpened = TRUE;
        ResearchGraph_PressButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_OPEN);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
        ResearchGraph_PushSequence(work, SEQUENCE_TOUCH);
    } else if (rect == TOUCH_BUTTON) {
        if (!work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
            work->touchOpened = TRUE;
            ResearchGraph_PressButton(work);
            ResearchGraph_EndSequence(work);
            ResearchGraph_PushSequence(work, SEQUENCE_OPEN);
            ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
            ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
            ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
            ResearchGraph_PushSequence(work, SEQUENCE_TOUCH);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    } else if (rect == TOUCH_QUESTION) {
        if (!work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
            work->touchOpened = TRUE;
            ResearchGraph_PressButton(work);
            ResearchGraph_EndSequence(work);
            ResearchGraph_PushSequence(work, SEQUENCE_OPEN);
            ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
            ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
            ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
            ResearchGraph_PushSequence(work, SEQUENCE_TOUCH);
        } else {
            ResearchGraph_SelectCursor(work, CURSOR_QUESTION);
        }
    } else if (work->resultsShown && ResearchGraph_GetQuestionTotal(work) && rect == TOUCH_ANSWER) {
        ResearchGraph_SelectCursor(work, CURSOR_ANSWER);
        ResearchGraph_HighlightCursor(work);
        ResearchGraph_UpdateButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_CURSOR);
    } else if (work->resultsShown && ResearchGraph_GetQuestionTotal(work) && rect == TOUCH_PLAYER_ANSWER) {
        ResearchGraph_SelectCursor(work, CURSOR_PLAYER_ANSWER);
        ResearchGraph_HighlightCursor(work);
        ResearchGraph_UpdateButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_CURSOR);
    } else if (rect == TOUCH_MODE) {
        ResearchGraph_SelectCursor(work, CURSOR_MODE);
        ResearchGraph_HighlightCursor(work);
        ResearchGraph_UpdateButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_CURSOR);
    } else if (rect == TOUCH_LEFT) {
        ResearchGraph_HighlightCursor(work);
        ResearchGraph_UpdateButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_CURSOR);
        switch (work->cursor) {
        case CURSOR_QUESTION:
            ResearchGraph_PreviousQuestion(work);
            break;
        case CURSOR_ANSWER:
            ResearchGraph_PreviousAnswer(work);
            break;
        case CURSOR_MODE:
            ResearchGraph_ToggleMode(work);
            break;
        }
    } else if (rect == TOUCH_RIGHT) {
        ResearchGraph_HighlightCursor(work);
        ResearchGraph_UpdateButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_CURSOR);
        switch (work->cursor) {
        case CURSOR_QUESTION:
            ResearchGraph_NextQuestion(work);
            break;
        case CURSOR_ANSWER:
            ResearchGraph_NextAnswer(work);
            break;
        case CURSOR_MODE:
            ResearchGraph_ToggleMode(work);
            break;
        }
    } else if (keys & PAD_BUTTON_B) {
        ResearchGraph_SetTouchMode(work, FALSE);
        ResearchGraph_StartReturnAnim(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_WAIT);
        ResearchGraph_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_TEARDOWN);
    }
}

static void ResearchGraph_SequenceCursor(ResearchGraph *work) {
    u32 keys;
    s32 rect;
    s32 commonButton;

    GCTX_HIDGetHeldKeys();
    keys = GCTX_HIDGetPressedKeys();
    rect = GFL_HIDGetTouchPressedRect(work->touchRects);
    commonButton = GFL_HIDGetTouchPressedRect(ResearchCommon_GetTouchRects(work->common));

    if (work->resultsShown && work->newResults && work->updateReady) {
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_UPDATE_CURSOR);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
        ResearchGraph_PushSequence(work, SEQUENCE_CURSOR);
        return;
    }

    if (ResearchGraph_IsForceExit(work) || commonButton == RESEARCH_COMMON_BUTTON_RETURN) {
        ResearchGraph_SetTouchMode(work, TRUE);
        ResearchGraph_StartReturnAnim(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_WAIT);
        ResearchGraph_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_TEARDOWN);
    } else if (keys & PAD_KEY_UP) {
        ResearchGraph_CursorUp(work);
    } else if (keys & PAD_KEY_DOWN) {
        ResearchGraph_CursorDown(work);
    } else if (rect == TOUCH_GRAPH && !work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
        work->touchOpened = TRUE;
        ResearchGraph_PressButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_OPEN);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
        ResearchGraph_PushSequence(work, SEQUENCE_TOUCH);
    } else if (rect == TOUCH_BUTTON) {
        if (!work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
            work->touchOpened = TRUE;
            ResearchGraph_PressButton(work);
            ResearchGraph_EndSequence(work);
            ResearchGraph_PushSequence(work, SEQUENCE_OPEN);
            ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
            ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
            ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
            ResearchGraph_PushSequence(work, SEQUENCE_TOUCH);
        } else {
            GFL_SoundSEPlay(SEQ_SE_BEEP);
        }
    } else if (rect == TOUCH_QUESTION) {
        if (!work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
            work->touchOpened = TRUE;
            ResearchGraph_PressButton(work);
            ResearchGraph_EndSequence(work);
            ResearchGraph_PushSequence(work, SEQUENCE_OPEN);
            ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
            ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
            ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
            ResearchGraph_PushSequence(work, SEQUENCE_TOUCH);
        } else {
            ResearchGraph_SelectCursor(work, CURSOR_QUESTION);
        }
    } else if (work->resultsShown && ResearchGraph_GetQuestionTotal(work) && rect == TOUCH_ANSWER) {
        ResearchGraph_SelectCursor(work, CURSOR_ANSWER);
    } else if (work->resultsShown && ResearchGraph_GetQuestionTotal(work) && rect == TOUCH_PLAYER_ANSWER) {
        ResearchGraph_SelectCursor(work, CURSOR_PLAYER_ANSWER);
    } else if (rect == TOUCH_MODE) {
        ResearchGraph_SelectCursor(work, CURSOR_MODE);
    } else if ((keys & PAD_KEY_LEFT) || rect == TOUCH_LEFT) {
        switch (work->cursor) {
        case CURSOR_QUESTION:
            ResearchGraph_PreviousQuestion(work);
            break;
        case CURSOR_ANSWER:
            ResearchGraph_PreviousAnswer(work);
            break;
        case CURSOR_MODE:
            ResearchGraph_ToggleMode(work);
            break;
        }
    } else if ((keys & PAD_KEY_RIGHT) || rect == TOUCH_RIGHT) {
        switch (work->cursor) {
        case CURSOR_QUESTION:
            ResearchGraph_NextQuestion(work);
            break;
        case CURSOR_ANSWER:
            ResearchGraph_NextAnswer(work);
            break;
        case CURSOR_MODE:
            ResearchGraph_ToggleMode(work);
            break;
        }
    } else if ((keys & PAD_BUTTON_A) && !work->resultsShown && ResearchGraph_GetQuestionTotal(work) &&
               (work->cursor == CURSOR_QUESTION || work->cursor == CURSOR_BUTTON)) {
        work->touchOpened = FALSE;
        ResearchGraph_PressButton(work);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_OPEN);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_IN);
        ResearchGraph_PushSequence(work, SEQUENCE_FLASH_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_SHOW_PERCENTAGES);
        ResearchGraph_PushSequence(work, SEQUENCE_CURSOR);
    } else if (keys & PAD_BUTTON_B) {
        ResearchGraph_SetTouchMode(work, FALSE);
        ResearchGraph_StartReturnAnim(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        ResearchGraph_EndSequence(work);
        ResearchGraph_PushSequence(work, SEQUENCE_WAIT);
        ResearchGraph_PushSequence(work, SEQUENCE_FADE_OUT);
        ResearchGraph_PushSequence(work, SEQUENCE_TEARDOWN);
    }
}

enum {
    OPEN_STEP_LOAD = 0,
    OPEN_STEP_WAIT,
    OPEN_STEP_SHOW,
};

static void ResearchGraph_SequenceOpen(ResearchGraph *work) {
    switch (ResearchGraph_GetSequenceState(work)) {
    case OPEN_STEP_LOAD:
        ResearchGraph_LoadData(work);
        ResearchGraph_ClearNewResults(work);
        ResearchGraph_ShowMessage(work);
        ResearchGraph_SetGraphData(work, MODE_TODAY);
        ResearchGraph_SetGraphData(work, MODE_TOTAL);
        CircleGraph_SetVisible(ResearchGraph_GetGraph(work), TRUE);
        CircleGraph_RequestGrowSlow(ResearchGraph_GetGraph(work));
        ResearchGraph_FadeButtons(work, FALSE);
        ResearchGraph_SetArrowsVisible(work, FALSE);
        ResearchGraph_NextSequenceState(work);
        break;
    case OPEN_STEP_WAIT:
        if (!GFL_SoundPlayerIsActiveAny()) {
            if (work->seqFrames >= OPEN_FRAMES) {
                ResearchGraph_NextSequenceState(work);
            } else {
                GFL_SoundSEPlay(SEQ_SE_SYS_81);
            }
        }
        break;
    case OPEN_STEP_SHOW:
        work->resultsShown = TRUE;
        ResearchGraph_FadeButtons(work, TRUE);
        ResearchGraph_SetCursor(work, CURSOR_ANSWER);
        ResearchGraph_UpdateArrows(work);
        ResearchGraph_UpdateArrowRects(work);
        ResearchGraph_SelectFirstAnswer(work);
        ResearchGraph_HideMessage(work);
        ResearchGraph_LoadGraphBG(work);
        ResearchGraph_PrintAnswer(work);
        ResearchGraph_PrintPlayerAnswer(work);
        ResearchGraph_ShowUpdating(work);
        ResearchGraph_PrintTotal(work);
        ResearchGraph_ShowArrow(work);
        ResearchGraph_UpdateLegend(work);
        if (!work->touchOpened) {
            ResearchGraph_HighlightCursor(work);
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_82);
        ResearchGraph_EndSequence(work);
        break;
    }
}

enum {
    PERCENT_STEP_SETUP = 0,
    PERCENT_STEP_SHOW,
};

static void ResearchGraph_SequenceShowPercentages(ResearchGraph *work) {
    switch (ResearchGraph_GetSequenceState(work)) {
    case PERCENT_STEP_SETUP:
        ResearchGraph_SetupPercentages(work);
        ResearchGraph_NextSequenceState(work);
        break;
    case PERCENT_STEP_SHOW:
        if (work->seqFrames % PERCENTAGE_INTERVAL == 0) {
            ResearchGraph_ShowPercentage(work, work->percentagesShown++);
        }
        if (work->percentageCount <= work->percentagesShown) {
            ResearchGraph_EndSequence(work);
        }
        break;
    }
}

enum {
    FLASH_IN_STEP_START = 0,
    FLASH_IN_STEP_WAIT,
};

static void ResearchGraph_SequenceFlashIn(ResearchGraph *work) {
    switch (ResearchGraph_GetSequenceState(work)) {
    case FLASH_IN_STEP_START:
        ResearchGraph_StopPaletteAnim(work, ANIM_BUTTON_DISABLE);
        ResearchGraph_FlashIn(work);
        ResearchGraph_NextSequenceState(work);
        break;
    case FLASH_IN_STEP_WAIT:
        if (ResearchGraph_IsPaletteFadeDone(work)) {
            ResearchGraph_EndSequence(work);
        }
        break;
    }
}

enum {
    FLASH_OUT_STEP_START = 0,
    FLASH_OUT_STEP_WAIT,
};

static void ResearchGraph_SequenceFlashOut(ResearchGraph *work) {
    switch (ResearchGraph_GetSequenceState(work)) {
    case FLASH_OUT_STEP_START:
        ResearchGraph_FlashOut(work);
        ResearchGraph_NextSequenceState(work);
        break;
    case FLASH_OUT_STEP_WAIT:
        if (ResearchGraph_IsPaletteFadeDone(work)) {
            ResearchGraph_UpdateButton(work);
            ResearchGraph_EndSequence(work);
        }
        break;
    }
}

enum {
    UPDATE_TOUCH_STEP_START = 0,
    UPDATE_TOUCH_STEP_WAIT,
    UPDATE_TOUCH_STEP_SWAP,
};

static void ResearchGraph_SequenceUpdateTouch(ResearchGraph *work) {
    switch (ResearchGraph_GetSequenceState(work)) {
    case UPDATE_TOUCH_STEP_START:
        work->updating = TRUE;
        ResearchGraph_ClearNewResults(work);
        ResearchGraph_ResetUpdateFrames(work);
        ResearchGraph_LoadData(work);
        ResearchGraph_FadeButtons(work, FALSE);
        ResearchGraph_SetArrowsVisible(work, FALSE);
        ResearchGraph_LoadGraphBG(work);
        ResearchGraph_PrintAnswer(work);
        ResearchGraph_ShowUpdating(work);
        ResearchGraph_ShowNoAnswers(work);
        ResearchGraph_ShowArrow(work);
        ResearchGraph_UpdateArrows(work);
        ResearchGraph_HidePercentages(work);
        ResearchGraph_SetNextGraphData(work, MODE_TODAY);
        ResearchGraph_SetNextGraphData(work, MODE_TOTAL);
        ResearchGraph_SetGraphDepths(work);
        CircleGraph_SetVisible(ResearchGraph_GetNextGraph(work), TRUE);
        CircleGraph_RequestGrow(ResearchGraph_GetNextGraph(work));
        ResearchGraph_NextSequenceState(work);
        break;
    case UPDATE_TOUCH_STEP_WAIT:
        if (!GFL_SoundPlayerIsActiveAny()) {
            if (work->seqFrames >= UPDATE_FRAMES) {
                ResearchGraph_NextSequenceState(work);
            } else {
                GFL_SoundSEPlay(SEQ_SE_SYS_81);
            }
        }
        break;
    case UPDATE_TOUCH_STEP_SWAP:
        work->updating = FALSE;
        ResearchGraph_SwapGraphs(work);
        CircleGraph_SetVisible(ResearchGraph_GetNextGraph(work), FALSE);
        ResearchGraph_LoadGraphBG(work);
        ResearchGraph_ShowUpdating(work);
        ResearchGraph_PrintAnswer(work);
        ResearchGraph_PrintPlayerAnswer(work);
        ResearchGraph_PrintTotal(work);
        ResearchGraph_ShowArrow(work);
        ResearchGraph_UpdateArrows(work);
        ResearchGraph_UpdateMarker(work);
        ResearchGraph_UpdateLegend(work);
        GFL_SoundSEPlay(SEQ_SE_SYS_82);
        ResearchGraph_EndSequence(work);
        break;
    }
}

enum {
    UPDATE_CURSOR_STEP_START = 0,
    UPDATE_CURSOR_STEP_WAIT,
    UPDATE_CURSOR_STEP_SWAP,
};

static void ResearchGraph_SequenceUpdateCursor(ResearchGraph *work) {
    switch (ResearchGraph_GetSequenceState(work)) {
    case UPDATE_CURSOR_STEP_START:
        work->updating = TRUE;
        ResearchGraph_ClearNewResults(work);
        ResearchGraph_ResetUpdateFrames(work);
        ResearchGraph_LoadData(work);
        ResearchGraph_FadeButtons(work, FALSE);
        ResearchGraph_SetArrowsVisible(work, FALSE);
        ResearchGraph_UnhighlightCursor(work);
        ResearchGraph_LoadGraphBG(work);
        ResearchGraph_PrintAnswer(work);
        ResearchGraph_ShowUpdating(work);
        ResearchGraph_ShowNoAnswers(work);
        ResearchGraph_ShowArrow(work);
        ResearchGraph_UpdateArrows(work);
        ResearchGraph_HidePercentages(work);
        ResearchGraph_SetNextGraphData(work, MODE_TODAY);
        ResearchGraph_SetNextGraphData(work, MODE_TOTAL);
        ResearchGraph_SetGraphDepths(work);
        CircleGraph_SetVisible(ResearchGraph_GetNextGraph(work), TRUE);
        CircleGraph_RequestGrow(ResearchGraph_GetNextGraph(work));
        ResearchGraph_NextSequenceState(work);
        break;
    case UPDATE_CURSOR_STEP_WAIT:
        if (!GFL_SoundPlayerIsActiveAny()) {
            if (work->seqFrames >= UPDATE_FRAMES) {
                ResearchGraph_NextSequenceState(work);
            } else {
                GFL_SoundSEPlay(SEQ_SE_SYS_81);
            }
        }
        break;
    case UPDATE_CURSOR_STEP_SWAP:
        work->updating = FALSE;
        ResearchGraph_SwapGraphs(work);
        CircleGraph_SetVisible(ResearchGraph_GetNextGraph(work), FALSE);
        ResearchGraph_LoadGraphBG(work);
        ResearchGraph_HighlightCursor(work);
        ResearchGraph_ShowUpdating(work);
        ResearchGraph_PrintAnswer(work);
        ResearchGraph_PrintPlayerAnswer(work);
        ResearchGraph_PrintTotal(work);
        ResearchGraph_ShowArrow(work);
        ResearchGraph_UpdateArrows(work);
        ResearchGraph_UpdateMarker(work);
        ResearchGraph_UpdateLegend(work);
        GFL_SoundSEPlay(SEQ_SE_SYS_82);
        ResearchGraph_EndSequence(work);
        break;
    }
}

enum {
    FADE_OUT_STEP_START = 0,
    FADE_OUT_STEP_WAIT,
};

static void ResearchGraph_SequenceFadeOut(ResearchGraph *work) {
    switch (ResearchGraph_GetSequenceState(work)) {
    case FADE_OUT_STEP_START:
        ResearchGraph_FadeOut();
        ResearchGraph_NextSequenceState(work);
        break;
    case FADE_OUT_STEP_WAIT:
        if (!GFL_FadeIsRunning()) {
            ResearchGraph_EndSequence(work);
        }
        break;
    }
}

static void ResearchGraph_SequenceWait(ResearchGraph *work) {
    if (ResearchGraph_GetWait(work) < work->seqFrames) {
        ResearchGraph_EndSequence(work);
    }
}

static void ResearchGraph_SequenceTeardown(ResearchGraph *work) {
    ResearchGraph_RestorePalettes(work);
    ResearchGraph_DeletePaletteAnimes(work);
    ResearchCommon_StopPaletteAnim(work->common);
    ResearchCommon_RestorePalette(work->common);
    ResearchGraph_ResetVBlank(work);
    ResearchGraph_DeletePercentages(work);
    ResearchGraph_DeleteArrow(work);
    ResearchGraph_DeleteGraphs(work);
    ResearchGraph_DeletePaletteFade(work);
    ResearchGraph_FreeBitmaps(work);
    ResearchGraph_DeleteBmpOamActors(work);
    ResearchGraph_DeleteBmpOam(work);
    ResearchGraph_DeleteActors(work);
    ResearchGraph_DeleteUnits(work);
    ResearchGraph_FreeSubObjResource(work);
    ResearchGraph_FreeMainObjResource(work);
    ResearchGraph_DeleteBGFonts(work);
    ResearchGraph_ExitMainText(work);
    ResearchGraph_UnloadMainBG(work);
    ResearchGraph_ExitSubText(work);
    ResearchGraph_UnloadSubBG(work);
    ResearchGraph_ExitBG(work);
    ResearchGraph_DeleteWordSet(work);
    ResearchGraph_FreeMessageData(work);
    ResearchGraph_DeleteFont(work);
    ResearchGraph_SetNext(work, RESEARCH_GRAPH_NEXT_TOP);
    ResearchGraph_PushSequence(work, SEQUENCE_END);
    ResearchGraph_EndSequence(work);
    ResearchGraph_EndComm(work);
    work->active = FALSE;
    work->isEnd = TRUE;
}

static void ResearchGraph_EndSequence(ResearchGraph *work) {
    work->sequenceDone = TRUE;
}

static void ResearchGraph_SetTouchMode(ResearchGraph *work, BOOL touch) {
    ResearchCommon_SetTouchMode(work->common, touch);
}

static void ResearchGraph_SetNext(ResearchGraph *work, u32 next) {
    work->next = next;
}

static u32 ResearchGraph_GetWait(ResearchGraph *work) {
    return work->waitFrames;
}

// The cursor is shown from the start when the screen before was left with it
static u32 ResearchGraph_GetStartSequence(ResearchGraph *work) {
    ResearchCommon *common = work->common;
    u32 previousSequence = ResearchCommon_GetPreviousSequence(common);
    BOOL touch = ResearchCommon_GetTouchMode(common);

    if (previousSequence != RESEARCH_SEQUENCE_INIT && !touch) {
        return SEQUENCE_CURSOR;
    }
    return SEQUENCE_TOUCH;
}

static void ResearchGraph_CountFrame(ResearchGraph *work) {
    work->seqFrames++;
}

static void ResearchGraph_PushSequence(ResearchGraph *work, u32 seq) {
    Queue_Push(work->queue, seq);
}

static void ResearchGraph_UpdateSequence(ResearchGraph *work) {
    if (work->sequenceDone && !Queue_IsEmpty(work->queue)) {
        ResearchGraph_SetSequence(work, Queue_Pop(work->queue));
    }
}

static void ResearchGraph_SetSequence(ResearchGraph *work, u32 seq) {
    work->seq = seq;
    work->sequenceState = 0;
    work->seqFrames = 0;
    work->sequenceDone = FALSE;
}

static u32 ResearchGraph_GetSequenceState(ResearchGraph *work) {
    return work->sequenceState;
}

static void ResearchGraph_NextSequenceState(ResearchGraph *work) {
    work->sequenceState++;
}

// Moves the cursor up, past the places that can't be chosen: the answer and the player's answer until the results are
// shown, and the button after they are
static void ResearchGraph_CursorUp(ResearchGraph *work) {
    BOOL moving = TRUE;

    ResearchGraph_UnhighlightCursor(work);
    ResearchGraph_MoveCursor(work, -1);
    while (moving) {
        if (work->cursor == CURSOR_ANSWER || work->cursor == CURSOR_PLAYER_ANSWER) {
            if (!work->resultsShown || !ResearchGraph_GetQuestionTotal(work)) {
                ResearchGraph_MoveCursor(work, -1);
            } else {
                moving = FALSE;
            }
        } else if (work->cursor == CURSOR_BUTTON) {
            if (work->resultsShown == TRUE || !ResearchGraph_GetQuestionTotal(work)) {
                ResearchGraph_MoveCursor(work, -1);
            } else {
                moving = FALSE;
            }
        } else {
            moving = FALSE;
        }
    }
    ResearchGraph_HighlightCursor(work);
    ResearchGraph_UpdateArrows(work);
    ResearchGraph_UpdateMarker(work);
    ResearchGraph_StartPaletteAnim(work, ANIM_MOVE);
    if (work->cursor == CURSOR_BUTTON) {
        ResearchGraph_MoveToButton(work);
    }
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchGraph_UpdateArrowRects(work);
}

static void ResearchGraph_CursorDown(ResearchGraph *work) {
    BOOL moving = TRUE;

    ResearchGraph_UnhighlightCursor(work);
    ResearchGraph_MoveCursor(work, 1);
    while (moving) {
        if (work->cursor == CURSOR_ANSWER || work->cursor == CURSOR_PLAYER_ANSWER) {
            if (!work->resultsShown || !ResearchGraph_GetQuestionTotal(work)) {
                ResearchGraph_MoveCursor(work, 1);
            } else {
                moving = FALSE;
            }
        } else if (work->cursor == CURSOR_BUTTON) {
            if (work->resultsShown == TRUE || !ResearchGraph_GetQuestionTotal(work)) {
                ResearchGraph_MoveCursor(work, 1);
            } else {
                moving = FALSE;
            }
        } else {
            moving = FALSE;
        }
    }
    ResearchGraph_HighlightCursor(work);
    ResearchGraph_UpdateArrows(work);
    ResearchGraph_UpdateMarker(work);
    ResearchGraph_StartPaletteAnim(work, ANIM_MOVE);
    if (work->cursor == CURSOR_BUTTON) {
        ResearchGraph_MoveToButton(work);
    }
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
    ResearchGraph_UpdateArrowRects(work);
}

static void ResearchGraph_SelectCursor(ResearchGraph *work, int pos) {
    ResearchGraph_MoveCursorTo(work, pos);
    ResearchGraph_StartPaletteAnim(work, ANIM_MOVE);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static void ResearchGraph_MoveCursorTo(ResearchGraph *work, int pos) {
    if ((pos == CURSOR_ANSWER || pos == CURSOR_PLAYER_ANSWER) &&
        (!work->resultsShown || !ResearchGraph_GetQuestionTotal(work))) {
        return;
    }
    ResearchGraph_UnhighlightCursor(work);
    ResearchGraph_SetCursor(work, pos);
    ResearchGraph_HighlightCursor(work);
    ResearchGraph_UpdateArrows(work);
    ResearchGraph_UpdateMarker(work);
    ResearchGraph_UpdateArrowRects(work);
}

static void ResearchGraph_NextQuestion(ResearchGraph *work) {
    if (work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
        CircleGraph_RequestShrink(ResearchGraph_GetGraph(work));
    }
    ResearchGraph_LoadData(work);
    ResearchGraph_ClearNewResults(work);
    ResearchGraph_ChangeQuestion(work, 1);
    work->resultsShown = FALSE;
    ResearchGraph_LoadGraphBG(work);
    ResearchGraph_HighlightCursor(work);
    ResearchGraph_PrintQuestion(work);
    ResearchGraph_PrintQuestionTitle(work);
    ResearchGraph_ResetAnswer(work);
    ResearchGraph_PrintPlayerAnswer(work);
    ResearchGraph_PrintTotal(work);
    ResearchGraph_ShowNoAnswers(work);
    ResearchGraph_HidePercentages(work);
    ResearchGraph_UpdateLegend(work);
    ResearchGraph_UpdateButton(work);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static void ResearchGraph_PreviousQuestion(ResearchGraph *work) {
    if (work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
        CircleGraph_RequestShrink(ResearchGraph_GetGraph(work));
    }
    ResearchGraph_LoadData(work);
    ResearchGraph_ClearNewResults(work);
    ResearchGraph_ChangeQuestion(work, -1);
    work->resultsShown = FALSE;
    ResearchGraph_LoadGraphBG(work);
    ResearchGraph_HighlightCursor(work);
    ResearchGraph_PrintQuestion(work);
    ResearchGraph_PrintQuestionTitle(work);
    ResearchGraph_ResetAnswer(work);
    ResearchGraph_PrintPlayerAnswer(work);
    ResearchGraph_PrintTotal(work);
    ResearchGraph_ShowNoAnswers(work);
    ResearchGraph_HidePercentages(work);
    ResearchGraph_UpdateLegend(work);
    ResearchGraph_UpdateButton(work);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static void ResearchGraph_NextAnswer(ResearchGraph *work) {
    ResearchGraph_ChangeAnswer(work, 1);
    ResearchGraph_PrintAnswer(work);
    ResearchGraph_ShowArrow(work);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static void ResearchGraph_PreviousAnswer(ResearchGraph *work) {
    ResearchGraph_ChangeAnswer(work, -1);
    ResearchGraph_PrintAnswer(work);
    ResearchGraph_ShowArrow(work);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static void ResearchGraph_ResetAnswer(ResearchGraph *work) {
    ResearchGraph_SetFirstAnswerIndex(work);
    ResearchGraph_PrintAnswer(work);
    ResearchGraph_ShowArrow(work);
}

static void ResearchGraph_SelectFirstAnswer(ResearchGraph *work) {
    ResearchGraph_SetFirstAnswer(work);
    ResearchGraph_PrintAnswer(work);
    ResearchGraph_ShowArrow(work);
}

// Switches the graph between today's answers and all of them, shrinking the one shown and growing the other
static void ResearchGraph_ToggleMode(ResearchGraph *work) {
    BOOL shrunk = FALSE;
    u32 mode;

    if (!ResearchGraph_AreGraphsStill(work)) {
        return;
    }

    if (work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
        CircleGraph_RequestShrink(ResearchGraph_GetGraph(work));
        shrunk = TRUE;
    }

    switch (work->mode) {
    case MODE_TODAY:
        mode = MODE_TOTAL;
        break;
    case MODE_TOTAL:
        mode = MODE_TODAY;
        break;
    }
    ResearchGraph_SetMode(work, mode);
    ResearchGraph_LoadGraphBG(work);
    ResearchGraph_HighlightCursor(work);
    ResearchGraph_PrintAnswer(work);
    ResearchGraph_PrintPlayerAnswer(work);
    ResearchGraph_PrintTotal(work);
    ResearchGraph_ShowNoAnswers(work);
    ResearchGraph_ShowUpdating(work);
    ResearchGraph_UpdateLegend(work);
    ResearchGraph_UpdateButton(work);
    ResearchGraph_ShowArrow(work);
    ResearchGraph_HidePercentages(work);

    if (work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
        ResearchGraph_SetupPercentages(work);
        ResearchGraph_ShowPercentages(work);
    }

    if (work->resultsShown && ResearchGraph_GetQuestionTotal(work)) {
        if (shrunk) {
            CircleGraph_SetWait(ResearchGraph_GetGraph(work), 20);
        }
        CircleGraph_RequestGrowFast(ResearchGraph_GetGraph(work));
        CircleGraph_SetVisible(ResearchGraph_GetGraph(work), TRUE);
    }
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static void ResearchGraph_FadeIn(void) {
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 0);
}

static void ResearchGraph_FadeOut(void) {
    GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 0);
}

static void ResearchGraph_MoveCursor(ResearchGraph *work, int dir) {
    work->cursor = (work->cursor + dir + CURSOR_COUNT) % CURSOR_COUNT;
}

static void ResearchGraph_SetCursor(ResearchGraph *work, int pos) {
    work->cursor = pos;
}

// The answer's and the count's areas take the cursor's palette in two parts, around their labels
static void ResearchGraph_HighlightCursor(ResearchGraph *work) {
    switch (work->cursor) {
    case CURSOR_QUESTION:
    case CURSOR_PLAYER_ANSWER:
    case CURSOR_MODE:
        GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_GRAPH, sGraphCursors[work->cursor].tileX,
                                           sGraphCursors[work->cursor].tileY, sGraphCursors[work->cursor].tileWidth,
                                           sGraphCursors[work->cursor].tileHeight, BG_PALETTE_CURSOR);
        break;
    case CURSOR_ANSWER:
        GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_GRAPH, 13, 4, 19, 4, BG_PALETTE_CURSOR);
        GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_GRAPH, 16, 8, 16, 3, BG_PALETTE_CURSOR);
        break;
    case CURSOR_BUTTON:
        ResearchGraph_HighlightButton(work);
        break;
    }
    GFL_BGSystemLoadScript(BG_MAIN_GRAPH);
}

static void ResearchGraph_UnhighlightCursor(ResearchGraph *work) {
    switch (work->cursor) {
    case CURSOR_QUESTION:
    case CURSOR_PLAYER_ANSWER:
    case CURSOR_MODE:
        GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_GRAPH, sGraphCursors[work->cursor].tileX,
                                           sGraphCursors[work->cursor].tileY, sGraphCursors[work->cursor].tileWidth,
                                           sGraphCursors[work->cursor].tileHeight, BG_PALETTE_NORMAL);
        break;
    case CURSOR_ANSWER:
        GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_GRAPH, 13, 4, 19, 4, BG_PALETTE_NORMAL);
        GFL_BGSystemSetScriptPaletteNumber(BG_MAIN_GRAPH, 16, 8, 16, 3, BG_PALETTE_NORMAL);
        break;
    case CURSOR_BUTTON:
        ResearchGraph_UnhighlightButton(work);
        break;
    }
    GFL_BGSystemLoadScript(BG_MAIN_GRAPH);
}

static void ResearchGraph_ChangeQuestion(ResearchGraph *work, int dir) {
    work->question = (work->question + dir + RESEARCH_QUESTION_COUNT) % RESEARCH_QUESTION_COUNT;
}

// Chooses the answer of the graph's first slice, the most given
static void ResearchGraph_SetFirstAnswer(ResearchGraph *work) {
    CircleGraph *graph = ResearchGraph_GetGraph(work);
    int questionId = ResearchGraph_GetQuestionID(work);
    int id = CircleGraph_GetItemId(graph, 0);
    u8 answer = ResearchData_GetAnswerIndex(&work->data, questionId, id);

    work->answer = answer;
}

// Chooses the answer of the slice before or after the chosen one's in the graph
static void ResearchGraph_ChangeAnswer(ResearchGraph *work, int dir) {
    CircleGraph *graph = ResearchGraph_GetGraph(work);
    int questionId = ResearchGraph_GetQuestionID(work);
    int count = ResearchGraph_GetAnswerCount(work);
    int index = CircleGraph_GetItemIndex(graph, ResearchGraph_GetAnswerID(work));
    int id;

    index = (count + (index + dir)) % count;
    id = CircleGraph_GetItemId(graph, index);
    work->answer = ResearchData_GetAnswerIndex(&work->data, questionId, id);
}

static void ResearchGraph_SetFirstAnswerIndex(ResearchGraph *work) {
    work->answer = 0;
}

// The button can be pressed until the results are shown, and only if somebody answered the question
static void ResearchGraph_UpdateButton(ResearchGraph *work) {
    if (work->resultsShown == TRUE || work->updating == TRUE || !ResearchGraph_GetQuestionTotal(work)) {
        if (!ResearchGraph_IsPaletteAnimActive(work, ANIM_BUTTON_DISABLE)) {
            ResearchGraph_DisableButton(work);
        }
    } else {
        if (ResearchGraph_IsPaletteAnimActive(work, ANIM_BUTTON_DISABLE) == TRUE) {
            ResearchGraph_EnableButton(work);
        }
    }
}

static void ResearchGraph_PressButton(ResearchGraph *work) {
    BmpOam_ActorSetPaletteOffset(work->bmpOamActors[BMP_BUTTON], 0);
    ResearchGraph_StopPaletteAnim(work, ANIM_BUTTON_DISABLE);
    ResearchGraph_StopPaletteAnim(work, ANIM_BUTTON_ENABLE);
    ResearchGraph_StartPaletteAnim(work, ANIM_DECIDE);
}

// Darkens the objects' first palette while the graph grows, and brings it back
static void ResearchGraph_FadeButtons(ResearchGraph *work, BOOL restore) {
    if (restore) {
        PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 1, 0, 0, 0, 0, work->tcbManager);
    } else {
        PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 1, 0, 0, 10, 0, work->tcbManager);
    }
}

static void ResearchGraph_HighlightButton(ResearchGraph *work) {
    BmpOam_ActorSetPaletteOffset(work->bmpOamActors[BMP_BUTTON], 0);
    ResearchGraph_StartPaletteAnim(work, ANIM_BUTTON_CURSOR);
}

static void ResearchGraph_UnhighlightButton(ResearchGraph *work) {
    BmpOam_ActorSetPaletteOffset(work->bmpOamActors[BMP_BUTTON], 1);
    ResearchGraph_StopPaletteAnim(work, ANIM_BUTTON_CURSOR);
}

static void ResearchGraph_MoveToButton(ResearchGraph *work) {
    BmpOam_ActorSetPaletteOffset(work->bmpOamActors[BMP_BUTTON], 0);
    ResearchGraph_StartPaletteAnim(work, ANIM_BUTTON_MOVE);
}

static void ResearchGraph_EnableButton(ResearchGraph *work) {
    BmpOam_ActorSetPaletteOffset(work->bmpOamActors[BMP_BUTTON], 1);
    ResearchGraph_StopPaletteAnim(work, ANIM_BUTTON_DISABLE);
    ResearchGraph_StartPaletteAnim(work, ANIM_BUTTON_ENABLE);
}

static void ResearchGraph_DisableButton(ResearchGraph *work) {
    BmpOam_ActorSetPaletteOffset(work->bmpOamActors[BMP_BUTTON], 1);
    ResearchGraph_StartPaletteAnim(work, ANIM_BUTTON_DISABLE);
}

static void ResearchGraph_StartReturnAnim(ResearchGraph *work) {
    ResearchCommon_StartPaletteAnim(work->common, 0);
}

static void ResearchGraph_SwapGraphs(ResearchGraph *work) {
    int i;

    for (i = 0; i < MODE_COUNT; i++) {
        CircleGraph *graph = work->graphs[i];

        work->graphs[i] = work->nextGraphs[i];
        work->nextGraphs[i] = graph;
    }
}

// The centre of a slice is its color blended a third of the way toward white
static void ResearchGraph_SetCenterColor(CircleGraphData *item) {
    u8 green = (item->color[1] + 62) / 3;
    u8 blue = (item->color[2] + 62) / 3;

    item->centerColor[0] = (item->color[0] + 62) / 3;
    item->centerColor[1] = green;
    item->centerColor[2] = blue;
}

// The old graph is drawn behind the new one that grows over it
static void ResearchGraph_SetGraphDepths(ResearchGraph *work) {
    CircleGraph_SetDepth(ResearchGraph_GetGraph(work), -2 * FX16_ONE);
    CircleGraph_SetDepth(ResearchGraph_GetNextGraph(work), 0);
}

static void ResearchGraph_SetGraphData(ResearchGraph *work, u32 mode) {
    CircleGraphData data[RESEARCH_ANSWER_MAX];
    CircleGraph *graph = work->graphs[mode];
    int count = ResearchGraph_GetAnswerCount(work);
    ResearchQuestion *question = &work->data.questions[work->question];
    int i;

    for (i = 0; i < count; i++) {
        ResearchAnswer *answer = &question->answers[i];
        CircleGraphData *item = &data[i];

        item->id = answer->id;
        item->color[0] = answer->red;
        item->color[1] = answer->green;
        item->color[2] = answer->blue;
        ResearchGraph_SetCenterColor(item);
        switch (mode) {
        case MODE_TODAY:
            item->count = answer->todayCount;
            break;
        case MODE_TOTAL:
            item->count = answer->totalCount;
            break;
        }
    }
    CircleGraph_SetData(graph, data, count);
}

static void ResearchGraph_SetNextGraphData(ResearchGraph *work, u32 mode) {
    CircleGraphData data[RESEARCH_ANSWER_MAX];
    CircleGraph *graph = work->nextGraphs[mode];
    int count = ResearchGraph_GetAnswerCount(work);
    ResearchQuestion *question = &work->data.questions[work->question];
    int i;

    for (i = 0; i < count; i++) {
        ResearchAnswer *answer = &question->answers[i];
        CircleGraphData *item = &data[i];

        item->id = answer->id;
        item->color[0] = answer->red;
        item->color[1] = answer->green;
        item->color[2] = answer->blue;
        ResearchGraph_SetCenterColor(item);
        switch (mode) {
        case MODE_TODAY:
            item->count = answer->todayCount;
            break;
        case MODE_TOTAL:
            item->count = answer->totalCount;
            break;
        }
    }
    CircleGraph_SetData(graph, data, count);
}

static void ResearchGraph_UpdateGraphs(ResearchGraph *work) {
    int i;

    for (i = 0; i < MODE_COUNT; i++) {
        CircleGraph_Main(work->graphs[i]);
        CircleGraph_Main(work->nextGraphs[i]);
    }
}

static void ResearchGraph_DrawGraphs(ResearchGraph *work) {
    int i;

    for (i = 0; i < MODE_COUNT; i++) {
        CircleGraph_Draw(work->graphs[i]);
        CircleGraph_Draw(work->nextGraphs[i]);
    }
}

// Draws a square of the chosen answer's color next to its name
static void ResearchGraph_DrawAnswerColor(ResearchGraph *work) {
    if (work->resultsShown && work->updating != TRUE && ResearchGraph_GetQuestionTotal(work)) {
        ResearchData *data = &work->data;
        u8 red = ResearchData_GetAnswerRed(data, work->question, work->answer);
        u8 green = ResearchData_GetAnswerGreen(data, work->question, work->answer);
        u8 blue = ResearchData_GetAnswerBlue(data, work->question, work->answer);

        G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 0, 31, 0);
        G3_Begin(GX_BEGIN_QUADS);
        G3_Color(GX_RGB(red, green, blue));
        G3_Vtx(-0x398, 0x96c, 0);
        G3_Vtx(-0x398, 0xa7a, 0);
        G3_Vtx(-0x25f, 0xa7a, 0);
        G3_Vtx(-0x25f, 0x96c, 0);
        G3_End();
    }
}

// Points the arrow from the answer's name to its slice
static void ResearchGraph_ShowArrow(ResearchGraph *work) {
    int x, y;

    Arrow_Hide(work->arrow);
    // resultsShown is tested twice, as the original reads it again at the end
    if (work->updating != TRUE && work->resultsShown && ResearchGraph_GetQuestionTotal(work) &&
        CircleGraph_GetPercentById(ResearchGraph_GetGraph(work), ResearchGraph_GetAnswerID(work)) &&
        work->resultsShown) {
        CircleGraph_GetLabelScreenPositionById(ResearchGraph_GetGraph(work), ResearchGraph_GetAnswerID(work), &x, &y);
        Arrow_SetPath(work->arrow, 104, 34, x, y);
        Arrow_Start(work->arrow);
    }
}

// Sets up a percentage on each slice of PERCENTAGE_MIN or more, from the last
static void ResearchGraph_SetupPercentages(ResearchGraph *work) {
    // The count goes in the loop's counter first: a loop that starts from a call's result is longer
    int i = ResearchGraph_GetAnswerCount(work);
    CircleGraph *graph = ResearchGraph_GetGraph(work);
    int count = 0;
    int x, y;

    for (i = i - 1; i >= 0; i--) {
        int percent = CircleGraph_GetPercent(graph, i);

        CircleGraph_GetLabelScreenPosition(graph, i, &x, &y);
        if (percent >= PERCENTAGE_MIN) {
            Percentage *percentage = work->percentages[count];

            Percentage_SetValue(percentage, percent);
            Percentage_SetPosition(percentage, x, y);
            count++;
        }
    }
    work->percentageCount = count;
}

static void ResearchGraph_HidePercentages(ResearchGraph *work) {
    int i;

    for (i = 0; i < PERCENTAGE_COUNT; i++) {
        Percentage_SetVisible(work->percentages[i], FALSE);
    }
    work->percentagesShown = 0;
}

static void ResearchGraph_ShowPercentage(ResearchGraph *work, u8 index) {
    Percentage_SetVisible(work->percentages[index], TRUE);
}

static void ResearchGraph_ShowPercentages(ResearchGraph *work) {
    int i;
    int count = work->percentageCount;

    for (i = 0; i < count; i++) {
        ResearchGraph_ShowPercentage(work, i);
    }
}

// The arrows' touch rectangles are 32 pixels square around them
static void ResearchGraph_UpdateArrowRects(ResearchGraph *work) {
    const CursorEntry *entry = &sGraphCursors[work->cursor];
    TouchRect *rect = &work->touchRects[TOUCH_LEFT];

    rect->left = ResearchGraph_ClampU8(entry->x + entry->leftX - 16);
    rect->top = ResearchGraph_ClampU8(entry->y + entry->leftY - 16);
    rect->right = ResearchGraph_ClampU8(rect->left + 32);
    rect->bottom = ResearchGraph_ClampU8(rect->top + 32);

    // The original looks the entry up again for the right arrow
    entry = &sGraphCursors[work->cursor];
    rect = &work->touchRects[TOUCH_RIGHT];
    rect->left = ResearchGraph_ClampU8(entry->x + entry->rightX - 16);
    rect->top = ResearchGraph_ClampU8(entry->y + entry->rightY - 16);
    rect->right = ResearchGraph_ClampU8(rect->left + 32);
    rect->bottom = ResearchGraph_ClampU8(rect->top + 32);
}

// The graph's frame: without the labels of the results until they are shown or while they are updated
static void ResearchGraph_LoadGraphBG(ResearchGraph *work) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, work->heapId);
    u32 fileId;
    void *file;
    NNSG2dScreenData *screen;

    if (work->updating) {
        fileId = 8;
    } else if (!ResearchGraph_GetQuestionTotal(work)) {
        fileId = 6;
    } else if (!work->resultsShown) {
        fileId = 6;
    } else {
        fileId = 7;
    }
    file = GFL_ArcToolReadHeapNew(handle, fileId, work->heapId);
    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(BG_MAIN_GRAPH, screen->rawData, 0, 0, 32, 32);
    GFL_BGSystemLoadScript(BG_MAIN_GRAPH);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchGraph_PrintSurvey(ResearchGraph *work) {
    BGFont_PrintMessage(work->bgFonts[BG_FONT_SURVEY], sGraphSurveyNames[work->data.surveyId]);
}

static void ResearchGraph_PrintQuestion(ResearchGraph *work) {
    BGFont_PrintMessage(work->bgFonts[BG_FONT_QUESTION], sGraphQuestionTexts[ResearchGraph_GetQuestionID(work)]);
}

static void ResearchGraph_PrintQuestionTitle(ResearchGraph *work) {
    BGFont *bgFont = work->bgFonts[BG_FONT_QUESTION_TITLE];

    BGFont_PrintMessage(bgFont, sGraphQuestionTitles[ResearchGraph_GetQuestionID(work)]);
}

// The chosen answer's rank in the graph, name, count and percentage
static void ResearchGraph_PrintAnswer(ResearchGraph *work) {
    BGFont *bgFont = work->bgFonts[BG_FONT_ANSWER];
    CircleGraph *graph = ResearchGraph_GetGraph(work);
    u16 answerId;
    u8 index;
    u32 total;
    u8 percent;
    StringBuf *format;
    StringBuf *name;
    StringBuf *str;

    if (!work->resultsShown || work->updating == TRUE) {
        BGFont_SetVisible(bgFont, FALSE);
        return;
    }
    if (!ResearchGraph_GetQuestionTotal(work)) {
        BGFont_SetVisible(bgFont, FALSE);
        return;
    }

    answerId = ResearchGraph_GetAnswerID(work);
    index = CircleGraph_GetItemIndex(graph, answerId);
    total = ResearchGraph_GetAnswerTotal(work);
    percent = CircleGraph_GetPercentById(graph, answerId);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], 13);
    name = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_DATA_ANSWERS], answerId);
    str = GFL_StringBufCreate(0x80, work->heapId);
    WordSetNumber(work->wordSet, 0, index + 1, 2, 1, 1);
    GFL_WordSetSetStringBuffer(work->wordSet, 1, name, 0, 1, 2);
    WordSetNumber(work->wordSet, 2, total, 5, 1, 1);
    WordSetNumber(work->wordSet, 3, percent, 3, 1, 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, format);
    BGFont_PrintString(bgFont, str);
    BGFont_SetVisible(bgFont, TRUE);
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
    GFL_StringBufFree(name);
}

static void ResearchGraph_PrintPlayerAnswer(ResearchGraph *work) {
    u8 answerId;
    StringBuf *format;
    StringBuf *name;
    StringBuf *str;

    if (!work->resultsShown || !ResearchGraph_GetQuestionTotal(work)) {
        BGFont_SetVisible(work->bgFonts[BG_FONT_PLAYER_ANSWER], FALSE);
        return;
    }

    answerId = ResearchGraph_GetPlayerAnswer(work);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], 14);
    name = GFL_MessageDataLoadStringBufferNew(work->messageData[MESSAGE_DATA_ANSWERS], answerId);
    str = GFL_StringBufCreate(0x80, work->heapId);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
    GFL_WordSetFormatStringBuffer(work->wordSet, str, format);
    BGFont_SetVisible(work->bgFonts[BG_FONT_PLAYER_ANSWER], TRUE);
    BGFont_PrintString(work->bgFonts[BG_FONT_PLAYER_ANSWER], str);
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
    GFL_StringBufFree(name);
}

// How many people answered, today or in all
static void ResearchGraph_PrintTotal(ResearchGraph *work) {
    u32 stringId;
    u32 total;
    WordSet *wordSet;
    StringBuf *format;
    StringBuf *str;

    if (work->resultsShown) {
        switch (work->mode) {
        case MODE_TODAY:
            stringId = 15;
            break;
        case MODE_TOTAL:
            stringId = 17;
            break;
        }
    } else {
        switch (work->mode) {
        case MODE_TODAY:
            stringId = 16;
            break;
        case MODE_TOTAL:
            stringId = 18;
            break;
        }
    }

    total = ResearchGraph_GetQuestionTotal(work);
    wordSet = work->wordSet;
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], stringId);
    str = GFL_StringBufCreate(0x80, work->heapId);
    WordSetNumber(wordSet, 0, total, 6, 1, 1);
    GFL_WordSetFormatStringBuffer(wordSet, str, format);
    BGFont_PrintString(work->bgFonts[BG_FONT_TOTAL], str);
    GFL_StringBufFree(format);
    GFL_StringBufFree(str);
}

static void ResearchGraph_ShowNoAnswers(ResearchGraph *work) {
    if (!ResearchGraph_GetQuestionTotal(work)) {
        BGFont_SetVisible(work->bgFonts[BG_FONT_NO_ANSWERS], TRUE);
    } else {
        BGFont_SetVisible(work->bgFonts[BG_FONT_NO_ANSWERS], FALSE);
    }
}

static void ResearchGraph_ShowUpdating(ResearchGraph *work) {
    if (work->updating) {
        BGFont_SetVisible(work->bgFonts[BG_FONT_UPDATING], TRUE);
    } else {
        BGFont_SetVisible(work->bgFonts[BG_FONT_UPDATING], FALSE);
    }
}

// The arrows on either side of the cursor, except where there is nothing to choose
static void ResearchGraph_UpdateArrows(ResearchGraph *work) {
    const CursorEntry *entry = &sGraphCursors[work->cursor];
    CellActor *left = ResearchGraph_GetActor(work, ACTOR_LEFT);
    CellActor *right = ResearchGraph_GetActor(work, ACTOR_RIGHT);
    CellActorPosition pos;

    if (work->updating == TRUE || work->cursor == CURSOR_PLAYER_ANSWER || work->cursor == CURSOR_BUTTON) {
        CellActor_SetVisible(left, FALSE);
        CellActor_SetVisible(right, FALSE);
        return;
    }

    pos.x = entry->x + entry->leftX;
    pos.y = entry->y + entry->leftY;
    CellActor_SetSurfacePosition(left, &pos, 0);
    pos.x = entry->x + entry->rightX;
    pos.y = entry->y + entry->rightY;
    CellActor_SetSurfacePosition(right, &pos, 0);
    CellActor_SetVisible(left, TRUE);
    CellActor_SetVisible(right, TRUE);
    CellActor_SetAutoAnim(left, TRUE);
    CellActor_SetAutoAnim(right, TRUE);
}

static void ResearchGraph_SetArrowsVisible(ResearchGraph *work, BOOL visible) {
    CellActor *left = ResearchGraph_GetActor(work, ACTOR_LEFT);
    CellActor *right = ResearchGraph_GetActor(work, ACTOR_RIGHT);

    CellActor_SetVisible(left, visible);
    CellActor_SetVisible(right, visible);
}

static void ResearchGraph_UpdateLegend(ResearchGraph *work) {
    if (!work->resultsShown || !ResearchGraph_GetQuestionTotal(work)) {
        CellActor_SetVisible(work->actors[ACTOR_LEGEND], FALSE);
        return;
    }
    CellActor_SetVisible(work->actors[ACTOR_LEGEND], TRUE);
}

// Marks the player's answer in the graph while the cursor is on it
static void ResearchGraph_UpdateMarker(ResearchGraph *work) {
    CellActor *marker = work->actors[ACTOR_MARKER];
    const ResearchActorSetup *entry = &sGraphActors[ACTOR_MARKER];
    u32 answerId;
    int x, y;
    CellActorPosition pos;

    if (!work->resultsShown) {
        CellActor_SetVisible(marker, FALSE);
        return;
    }
    if (work->cursor != CURSOR_PLAYER_ANSWER) {
        CellActor_SetVisible(marker, FALSE);
        return;
    }

    answerId = ResearchGraph_GetPlayerAnswer(work);
    if (!CircleGraph_GetPercentById(ResearchGraph_GetGraph(work), answerId)) {
        CellActor_SetVisible(marker, FALSE);
        return;
    }
    if (answerId == 0) {
        CellActor_SetVisible(marker, FALSE);
        return;
    }

    CircleGraph_GetLabelScreenPositionById(ResearchGraph_GetGraph(work), answerId, &x, &y);
    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(marker, &pos, entry->surface);
    CellActor_SetVisible(marker, TRUE);
    CellActor_SetAutoAnim(marker, TRUE);
    CellActor_SetPlayMode(marker, 2);
}

static void ResearchGraph_ShowButton(ResearchGraph *work) {
    ResearchGraph_SetBmpOamVisible(work, BMP_BUTTON, TRUE);
}

static void ResearchGraph_ShowMessage(ResearchGraph *work) {
    ResearchGraph_SetBmpOamVisible(work, BMP_MESSAGE, TRUE);
}

static void ResearchGraph_HideMessage(ResearchGraph *work) {
    ResearchGraph_SetBmpOamVisible(work, BMP_MESSAGE, FALSE);
}

static void ResearchGraph_SetBmpOamVisible(ResearchGraph *work, u32 index, BOOL visible) {
    BmpOam_ActorSetDrawEnable(work->bmpOamActors[index], visible);
}

static void ResearchGraph_StartPaletteAnim(ResearchGraph *work, u32 index) {
    PaletteAnim_Start(work->animes[index], sGraphPaletteAnimes[index].mode, sGraphPaletteAnimes[index].color);
}

static void ResearchGraph_StopPaletteAnim(ResearchGraph *work, u32 index) {
    PaletteAnim_Stop(work->animes[index]);
}

static BOOL ResearchGraph_IsPaletteAnimActive(ResearchGraph *work, u32 index) {
    return PaletteAnim_IsActive(work->animes[index]);
}

static void ResearchGraph_UpdatePaletteAnimes(ResearchGraph *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Update(work->animes[i]);
    }
}

static void ResearchGraph_UpdateCommonPaletteAnim(ResearchGraph *work) {
    ResearchCommon_UpdatePaletteAnim(work->common);
}

static void ResearchGraph_FlashIn(ResearchGraph *work) {
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 0xffff, 3, 0, 7, 0xffff, work->tcbManager);
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 0xffff, 3, 0, 7, 0xffff, work->tcbManager);
}

static void ResearchGraph_FlashOut(ResearchGraph *work) {
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_BG, 0xffff, 3, 7, 0, 0xffff, work->tcbManager);
    PaletteFade_StartFade(work->paletteFade, 1 << PALFADE_BUFFER_MAIN_OBJ, 0xffff, 3, 7, 0, 0xffff, work->tcbManager);
}

static BOOL ResearchGraph_IsPaletteFadeDone(ResearchGraph *work) {
    if (!PaletteFade_GetActiveMask(work->paletteFade)) {
        return TRUE;
    }
    return FALSE;
}

static void ResearchGraph_VBlank(TCB *tcb, void *data) {
    ResearchGraph *work = data;

    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    PaletteFade_Transfer(work->paletteFade);
}

// New results came in by beacon if today's count of answers saved is no longer the one shown
static void ResearchGraph_CheckNewResults(ResearchGraph *work) {
    if (GameBeaconSystem_PopSurveyUpdated() == TRUE) {
        u16 shown = ResearchGraph_GetQuestionTodayTotal(work);
        u16 saved = ResearchGraph_GetSavedTodayTotal(work);

        if (shown != saved) {
            work->newResults = TRUE;
        }
    }
}

static void ResearchGraph_ClearNewResults(ResearchGraph *work) {
    work->newResults = FALSE;
}

static void ResearchGraph_CountUpdateFrames(ResearchGraph *work) {
    if (work->updateFrames < UPDATE_WAIT_FRAMES) {
        work->updateFrames++;
    } else {
        work->updateReady = TRUE;
    }
}

static void ResearchGraph_ResetUpdateFrames(ResearchGraph *work) {
    work->updateFrames = 0;
    work->updateReady = FALSE;
}

static GameSystem *ResearchGraph_GetGameSystem(ResearchGraph *work) {
    return ResearchCommon_GetGameSystem(work->common);
}

static GameData *ResearchGraph_GetGameData(ResearchGraph *work) {
    return ResearchCommon_GetGameData(work->common);
}

static void ResearchGraph_SetHeapID(ResearchGraph *work, HeapID heapId) {
    work->heapId = heapId;
}

static ResearchCommon *ResearchGraph_GetCommon(ResearchGraph *work) {
    return work->common;
}

static void ResearchGraph_SetCommon(ResearchGraph *work, ResearchCommon *common) {
    work->common = common;
}

static BOOL ResearchGraph_IsForceExit(ResearchGraph *work) {
    return ResearchCommon_IsForceExit(ResearchGraph_GetCommon(work));
}

static void ResearchGraph_SetMode(ResearchGraph *work, u32 mode) {
    work->mode = mode;
}

static CircleGraph *ResearchGraph_GetGraph(ResearchGraph *work) {
    return work->graphs[work->mode];
}

static CircleGraph *ResearchGraph_GetNextGraph(ResearchGraph *work) {
    return work->nextGraphs[work->mode];
}

static BOOL ResearchGraph_AreGraphsStill(ResearchGraph *work) {
    if (CircleGraph_IsMoving(work->graphs[MODE_TODAY]) || CircleGraph_IsMoving(work->graphs[MODE_TOTAL]) ||
        CircleGraph_IsMoving(work->nextGraphs[MODE_TODAY]) || CircleGraph_IsMoving(work->nextGraphs[MODE_TOTAL])) {
        return FALSE;
    }
    return TRUE;
}

static u8 ResearchGraph_GetQuestionID(ResearchGraph *work) {
    return work->data.questions[work->question].id;
}

static u8 ResearchGraph_GetAnswerCount(ResearchGraph *work) {
    return work->data.questions[work->question].answerCount;
}

static u16 ResearchGraph_GetAnswerID(ResearchGraph *work) {
    return work->data.questions[work->question].answers[work->answer].id;
}

// How many people answered the question, today or in all
static u32 ResearchGraph_GetQuestionTotal(ResearchGraph *work) {
    u32 total = 0;

    switch (work->mode) {
    case MODE_TODAY:
        total = ResearchGraph_GetQuestionTodayTotal(work);
        break;
    case MODE_TOTAL:
        total = ResearchGraph_GetQuestionAllTotal(work);
        break;
    }
    return total;
}

static u32 ResearchGraph_GetQuestionTodayTotal(ResearchGraph *work) {
    return work->data.questions[work->question].todayCount;
}

static u32 ResearchGraph_GetQuestionAllTotal(ResearchGraph *work) {
    return work->data.questions[work->question].totalCount;
}

// How many people gave the chosen answer, today or in all
static u32 ResearchGraph_GetAnswerTotal(ResearchGraph *work) {
    switch (work->mode) {
    case MODE_TODAY:
        return ResearchGraph_GetAnswerTodayTotal(work);
    case MODE_TOTAL:
        return ResearchGraph_GetAnswerAllTotal(work);
    }
    return 0;
}

static u32 ResearchGraph_GetAnswerTodayTotal(ResearchGraph *work) {
    return work->data.questions[work->question].answers[work->answer].todayCount;
}

static u32 ResearchGraph_GetAnswerAllTotal(ResearchGraph *work) {
    return work->data.questions[work->question].answers[work->answer].totalCount;
}

// The survey being run, found from its questions, or the first if none matches
static u8 ResearchGraph_GetSurveyID(ResearchGraph *work) {
    int i;
    u8 questions[RESEARCH_QUESTION_COUNT];
    u8 id;
    void *survey = SurveySave_Get(GameData_GetSaveControl(ResearchGraph_GetGameData(work)));

    for (i = 0; i < RESEARCH_QUESTION_COUNT; i++) {
        questions[i] = SurveySave_GetQuestion(survey, i);
    }
    for (id = 0; id < SURVEY_COUNT; id++) {
        if (questions[0] == sGraphSurveyQuestions1[id] && questions[1] == sGraphSurveyQuestions2[id] &&
            questions[2] == sGraphSurveyQuestions3[id]) {
            return id;
        }
    }
    return 0;
}

// The ID of the player's answer to the question, or 0 if the player hasn't answered it
static u8 ResearchGraph_GetPlayerAnswer(ResearchGraph *work) {
    void *answers = SurveySave_GetOwnAnswers(SurveySave_Get(GameData_GetSaveControl(ResearchGraph_GetGameData(work))));
    u8 questionId = ResearchGraph_GetQuestionID(work);
    u16 answer;

    if (questionId == QUESTION_PLAY_TIME) {
        return ResearchGraph_GetPlayTimeAnswer(work);
    }

    answer = SurveySave_ReadAnswer(answers, questionId);
    if (answer == 0) {
        return 0;
    }
    answer--;
    return ResearchData_GetAnswerID(&work->data, work->question, answer);
}

static u8 ResearchGraph_GetPlayTimeAnswer(ResearchGraph *work) {
    u16 hours = PlayTime_GetHours(GameData_GetPlayTime(ResearchGraph_GetGameData(work)));

    if (hours < 10) {
        return ANSWER_PLAY_TIME_FIRST;
    } else if (hours < 20) {
        return ANSWER_PLAY_TIME_FIRST + 1;
    } else if (hours < 30) {
        return ANSWER_PLAY_TIME_FIRST + 2;
    } else if (hours < 40) {
        return ANSWER_PLAY_TIME_FIRST + 3;
    } else if (hours < 50) {
        return ANSWER_PLAY_TIME_FIRST + 4;
    } else if (hours < 60) {
        return ANSWER_PLAY_TIME_FIRST + 5;
    } else if (hours < 70) {
        return ANSWER_PLAY_TIME_FIRST + 6;
    } else if (hours < 80) {
        return ANSWER_PLAY_TIME_FIRST + 7;
    } else if (hours < 90) {
        return ANSWER_PLAY_TIME_FIRST + 8;
    } else if (hours < 100) {
        return ANSWER_PLAY_TIME_FIRST + 9;
    }
    return ANSWER_PLAY_TIME_FIRST + 10;
}

static u32 ResearchGraph_GetSavedTodayTotal(ResearchGraph *work) {
    void *survey = SurveySave_Get(GameData_GetSaveControl(ResearchGraph_GetGameData(work)));

    return SurveySave_GetTodayCount(survey, ResearchGraph_GetQuestionID(work));
}

static u32 ResearchGraph_GetObjResource(ResearchGraph *work, u32 index) {
    return work->objResource[index];
}

static CellActorUnit *ResearchGraph_GetUnit(ResearchGraph *work, u32 index) {
    return work->units[index];
}

static CellActor *ResearchGraph_GetActor(ResearchGraph *work, u32 index) {
    return work->actors[index];
}

static ResearchGraph *ResearchGraph_Alloc(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(ResearchGraph), FALSE, "research_graph.c", 4191);
}

static void ResearchGraph_InitWork(ResearchGraph *work) {
    int i;

    work->seq = SEQUENCE_SETUP;
    work->sequenceState = 0;
    work->sequenceDone = FALSE;
    work->waitFrames = 15;
    work->seqFrames = 0;
    work->updateFrames = 0;
    work->cursor = CURSOR_QUESTION;
    work->active = FALSE;
    work->resultsShown = FALSE;
    work->touchOpened = FALSE;
    work->updating = FALSE;
    work->updateReady = FALSE;
    work->newResults = FALSE;
    work->question = 0;
    work->answer = 0;
    work->mode = MODE_TODAY;
    work->tcbManager = GFL_VBlankGetTCBManager();
    work->percentageCount = 0;
    work->percentagesShown = 0;
    work->next = RESEARCH_GRAPH_NEXT_TOP;
    work->isEnd = FALSE;
    for (i = 0; i < OBJ_RESOURCE_COUNT; i++) {
        work->objResource[i] = 0;
    }
    ResearchGraph_ClearData(work);
    ResearchGraph_ClearQueue(work);
    ResearchGraph_ClearGraphs(work);
    ResearchGraph_ClearArrow(work);
    ResearchGraph_ClearPercentages(work);
    ResearchGraph_ClearMessageData(work);
    ResearchGraph_ClearWordSet(work);
    ResearchGraph_ClearFont(work);
    ResearchGraph_ClearBGFonts(work);
    ResearchGraph_ClearUnits(work);
    ResearchGraph_ClearActors(work);
    ResearchGraph_ClearBitmaps(work);
    ResearchGraph_ClearPaletteFade(work);
    ResearchGraph_ClearPaletteAnimes(work);
}

static void ResearchGraph_Free(ResearchGraph *work) {
    GFL_HeapFree(work);
}

static void ResearchGraph_ClearQueue(ResearchGraph *work) {
    work->queue = NULL;
}

static void ResearchGraph_CreateQueue(ResearchGraph *work) {
    work->queue = Queue_Create(10, work->heapId);
}

static void ResearchGraph_DeleteQueue(ResearchGraph *work) {
    Queue_Delete(work->queue);
}

static void ResearchGraph_ClearFont(ResearchGraph *work) {
    work->font = NULL;
}

static void ResearchGraph_CreateFont(ResearchGraph *work) {
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
}

static void ResearchGraph_DeleteFont(ResearchGraph *work) {
    GFL_FontFree(work->font);
}

static void ResearchGraph_ClearMessageData(ResearchGraph *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        work->messageData[i] = NULL;
    }
}

static void ResearchGraph_LoadMessageData(ResearchGraph *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        work->messageData[i] =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, sGraphMessageFiles[i], work->heapId);
    }
}

static void ResearchGraph_FreeMessageData(ResearchGraph *work) {
    int i;

    for (i = 0; i < MESSAGE_DATA_COUNT; i++) {
        GFL_MessageDataFree(work->messageData[i]);
    }
}

static void ResearchGraph_ClearWordSet(ResearchGraph *work) {
    work->wordSet = NULL;
}

static void ResearchGraph_CreateWordSet(ResearchGraph *work) {
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
}

static void ResearchGraph_DeleteWordSet(ResearchGraph *work) {
    GFL_WordSetSystemFree(work->wordSet);
}

static void ResearchGraph_ClearGraphs(ResearchGraph *work) {
    int i;

    for (i = 0; i < MODE_COUNT; i++) {
        work->graphs[i] = NULL;
        work->nextGraphs[i] = NULL;
    }
}

static void ResearchGraph_CreateGraphs(ResearchGraph *work) {
    int i;

    for (i = 0; i < MODE_COUNT; i++) {
        work->graphs[i] = CircleGraph_Create(work->heapId);
        work->nextGraphs[i] = CircleGraph_Create(work->heapId);
    }
}

static void ResearchGraph_DeleteGraphs(ResearchGraph *work) {
    int i;

    for (i = 0; i < MODE_COUNT; i++) {
        CircleGraph_Delete(work->graphs[i]);
        CircleGraph_Delete(work->nextGraphs[i]);
    }
}

static void ResearchGraph_ClearData(ResearchGraph *work) {
    MI_CpuFill8(&work->data, 0, sizeof(ResearchData));
}

// Reads the survey's questions and the counts of their answers from the save, adding today's to those of before
static void ResearchGraph_LoadData(ResearchGraph *work) {
    void *survey = SurveySave_Get(GameData_GetSaveControl(ResearchGraph_GetGameData(work)));
    int count;
    int q, i;
    u8 surveyId = ResearchGraph_GetSurveyID(work);
    u16 answerIds[RESEARCH_QUESTION_COUNT][RESEARCH_ANSWER_MAX];
    u32 todayCounts[RESEARCH_QUESTION_COUNT][RESEARCH_ANSWER_MAX];
    u32 pastCounts[RESEARCH_QUESTION_COUNT][RESEARCH_ANSWER_MAX];
    u32 todayTotals[RESEARCH_QUESTION_COUNT];
    u32 pastTotals[RESEARCH_QUESTION_COUNT];
    u8 questions[RESEARCH_QUESTION_COUNT];
    u8 answerCounts[RESEARCH_QUESTION_COUNT];

    questions[0] = SurveySave_GetQuestion(survey, 0);
    questions[1] = SurveySave_GetQuestion(survey, 1);
    questions[2] = SurveySave_GetQuestion(survey, 2);
    answerCounts[0] = GetSurveyAnswerMessageIDCount(questions[0]);
    answerCounts[1] = GetSurveyAnswerMessageIDCount(questions[1]);
    answerCounts[2] = GetSurveyAnswerMessageIDCount(questions[2]);
    todayTotals[0] = SurveySave_GetTodayCount(survey, questions[0]);
    todayTotals[1] = SurveySave_GetTodayCount(survey, questions[1]);
    todayTotals[2] = SurveySave_GetTodayCount(survey, questions[2]);
    pastTotals[0] = SurveySave_GetTotalCount(survey, questions[0]);
    pastTotals[1] = SurveySave_GetTotalCount(survey, questions[1]);
    pastTotals[2] = SurveySave_GetTotalCount(survey, questions[2]);

    for (q = 0; q < RESEARCH_QUESTION_COUNT; q++) {
        u8 question = questions[q];

        count = answerCounts[q];
        for (i = 0; i < count; i++) {
            answerIds[q][i] = GetSurveyAnswerMessageID(question, i);
            todayCounts[q][i] = SurveySave_GetTodayAnswerCount(survey, question, i + 1);
            pastCounts[q][i] = SurveySave_GetTotalAnswerCount(survey, question, i + 1);
        }
    }

    work->data.surveyId = surveyId;
    for (q = 0; q < RESEARCH_QUESTION_COUNT; q++) {
        work->data.questions[q].id = questions[q];
        work->data.questions[q].answerCount = answerCounts[q];
        work->data.questions[q].todayCount = todayTotals[q];
        work->data.questions[q].totalCount = todayTotals[q] + pastTotals[q];
        if (work->data.questions[q].totalCount > COUNT_MAX) {
            work->data.questions[q].totalCount = COUNT_MAX;
        }
#ifdef BUGFIX
        for (i = 0; i < answerCounts[q]; i++) {
#else
        // BUG: The answers past the question's count were never loaded, so their uninitialized IDs index the color
        // tables out of bounds. Nothing reads those answers afterwards
        for (i = 0; i < RESEARCH_ANSWER_MAX; i++) {
#endif
            u16 id = answerIds[q][i];

            work->data.questions[q].answers[i].id = id;
            work->data.questions[q].answers[i].red = sGraphAnswerReds[id];
            work->data.questions[q].answers[i].green = sGraphAnswerGreens[id];
            work->data.questions[q].answers[i].blue = sGraphAnswerBlues[id];
            work->data.questions[q].answers[i].todayCount = todayCounts[q][i];
            work->data.questions[q].answers[i].totalCount = todayCounts[q][i] + pastCounts[q][i];
        }
    }
}

static void ResearchGraph_InitTouchRects(ResearchGraph *work) {
    int i;

    for (i = 0; i < TOUCH_RECT_COUNT; i++) {
        work->touchRects[i].left = sGraphTouchRects[i].left;
        work->touchRects[i].right = sGraphTouchRects[i].right;
        work->touchRects[i].top = sGraphTouchRects[i].top;
        work->touchRects[i].bottom = sGraphTouchRects[i].bottom;
    }
}

static void ResearchGraph_ClearArrow(ResearchGraph *work) {
    work->arrow = NULL;
}

static void ResearchGraph_CreateArrow(ResearchGraph *work) {
    ArrowResources resources;

    resources.chars = ResearchGraph_GetObjResource(work, OBJ_RESOURCE_MAIN_CHARS);
    resources.palette = ResearchGraph_GetObjResource(work, OBJ_RESOURCE_MAIN_PALETTE);
    resources.cellAnims = ResearchGraph_GetObjResource(work, OBJ_RESOURCE_MAIN_CELL_ANIMS);
    resources.surface = 0;
    resources.sequences[0] = 0;
    resources.sequences[1] = 1;
    resources.sequences[2] = 2;
    resources.sequences[3] = 3;
    work->arrow = Arrow_Create(work->heapId, &resources);
}

static void ResearchGraph_DeleteArrow(ResearchGraph *work) {
    Arrow_Delete(work->arrow);
}

static void ResearchGraph_ClearPercentages(ResearchGraph *work) {
    int i;

    for (i = 0; i < PERCENTAGE_COUNT; i++) {
        work->percentages[i] = NULL;
    }
}

static void ResearchGraph_CreatePercentages(ResearchGraph *work) {
    int i;
    PercentageResources resources;

    resources.chars = ResearchGraph_GetObjResource(work, OBJ_RESOURCE_MAIN_CHARS);
    resources.palette = ResearchGraph_GetObjResource(work, OBJ_RESOURCE_MAIN_PALETTE);
    resources.cellAnims = ResearchGraph_GetObjResource(work, OBJ_RESOURCE_MAIN_CELL_ANIMS);
    resources.surface = 0;
    resources.digitSequence = 12;
    resources.percentSequence = 13;
    for (i = 0; i < PERCENTAGE_COUNT; i++) {
        work->percentages[i] =
            Percentage_Create(work->heapId, &resources, ResearchGraph_GetUnit(work, UNIT_PERCENTAGES));
        Percentage_SetVisible(work->percentages[i], FALSE);
    }
}

static void ResearchGraph_DeletePercentages(ResearchGraph *work) {
    int i;

    for (i = 0; i < PERCENTAGE_COUNT; i++) {
        Percentage_Delete(work->percentages[i]);
    }
}

static void ResearchGraph_Init3D(void) {
    G3X_Init();
    G3X_InitMtxStack();
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_Identity();
    G3X_AntiAlias(TRUE);
    G3X_EdgeMarking(TRUE);
    G3X_SetEdgeColorTable(sGraphEdgeColors);
}

static void ResearchGraph_InitBG(ResearchGraph *work) {
    GFL_BGSystemSetLCDConfig(&sGraphLCDConfig);
    GFL_BGSystemSet3DBGPriority(2);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_SUB_TITLE, &sGraphBGSubTitle, BGMODE_TEXT);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_SUB_TEXT, &sGraphBGSubText, BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_MAIN_GRAPH, &sGraphBGMainGraph, BGMODE_TEXT);
    GFL_BGSystemCreateBG(RESEARCH_RADAR_BG_MAIN_TEXT, &sGraphBGMainText, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_SUB_BACK, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_SUB_PATTERN, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_SUB_TITLE, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_SUB_TEXT, TRUE);
    GFL_BGSystemSetBGEnabled(BG_MAIN_3D, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_BG_MAIN_FRAME, TRUE);
    GFL_BGSystemSetBGEnabled(BG_MAIN_GRAPH, TRUE);
    GFL_BGSystemSetBGEnabled(RESEARCH_RADAR_BG_MAIN_TEXT, TRUE);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_PLANEMASK_BG1, GX_PLANEMASK_BG0, 7, 15);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_PLANEMASK_BG2, GX_PLANEMASK_BG1, 16, 5);
    BmpWindow_InitAllocator(work->heapId);
}

static void ResearchGraph_ExitBG(ResearchGraph *work) {
    BmpWindow_FreeAllocator();
    GFL_BGSystemReleaseBG(BG_MAIN_3D);
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_MAIN_TEXT);
    GFL_BGSystemReleaseBG(BG_MAIN_GRAPH);
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_SUB_TEXT);
    GFL_BGSystemReleaseBG(RESEARCH_RADAR_BG_SUB_TITLE);
}

static void ResearchGraph_LoadSubBG(ResearchGraph *work) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, work->heapId);
    void *file = GFL_ArcToolReadHeapNew(handle, 13, work->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(RESEARCH_RADAR_BG_SUB_TITLE, screen->rawData, 0, 0, 32, 24);
    GFL_BGSystemLoadScript(RESEARCH_RADAR_BG_SUB_TITLE);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchGraph_UnloadSubBG(ResearchGraph *work) {
}

static void ResearchGraph_InitSubText(ResearchGraph *work) {
    GFL_BGSystemFillChar(RESEARCH_RADAR_BG_SUB_TEXT, 0, 1, 0);
    GFL_BGSystemClearScript(RESEARCH_RADAR_BG_SUB_TEXT);
}

static void ResearchGraph_ExitSubText(ResearchGraph *work) {
    GFL_BGSystemFreeFilledChar(RESEARCH_RADAR_BG_SUB_TEXT, 1, 0);
}

static void ResearchGraph_LoadMainBG(ResearchGraph *work) {
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, work->heapId);
    void *file = GFL_ArcToolReadHeapNew(handle, 7, work->heapId);
    NNSG2dScreenData *screen;

    NNS_G2dGetUnpackedScreenData(file, &screen);
    GFL_BGSystemLoadScriptAreaAll(BG_MAIN_GRAPH, screen->rawData, 0, 0, 32, 32);
    GFL_BGSystemLoadScript(BG_MAIN_GRAPH);
    GFL_HeapFree(file);
    GFL_ArcToolFree(handle);
}

static void ResearchGraph_UnloadMainBG(ResearchGraph *work) {
}

static void ResearchGraph_InitMainText(ResearchGraph *work) {
    GFL_BGSystemFillChar(RESEARCH_RADAR_BG_MAIN_TEXT, 0, 1, 0);
    GFL_BGSystemClearScript(RESEARCH_RADAR_BG_MAIN_TEXT);
}

static void ResearchGraph_ExitMainText(ResearchGraph *work) {
    GFL_BGSystemFreeFilledChar(RESEARCH_RADAR_BG_MAIN_TEXT, 1, 0);
}

static void ResearchGraph_ClearBGFonts(ResearchGraph *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        work->bgFonts[i] = NULL;
    }
}

static void ResearchGraph_CreateBGFonts(ResearchGraph *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        BGFontSetup setup;

        setup.window.bg = sGraphBGFonts[i].window.bg;
        setup.window.x = sGraphBGFonts[i].window.x;
        setup.window.y = sGraphBGFonts[i].window.y;
        setup.window.width = sGraphBGFonts[i].window.width;
        setup.window.height = sGraphBGFonts[i].window.height;
        setup.window.textX = sGraphBGFonts[i].window.textX;
        setup.window.textY = sGraphBGFonts[i].window.textY;
        setup.window.palette = sGraphBGFonts[i].window.palette;
        setup.window.letterColor = sGraphBGFonts[i].window.letterColor;
        setup.window.shadowColor = sGraphBGFonts[i].window.shadowColor;
        setup.window.backColor = sGraphBGFonts[i].window.backColor;
        setup.centered = sGraphBGFonts[i].centered;
        work->bgFonts[i] =
            BGFont_Create(&setup, work->font, work->messageData[sGraphBGFonts[i].messageDataIndex], work->heapId);
        BGFont_PrintMessage(work->bgFonts[i], sGraphBGFonts[i].stringId);
    }
}

static void ResearchGraph_DeleteBGFonts(ResearchGraph *work) {
    int i;

    for (i = 0; i < BG_FONT_COUNT; i++) {
        BGFont_Delete(work->bgFonts[i]);
        work->bgFonts[i] = NULL;
    }
}

static void ResearchGraph_LoadSubObjResource(ResearchGraph *work) {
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

static void ResearchGraph_FreeSubObjResource(ResearchGraph *work) {
    CellActorSystem_FreeChars(work->objResource[OBJ_RESOURCE_SUB_CHARS]);
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_SUB_PALETTE]);
    CellActorSystem_FreeCellAnims(work->objResource[OBJ_RESOURCE_SUB_CELL_ANIMS]);
}

static void ResearchGraph_LoadMainObjResource(ResearchGraph *work) {
    HeapID heapId = work->heapId;
    ArcTool *handle = GFL_ArcSystemCreateFileHandle(ARCID_RESEARCH_RADAR, heapId);
    u32 chars = CellActorSystem_LoadChars(handle, 15, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    u32 palette = CellActorSystem_LoadPlttRange(handle, 16, CELL_ACTOR_VRAM_MAIN, 0xc0, 0, 3, heapId);
    u32 cellAnims = CellActorSystem_LoadCellAnims(handle, 14, 17, heapId);
    ArcTool *commonHandle;
    u32 buttonPalette;

    GFL_ArcToolFree(handle);

    commonHandle = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, heapId);
    buttonPalette = CellActorSystem_LoadPlttRange(commonHandle, 31, CELL_ACTOR_VRAM_MAIN, 0x80, 0, 2, heapId);
    GFL_ArcToolFree(commonHandle);

    work->objResource[OBJ_RESOURCE_MAIN_CHARS] = chars;
    work->objResource[OBJ_RESOURCE_MAIN_PALETTE] = palette;
    work->objResource[OBJ_RESOURCE_BUTTON_PALETTE] = buttonPalette;
    work->objResource[OBJ_RESOURCE_MAIN_CELL_ANIMS] = cellAnims;
}

static void ResearchGraph_FreeMainObjResource(ResearchGraph *work) {
    CellActorSystem_FreeChars(work->objResource[OBJ_RESOURCE_MAIN_CHARS]);
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_MAIN_PALETTE]);
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_BUTTON_PALETTE]);
    CellActorSystem_FreeCellAnims(work->objResource[OBJ_RESOURCE_MAIN_CELL_ANIMS]);
}

static void ResearchGraph_ClearUnits(ResearchGraph *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        work->units[i] = NULL;
    }
}

static void ResearchGraph_CreateUnits(ResearchGraph *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        work->units[i] = CellActorUnit_Create(sGraphUnitCounts[i], sGraphUnitPriorities[i], work->heapId);
    }
}

static void ResearchGraph_DeleteUnits(ResearchGraph *work) {
    int i;

    for (i = 0; i < UNIT_COUNT; i++) {
        CellActorUnit_Delete(work->units[i]);
    }
}

static void ResearchGraph_ClearActors(ResearchGraph *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        work->actors[i] = NULL;
    }
}

static void ResearchGraph_CreateActors(ResearchGraph *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        const ResearchActorSetup *entry = &sGraphActors[i];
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
        unit = ResearchGraph_GetUnit(work, entry->unit);
        chars = ResearchGraph_GetObjResource(work, entry->chars);
        palette = ResearchGraph_GetObjResource(work, entry->palette);
        cellAnims = ResearchGraph_GetObjResource(work, entry->cellAnims);
        work->actors[i] = CellActor_Create(unit, chars, palette, cellAnims, &setup, entry->surface, work->heapId);
        CellActor_SetVisible(work->actors[i], FALSE);
    }
}

static void ResearchGraph_DeleteActors(ResearchGraph *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
}

static void ResearchGraph_ClearBitmaps(ResearchGraph *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        work->bitmaps[i] = NULL;
    }
}

static void ResearchGraph_CreateBitmaps(ResearchGraph *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        work->bitmaps[i] =
            GFL_BitmapCreate(sGraphBitmaps[i].width, sGraphBitmaps[i].height, sGraphBitmaps[i].tileSize, work->heapId);
    }
}

static void ResearchGraph_DrawBitmaps(ResearchGraph *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        const BitmapEntry *entry = &sGraphBitmaps[i];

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

// Draws the button from the tiles of the apps' button, 3 by 3 of them for its corners, edges and middle
static void ResearchGraph_DrawButton(ResearchGraph *work) {
    int tiles[3][20] = {
        { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2 },
        { 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5 },
        { 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 8 },
    };
    const BitmapEntry *entry = &sGraphBitmaps[BMP_BUTTON];
    int x, y;
    GFLBitmap *base;
    u16 color;
    StringBuf *str;

    base = GFL_G2DIOLoadBitmap(entry->arcId, entry->fileId, FALSE, work->heapId);
    for (y = 0; y < 3; y++) {
        for (x = 0; x < 20; x++) {
            GFL_BitmapCopyArea(base, work->bitmaps[BMP_BUTTON], tiles[y][x] % 3 * 8, tiles[y][x] / 3 * 8, x * 8, y * 8,
                               8, 8, 0);
        }
    }
    GFL_BitmapFree(base);

    color = PRINT_COLOR(entry->letterColor, entry->shadowColor, entry->backColor);
    str = GFL_MessageDataLoadStringBufferNew(work->messageData[entry->messageDataIndex], entry->stringId);
    GFL_TextRendererDrawToBitmapEx(work->bitmaps[BMP_BUTTON], entry->textX, entry->textY, str, work->font, color);
    GFL_HeapFree(str);
}

static void ResearchGraph_FreeBitmaps(ResearchGraph *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        GFL_BitmapFree(work->bitmaps[i]);
    }
}

static void ResearchGraph_CreateBmpOam(ResearchGraph *work) {
    work->bmpOamSystem = BmpOam_Init(work->heapId, work->units[UNIT_BMP_OAM]);
}

static void ResearchGraph_DeleteBmpOam(ResearchGraph *work) {
    BmpOam_Exit(work->bmpOamSystem);
}

static void ResearchGraph_CreateBmpOamActors(ResearchGraph *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        BmpOamActorSetup setup;

        setup.bitmap = work->bitmaps[i];
        setup.x = sGraphBmpOams[i].x;
        setup.y = sGraphBmpOams[i].y;
        setup.palette = ResearchGraph_GetObjResource(work, sGraphBmpOams[i].palette);
        setup.paletteOffset = sGraphBmpOams[i].paletteOffset;
        setup.priority = sGraphBmpOams[i].priority;
        setup.bgPriority = sGraphBmpOams[i].bgPriority;
        setup.surface = sGraphBmpOams[i].surface;
        setup.vramType = sGraphBmpOams[i].vramType;
        work->bmpOamActors[i] = BmpOam_ActorAdd(work->bmpOamSystem, &setup);
        BmpOam_ActorSetDrawEnable(work->bmpOamActors[i], FALSE);
        BmpOam_ActorBmpTrans(work->bmpOamActors[i]);
    }
}

static void ResearchGraph_DeleteBmpOamActors(ResearchGraph *work) {
    int i;

    for (i = 0; i < BMP_COUNT; i++) {
        BmpOam_ActorDel(work->bmpOamActors[i]);
    }
}

static void ResearchGraph_ClearPaletteFade(ResearchGraph *work) {
    work->paletteFade = NULL;
}

static void ResearchGraph_CreatePaletteFade(ResearchGraph *work) {
    work->paletteFade = PaletteFade_Create(work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG, 0x200, work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0x200, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_MAIN_BG, 0, 0x200);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_MAIN_OBJ, 0, 0x200);
}

static void ResearchGraph_DeletePaletteFade(ResearchGraph *work) {
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_Free(work->paletteFade);
}

static void ResearchGraph_ClearPaletteAnimes(ResearchGraph *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        work->animes[i] = NULL;
    }
}

static void ResearchGraph_CreatePaletteAnimes(ResearchGraph *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        work->animes[i] = PaletteAnim_Create(work->heapId);
    }
}

static void ResearchGraph_DeletePaletteAnimes(ResearchGraph *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Delete(work->animes[i]);
    }
}

static void ResearchGraph_SetupPaletteAnimes(ResearchGraph *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Setup(work->animes[i], sGraphPaletteAnimes[i].dst, sGraphPaletteAnimes[i].src,
                          sGraphPaletteAnimes[i].count);
    }
}

static void ResearchGraph_RestorePalettes(ResearchGraph *work) {
    int i;

    for (i = 0; i < ANIM_COUNT; i++) {
        PaletteAnim_Restore(work->animes[i]);
    }
}

static void ResearchGraph_ShowCommIcon(ResearchGraph *work) {
    GFL_NetSetIconScreen(TRUE, work->heapId);
}

static void ResearchGraph_SetVBlank(ResearchGraph *work) {
    work->vblankTask = GFL_VBlankTCBAdd(ResearchGraph_VBlank, work, 0);
}

static void ResearchGraph_ResetVBlank(ResearchGraph *work) {
    GFL_TCBRemove(work->vblankTask);
}

static u8 ResearchGraph_ClampU8(int value) {
    if (value < 0) {
        return 0;
    }
    if (value > 255) {
        return 255;
    }
    return value;
}

// Asks the beacon communication to end, so that it starts again
static void ResearchGraph_RequestCommRestart(ResearchGraph *work) {
    GameCommSystem *comm = GSYS_GetGameCommSystem(ResearchGraph_GetGameSystem(work));

    GameCommSystem_SetInResearchGraph(comm, TRUE);
    if (GameCommSystem_BootCheck(comm) == GAME_COMM_NO_INTRUDE) {
        GameCommSystem_ExitRequest(comm);
    }
}

// Starts the communication again once it has ended, and returns whether it has
static BOOL ResearchGraph_RestartComm(ResearchGraph *work) {
    GameSystem *gsys = ResearchGraph_GetGameSystem(work);

    switch (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
    case GAME_COMM_NO_NULL:
        GSYS_TryBootGameComm(gsys);
        return TRUE;
    default:
        return TRUE;
    case GAME_COMM_NO_INTRUDE:
        return FALSE;
    }
}

static void ResearchGraph_EndComm(ResearchGraph *work) {
    GameCommSystem_SetInResearchGraph(GSYS_GetGameCommSystem(ResearchGraph_GetGameSystem(work)), FALSE);
}
