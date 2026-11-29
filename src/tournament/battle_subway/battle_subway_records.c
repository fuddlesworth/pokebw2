#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_battle_subway.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/battle_subway_records.h"
#include "tournament/battle_subway/battle_subway_records.h"

// bsubway_records.c, a descriptive name: the Battle Subway's records screen, overlay 141. It lists the records that the
// Battle Subway's save holds, ten to a page on the main screen's frames, and shows the one under the cursor below

// The steps of the screen
enum {
    STATE_FADE_IN,
    STATE_INPUT,
    STATE_WAIT_BACK,
    STATE_FADE_OUT,
    STATE_WAIT_FADE_OUT,
};

#define RECORDS_PER_PAGE 10
#define MESSAGE_COUNT 7
#define WINDOW_COUNT 18
// The windows that draw the list's frames come first, then the ones for the record under the cursor
#define FRAME_WINDOW_COUNT RECORDS_PER_PAGE
#define INFO_WINDOW_COUNT 8
#define BG_COUNT 5

// The windows of the record under the cursor
enum {
    INFO_WINDOW_TITLE = FRAME_WINDOW_COUNT,
    INFO_WINDOW_RANK,
    INFO_WINDOW_TRAIN_NUMBER,
    INFO_WINDOW_NAME,
    INFO_WINDOW_LOCATION_LABEL,
    INFO_WINDOW_LOCATION,
    INFO_WINDOW_QUOTE_LABEL,
    INFO_WINDOW_QUOTE,
};

// The actors: the cursor, the back button and the page arrows
enum {
    ACTOR_CURSOR,
    ACTOR_BACK,
    ACTOR_ARROW_LEFT,
    ACTOR_ARROW_RIGHT,
    ACTOR_COUNT,
};

// The pages' arrows
enum {
    PAGE_PREVIOUS,
    PAGE_NEXT,
};

// What the touch and key input gives besides the cursor's choices
enum {
    INPUT_PREVIOUS_PAGE,
    INPUT_NEXT_PAGE,
    INPUT_BACK,
    INPUT_NONE = -1,
};

typedef struct {
    u32 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u16 palette;
    u16 baseChar;
} BSubwayRecordsWindow;

typedef struct {
    int x;
    int y;
    int sequence;
    u32 charIndex;
    u32 paletteIndex;
    u32 cellIndex;
} BSubwayRecordsActor;

typedef struct {
    ArcTool *arc;
    BGWindowFrame *frames;
    BSubwayWifiLeader *records;
    Font *font;
    BmpWindow *windows[WINDOW_COUNT];
    PrintWindow printWindows[WINDOW_COUNT];
    PrintQueue *printQueue;
    u8 unkEC[0x8];
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    StringBuf *messages[MESSAGE_COUNT];
    CellActorUnit *clUnits[2];
    CellActor *actors[ACTOR_COUNT];
    u32 objResource[6];
    CursorMove *cursor;
    TCB *vblankTcb;
    BSubwayRecordsParam *param;
    int state;
    u32 unk15C;
    u16 page;
    u16 pageCount;
    int count;
} BSubwayRecordsWork;

static BOOL BSubwayRecords_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BSubwayRecords_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BSubwayRecords_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void BSubwayRecords_VBlank(TCB *tcb, void *data);
static void BSubwayRecords_InitData(BSubwayRecordsWork *work, BSubwayRecordsParam *param);
static void BSubwayRecords_FreeData(BSubwayRecordsWork *work);
static void BSubwayRecords_InitVRAM(void);
static void BSubwayRecords_InitBG(BSubwayRecordsWork *work);
static void BSubwayRecords_FreeBG(BSubwayRecordsWork *work);
static void BSubwayRecords_LoadBG(BSubwayRecordsWork *work);
static void BSubwayRecords_FreeFrames(BSubwayRecordsWork *work);
static void BSubwayRecords_InitObjResource(BSubwayRecordsWork *work);
static void BSubwayRecords_CreateActors(BSubwayRecordsWork *work);
static void BSubwayRecords_FreeObjResource(BSubwayRecordsWork *work);
static void BSubwayRecords_CreateWindows(BSubwayRecordsWork *work);
static void BSubwayRecords_FreeWindows(BSubwayRecordsWork *work);
static void BSubwayRecords_InitText(BSubwayRecordsWork *work);
static void BSubwayRecords_FreeText(BSubwayRecordsWork *work);
static void BSubwayRecords_FlushText(BSubwayRecordsWork *work);
static BOOL BSubwayRecords_RunState(BSubwayRecordsWork *work);
static BOOL BSubwayRecords_StateFadeIn(BSubwayRecordsWork *work);
static BOOL BSubwayRecords_StateInput(BSubwayRecordsWork *work);
static BOOL BSubwayRecords_StateWaitBack(BSubwayRecordsWork *work);
static BOOL BSubwayRecords_StateFadeOut(BSubwayRecordsWork *work);
static BOOL BSubwayRecords_StateWaitFadeOut(BSubwayRecordsWork *work);
static void BSubwayRecords_CreateCursor(BSubwayRecordsWork *work);
static void BSubwayRecords_FreeCursor(BSubwayRecordsWork *work);
static void BSubwayRecords_OnCursorOn(void *work, int pos, int previousPosition);
static void BSubwayRecords_OnCursorOff(void *work, int pos, int previousPosition);
static void BSubwayRecords_OnCursorMove(void *work, int pos, int previousPosition);
static void BSubwayRecords_OnCursorTouch(void *work, int pos, int previousPosition);
static void BSubwayRecords_MoveCursorActor(BSubwayRecordsWork *work, int pos);
static void BSubwayRecords_ShowRecord(BSubwayRecordsWork *work, BSubwayWifiLeader *records, int index);
static int BSubwayRecords_GetInput(BSubwayRecordsWork *work);
static void BSubwayRecords_HandleInput(BSubwayRecordsWork *work, int input);
static void BSubwayRecords_InitPages(BSubwayRecordsWork *work);
static void BSubwayRecords_UpdateArrows(BSubwayRecordsWork *work, int page, int pageCount);
static BOOL BSubwayRecords_StepPage(BSubwayRecordsWork *work, int direction);
static void BSubwayRecords_ShowPage(BSubwayRecordsWork *work, int page);
static int BSubwayRecords_GetPageSize(int page, int pageCount, int count);
static void BSubwayRecords_ShowFrames(BSubwayRecordsWork *work);
static void BSubwayRecords_DrawFrame(BSubwayRecordsWork *work, int index, StringBuf *name, BOOL female);

// Declared in an order that gives the original layout of the data (tools/decomp/rodata_order.py)

static const BSubwayRecordsWindow sBSubwayRecordsWindow5 = { 4, 2, 12, 28, 4, 1, 0xc8 };
static const BSubwayRecordsWindow sBSubwayRecordsWindow4 = { 4, 2, 10, 28, 2, 1, 0x90 };
static const BSubwayRecordsWindow sBSubwayRecordsWindow1 = { 4, 2, 3, 11, 2, 1, 0x44 };
static const BSubwayRecordsWindow sBSubwayRecordsWindow6 = { 4, 2, 16, 16, 2, 1, 0x138 };
static const BSubwayRecordsWindow sBSubwayRecordsWindow7 = { 4, 2, 18, 28, 4, 1, 0x158 };
static const BSubwayRecordsWindow sBSubwayRecordsWindow3 = { 4, 2, 8, 10, 2, 1, 0x7c };
static const BSubwayRecordsWindow sBSubwayRecordsWindow2 = { 4, 13, 3, 17, 2, 1, 0x5a };
static const BSubwayRecordsWindow sBSubwayRecordsWindow0 = { 4, 2, 1, 24, 2, 1, 0x14 };

static const CursorMoveCallbacks sBSubwayRecordsCursorCallbacks = {
    BSubwayRecords_OnCursorOn,
    BSubwayRecords_OnCursorOff,
    BSubwayRecords_OnCursorMove,
    BSubwayRecords_OnCursorTouch,
};

// The buttons under the list: the left and right arrows and the back button
static const TouchRect sBSubwayRecordsTouchRects[] = {
    { 168, 191, 8, 32 },
    { 168, 191, 32, 56 },
    { 168, 191, 232, 255 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const u32 sBSubwayRecordsBGs[BG_COUNT] = { 4, 5, 0, 1, 2 };

static const BGSystemVRAMConfig sBSubwayRecordsVRAMConfig = {
    GX_VRAM_BG_128_B, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_A,  GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

const GameProcFunctions BATTLE_SUBWAY_RECORDS_PROC_FUNCTIONS = {
    BSubwayRecords_Init,
    BSubwayRecords_Main,
    BSubwayRecords_Exit,
};

// Where the list's frames go on their BG: two columns of five
static const int sBSubwayRecordsFramePositions[RECORDS_PER_PAGE][2] = {
    { 1, 0 }, { 17, 0 }, { 1, 4 }, { 17, 4 }, { 1, 8 }, { 17, 8 }, { 1, 12 }, { 17, 12 }, { 1, 16 }, { 17, 16 },
};

static const BSubwayRecordsActor sBSubwayRecordsActors[ACTOR_COUNT] = {
    { 64, 16, 0, 1, 0, 2 },
    { 224, 168, 1, 4, 4, 4 },
    { 8, 168, 4, 4, 4, 4 },
    { 32, 168, 5, 4, 4, 4 },
};

// The cursor's positions: the ten frames, then the end
static const CursorMoveData sBSubwayRecordsCursorData[RECORDS_PER_PAGE + 1] = {
    { 64, 16, 0, 0, 0, 2, 0, 1, { 0, 31, 8, 119 } },         { 192, 16, 0, 0, 1, 3, 0, 1, { 0, 31, 136, 244 } },
    { 64, 48, 0, 0, 0, 4, 2, 3, { 32, 63, 8, 119 } },        { 192, 48, 0, 0, 1, 5, 2, 3, { 32, 63, 136, 244 } },
    { 64, 80, 0, 0, 2, 6, 4, 5, { 64, 95, 8, 119 } },        { 192, 80, 0, 0, 3, 7, 4, 5, { 64, 95, 136, 244 } },
    { 64, 112, 0, 0, 4, 8, 6, 7, { 96, 127, 8, 119 } },      { 192, 112, 0, 0, 5, 9, 6, 7, { 96, 127, 136, 244 } },
    { 64, 144, 0, 0, 6, 8, 8, 9, { 128, 159, 8, 119 } },     { 192, 144, 0, 0, 7, 9, 8, 9, { 128, 159, 136, 244 } },
    { 0, 0, 0, 0, 0, 0, 0, 0, { TOUCH_RECT_END, 0, 0, 0 } },
};

static BOOL (*sBSubwayRecordsStateFuncs[])(BSubwayRecordsWork *work) = {
    BSubwayRecords_StateFadeIn,  BSubwayRecords_StateInput,       BSubwayRecords_StateWaitBack,
    BSubwayRecords_StateFadeOut, BSubwayRecords_StateWaitFadeOut,
};

static const BSubwayRecordsWindow *sBSubwayRecordsWindows[INFO_WINDOW_COUNT] = {
    &sBSubwayRecordsWindow0, &sBSubwayRecordsWindow1, &sBSubwayRecordsWindow2, &sBSubwayRecordsWindow3,
    &sBSubwayRecordsWindow4, &sBSubwayRecordsWindow5, &sBSubwayRecordsWindow6, &sBSubwayRecordsWindow7,
};

static BOOL BSubwayRecords_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BSubwayRecordsWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BATTLE_SUBWAY_RECORDS, 0x20000);
    work = GFL_ProcInitSubsystem(proc, sizeof(BSubwayRecordsWork), HEAPID_BATTLE_SUBWAY_RECORDS);
    MIi_CpuClearFast(0, work, sizeof(BSubwayRecordsWork));
    Wipe_SetScreenCovered(0, 0);
    Wipe_SetScreenCovered(1, 0);
    BSubwayRecords_InitData(work, param);
    BSubwayRecords_InitVRAM();
    BSubwayRecords_InitBG(work);
    BSubwayRecords_LoadBG(work);
    BSubwayRecords_InitObjResource(work);
    BSubwayRecords_CreateActors(work);
    BSubwayRecords_CreateWindows(work);
    BSubwayRecords_InitText(work);
    BSubwayRecords_CreateCursor(work);
    BSubwayRecords_UpdateArrows(work, work->page, work->pageCount);
    BSubwayRecords_ShowPage(work, work->page);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 16, TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_NetSetIconScreen(TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    return TRUE;
}

static BOOL BSubwayRecords_Main(GameProc *proc, u32 *state, void *param, void *data) {
    BSubwayRecordsWork *work = data;

    if (!BSubwayRecords_RunState(work)) {
        return TRUE;
    }
    BSubwayRecords_FlushText(work);
    BGWindowFrame_UpdateMoves(work->frames);
    CellActorSystem_Draw();
    return FALSE;
}

static BOOL BSubwayRecords_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BSubwayRecordsWork *work = data;

    BSubwayRecords_FreeCursor(work);
    BSubwayRecords_FreeText(work);
    BSubwayRecords_FreeWindows(work);
    BSubwayRecords_FreeObjResource(work);
    BSubwayRecords_FreeFrames(work);
    BSubwayRecords_FreeBG(work);
    BSubwayRecords_FreeData(work);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapStatusValidate(HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_HeapDelete(HEAPID_BATTLE_SUBWAY_RECORDS);
    return TRUE;
}

static void BSubwayRecords_VBlank(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
    GFL_BGSystemUpdate();
}

static void BSubwayRecords_InitData(BSubwayRecordsWork *work, BSubwayRecordsParam *param) {
    int i;

    work->param = param;
    work->unk15C = 0;
    work->arc = GFL_ArcSystemCreateFileHandle(ARCID_BSUBWAY_RECORDS, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BATTLE_SUBWAY_RECORDS,
                                                  HEAPID_BATTLE_SUBWAY_RECORDS);
    for (i = 0; i < MESSAGE_COUNT; i++) {
        work->messages[i] = GFL_MessageDataLoadStringBufferNew(work->messageData, i);
        GFL_StringBufGetStringPtr(work->messages[i]);
    }
    work->stringBuffer = GFL_StringBufCreate(0x40, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->wordSet = GFL_WordSetSystemCreate(8, 0x40, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->vblankTcb = GFL_VBlankTCBAdd(BSubwayRecords_VBlank, work, 0);
    work->records =
        BSubwayWifiData_AllocLeaders(GameData_GetBSubwayWifiData(work->param->gameData), HEAPID_BATTLE_SUBWAY_RECORDS);
    work->count = BSubwayWifiLeader_CountList(work->records);
    BSubwayRecords_InitPages(work);
}

static void BSubwayRecords_FreeData(BSubwayRecordsWork *work) {
    int i;

    GFL_HeapFree(work->records);
    for (i = 0; i < MESSAGE_COUNT; i++) {
        GFL_StringBufFree(work->messages[i]);
    }
    GFL_StringBufFree(work->stringBuffer);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->messageData);
    GFL_TCBRemove(work->vblankTcb);
    GFL_ArcToolFree(work->arc);
}

static void BSubwayRecords_InitVRAM(void) {
    GFL_BGSystemSetVRAMBanks(&sBSubwayRecordsVRAMConfig);
    reg_GX_POWCNT = reg_GX_POWCNT & ~REG_GX_POWCNT_DSEL_MASK;
}

static void BSubwayRecords_InitBG(BSubwayRecordsWork *work) {
    u32 i;

    GFL_BGSystemCreate(HEAPID_BATTLE_SUBWAY_RECORDS);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    {
        BGSetup setups[BG_COUNT] = {
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf800), GX_BG_CHARBASE(0x00000), 0x8000,
              GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf000), GX_BG_CHARBASE(0x10000), 0x4000,
              GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf800), GX_BG_CHARBASE(0x00000), 0x4000,
              GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf000), GX_BG_CHARBASE(0x10000), 0x8000,
              GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
            { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xe800), GX_BG_CHARBASE(0x08000), 0x4000,
              GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
        };

        for (i = 0; i < BG_COUNT; i++) {
            u32 bg = sBSubwayRecordsBGs[i];

            GFL_BGSystemCreateBG(bg, &setups[i], BGMODE_TEXT);
            GFL_BGSystemClearScript(bg);
            GFL_BGSystemClearCharCore(bg, BGSYS_TILE_SIZE_16, 0, HEAPID_BATTLE_SUBWAY_RECORDS);
            GFL_BGSystemSetBGEnabled(bg, TRUE);
        }
    }
    GFL_BGSystemSetBGEnabled(6, FALSE);
    GFL_BGSystemSetBGEnabled(7, FALSE);
    GFL_BGSystemSetBGEnabled(3, FALSE);
}

static void BSubwayRecords_FreeBG(BSubwayRecordsWork *work) {
    u32 i;

    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemReleaseBG(sBSubwayRecordsBGs[i]);
    }
    GFL_BGSystemFree();
}

static void BSubwayRecords_LoadBG(BSubwayRecordsWork *work) {
    ArcTool *arc = work->arc;
    ArcTool *uiArc;
    u32 offset;
    int i;

    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 5, 0, 0, TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 5, 0, 0, TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 4, 0, 0, HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, 2, 0, 0, TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0, 2, 0, 0, TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_G2DIOLoadArcNCLRDefault(arc, 2, 0, 0, 0, HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, 1, 0, 0, TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0, 1, 0, 0, TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    uiArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_BGSystemLoadArcNCGRStatic(uiArc, AppMenuCommon_GetBarBgCharFile(), 1, 0, 0, FALSE,
                                  HEAPID_BATTLE_SUBWAY_RECORDS);
    loadBGScreenToVramByFileNoReserveNegAlign(uiArc, AppMenuCommon_GetBarScreenFile(), 1, 0, 0, FALSE,
                                              HEAPID_BATTLE_SUBWAY_RECORDS);
    offset = 0x1c0;
    GFL_G2DIOLoadArcNCLR(uiArc, AppMenuCommon_GetBarBgPaletteFile(), 0, 0, offset, 0x20, HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_BGSystemSetScriptPaletteNumber(1, 0, 21, 32, 3, 14);
    GFL_BGSystemLoadScript(1);
    GFL_ArcToolFree(uiArc);
    offset += 0x20;
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, offset, 0x20, HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, offset, 0x20, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->frames = BGWindowFrame_Create(BGWINFRAME_TRANSFER_VBLANK, RECORDS_PER_PAGE, HEAPID_BATTLE_SUBWAY_RECORDS);
    for (i = 0; i < RECORDS_PER_PAGE; i++) {
        BGWindowFrame_InitFrame(work->frames, i, 1, 14, 4);
        BGWindowFrame_LoadScreenArc(work->frames, i, arc, 3, TRUE);
        BGWindowFrame_Put(work->frames, i, sBSubwayRecordsFramePositions[i][0], sBSubwayRecordsFramePositions[i][1]);
    }
}

static void BSubwayRecords_FreeFrames(BSubwayRecordsWork *work) {
    BGWindowFrame_Delete(work->frames);
}

static void BSubwayRecords_InitObjResource(BSubwayRecordsWork *work) {
    ArcTool *uiArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_BATTLE_SUBWAY_RECORDS);

    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sBSubwayRecordsVRAMConfig,
                           HEAPID_BATTLE_SUBWAY_RECORDS);
    work->clUnits[0] = CellActorUnit_Create(4, 1, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->clUnits[1] = CellActorUnit_Create(2, 1, HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    work->objResource[1] =
        CellActorSystem_LoadChars(work->arc, 7, TRUE, CELL_ACTOR_VRAM_BOTH, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->objResource[0] =
        CellActorSystem_LoadPltt(work->arc, 10, CELL_ACTOR_VRAM_BOTH, 0, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->objResource[2] = CellActorSystem_LoadCellAnims(work->arc, 8, 9, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->objResource[4] = CellActorSystem_LoadChars(uiArc, AppMenuCommon_GetTouchBarCharFile(), FALSE,
                                                     CELL_ACTOR_VRAM_MAIN, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->objResource[3] = CellActorSystem_LoadPlttRange(
        uiArc, AppMenuCommon_GetTouchBarPaletteFile(), CELL_ACTOR_VRAM_MAIN, 0x160, 0, 3, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->objResource[5] =
        CellActorSystem_LoadCellAnims(uiArc, AppMenuCommon_GetTouchBarCellFile(0), AppMenuCommon_GetTouchBarAnimFile(0),
                                      HEAPID_BATTLE_SUBWAY_RECORDS);
    GFL_ArcToolFree(uiArc);
}

static void BSubwayRecords_CreateActors(BSubwayRecordsWork *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        const BSubwayRecordsActor *def = &sBSubwayRecordsActors[i];
        CellActorSetup setup;

        setup.x = def->x;
        setup.y = def->y;
        setup.sequence = def->sequence;
        setup.bgPriority = 0;
        setup.priority = 0;
        work->actors[i] =
            CellActor_Create(work->clUnits[0], work->objResource[def->charIndex], work->objResource[def->paletteIndex],
                             work->objResource[def->cellIndex], &setup, 0, HEAPID_BATTLE_SUBWAY_RECORDS);
        CellActor_SetAutoAnim(work->actors[i], TRUE);
    }
}

static void BSubwayRecords_FreeObjResource(BSubwayRecordsWork *work) {
    CellActorSystem_FreeChars(work->objResource[4]);
    CellActorSystem_FreePltt(work->objResource[3]);
    CellActorSystem_FreeCellAnims(work->objResource[5]);
    CellActorSystem_FreeChars(work->objResource[1]);
    CellActorSystem_FreePltt(work->objResource[0]);
    CellActorSystem_FreeCellAnims(work->objResource[2]);
    CellActorUnit_Delete(work->clUnits[1]);
    CellActorUnit_Delete(work->clUnits[0]);
    CellActorSystem_Delete();
}

static void BSubwayRecords_CreateWindows(BSubwayRecordsWork *work) {
    int i;

    BmpWindow_InitAllocator(HEAPID_BATTLE_SUBWAY_RECORDS);
    for (i = 0; i < INFO_WINDOW_COUNT; i++) {
        const BSubwayRecordsWindow *def = sBSubwayRecordsWindows[i];

        work->windows[FRAME_WINDOW_COUNT + i] =
            BmpWindow_CreateDynamic(def->bg, def->x, def->y, def->width, def->height, def->palette, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[FRAME_WINDOW_COUNT + i]), 0);
        BmpWindow_TransferNow(work->windows[FRAME_WINDOW_COUNT + i]);
    }
    for (i = 0; i < FRAME_WINDOW_COUNT; i++) {
        work->windows[i] = BmpWindow_CreateDynamic(1, 2, 1, 10, 2, 1, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[i]), 4);
    }
}

static void BSubwayRecords_FreeWindows(BSubwayRecordsWork *work) {
    int i;

    for (i = 0; i < FRAME_WINDOW_COUNT; i++) {
        BmpWindow_Free(work->windows[i]);
    }
    for (i = 0; i < INFO_WINDOW_COUNT; i++) {
        BmpWindow_Free(work->windows[FRAME_WINDOW_COUNT + i]);
    }
    BmpWindow_FreeAllocator();
}

static void BSubwayRecords_InitText(BSubwayRecordsWork *work) {
    int i;

    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->printQueue = PrintQueue_CreateDefault(HEAPID_BATTLE_SUBWAY_RECORDS);
    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintWindow_Init(&work->printWindows[i], work->windows[i]);
    }
    PrintWindow_Print(&work->printWindows[INFO_WINDOW_TITLE], work->printQueue, 0, 0,
                      work->messages[BattleSubwayRecords_Text_SuccessiveTrainers], work->font, PRINT_COLOR(15, 14, 0));
    PrintWindow_Print(&work->printWindows[INFO_WINDOW_LOCATION_LABEL], work->printQueue, 0, 0,
                      work->messages[BattleSubwayRecords_Text_Location], work->font, PRINT_COLOR(15, 14, 0));
    PrintWindow_Print(&work->printWindows[INFO_WINDOW_QUOTE_LABEL], work->printQueue, 0, 0,
                      work->messages[BattleSubwayRecords_Text_TrainersQuote], work->font, PRINT_COLOR(15, 14, 0));
}

static void BSubwayRecords_FreeText(BSubwayRecordsWork *work) {
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
}

static void BSubwayRecords_FlushText(BSubwayRecordsWork *work) {
    int i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->printWindows[i], work->printQueue);
    }
}

static BOOL BSubwayRecords_RunState(BSubwayRecordsWork *work) {
    return sBSubwayRecordsStateFuncs[work->state](work);
}

static BOOL BSubwayRecords_StateFadeIn(BSubwayRecordsWork *work) {
    if (GFL_WipeIsFinished()) {
        work->state = STATE_INPUT;
    }
    return TRUE;
}

static BOOL BSubwayRecords_StateInput(BSubwayRecordsWork *work) {
    int input;

    if (!PrintQueue_IsEmpty(work->printQueue)) {
        return TRUE;
    }
    input = BSubwayRecords_GetInput(work);
    if (input == INPUT_NONE) {
        input = CursorMove_UpdatePressed(work->cursor);
        if (input == CURSOR_MOVE_EDGE_LEFT) {
            BSubwayRecords_HandleInput(work, INPUT_PREVIOUS_PAGE);
        } else if (input == CURSOR_MOVE_EDGE_RIGHT) {
            BSubwayRecords_HandleInput(work, INPUT_NEXT_PAGE);
        }
    }
    return TRUE;
}

static BOOL BSubwayRecords_StateWaitBack(BSubwayRecordsWork *work) {
    if (!CellActor_IsAnimActive(work->actors[ACTOR_BACK])) {
        work->state = STATE_FADE_OUT;
    }
    return TRUE;
}

static BOOL BSubwayRecords_StateFadeOut(BSubwayRecordsWork *work) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 16, TRUE, HEAPID_BATTLE_SUBWAY_RECORDS);
    work->state = STATE_WAIT_FADE_OUT;
    return TRUE;
}

static BOOL BSubwayRecords_StateWaitFadeOut(BSubwayRecordsWork *work) {
    if (GFL_WipeIsFinished()) {
        work->state = STATE_FADE_IN;
        return FALSE;
    }
    return TRUE;
}

static void BSubwayRecords_CreateCursor(BSubwayRecordsWork *work) {
    work->cursor = CursorMove_Create(sBSubwayRecordsCursorData, &sBSubwayRecordsCursorCallbacks, work, TRUE, 0,
                                     HEAPID_BATTLE_SUBWAY_RECORDS);
    BSubwayRecords_MoveCursorActor(work, 0);
}

static void BSubwayRecords_FreeCursor(BSubwayRecordsWork *work) {
    CursorMove_Delete(work->cursor);
}

static void BSubwayRecords_OnCursorOn(void *data, int pos, int previousPosition) {
}

static void BSubwayRecords_OnCursorOff(void *data, int pos, int previousPosition) {
}

static void BSubwayRecords_OnCursorMove(void *data, int pos, int previousPosition) {
    BSubwayRecordsWork *work = data;

    BSubwayRecords_ShowRecord(work, work->records, work->page * RECORDS_PER_PAGE + pos);
    BSubwayRecords_MoveCursorActor(work, pos);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static void BSubwayRecords_OnCursorTouch(void *data, int pos, int previousPosition) {
    BSubwayRecordsWork *work = data;

    BSubwayRecords_ShowRecord(work, work->records, work->page * RECORDS_PER_PAGE + pos);
    BSubwayRecords_MoveCursorActor(work, pos);
    GFL_SoundSEPlay(SEQ_SE_SELECT1);
}

static void BSubwayRecords_MoveCursorActor(BSubwayRecordsWork *work, int pos) {
    const CursorMoveData *data = CursorMove_GetData(work->cursor, pos);
    CellActorPosition actorPosition;

    actorPosition.x = data->x;
    actorPosition.y = data->y;
    CellActor_SetSurfacePosition(work->actors[ACTOR_CURSOR], &actorPosition, 0);
}

// Shows a record's name, place, message and numbers in the windows under the list, or clears them for a position past
// the last record
static void BSubwayRecords_ShowRecord(BSubwayRecordsWork *work, BSubwayWifiLeader *records, int index) {
    u32 country = records[index].country;
    u32 area = records[index].area;
    EasyChatData *message = &records[index].message;
    StringBuf *name = GFL_StringBufCreate(0x10, HEAPID_BATTLE_SUBWAY_RECORDS);

    WordSetNumber(work->wordSet, 0, work->param->rank, 2, 0, TRUE);
    WordSetNumber(work->wordSet, 1, work->param->trainNumber, 3, 0, TRUE);
    loadCountryToStringBuffer(work->wordSet, 2, country);
    loadCountryAreaToStringBuffer(work->wordSet, 3, country, area);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[INFO_WINDOW_RANK]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[INFO_WINDOW_TRAIN_NUMBER]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[INFO_WINDOW_NAME]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[INFO_WINDOW_LOCATION]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[INFO_WINDOW_QUOTE]), 0);
    if (index < work->count) {
        u16 color = PRINT_COLOR(15, 14, 0);
        StringBuf *text;

        GFL_StringBufLoadFixedString(name, records[index].name, 8);
        PrintWindow_Print(&work->printWindows[INFO_WINDOW_NAME], work->printQueue, 0, 0, name, work->font, color);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer, work->messages[BattleSubwayRecords_Text_Rank]);
        PrintWindow_Print(&work->printWindows[INFO_WINDOW_RANK], work->printQueue, 0, 0, work->stringBuffer, work->font,
                          color);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer,
                                      work->messages[BattleSubwayRecords_Text_TrainNumber]);
        PrintWindow_Print(&work->printWindows[INFO_WINDOW_TRAIN_NUMBER], work->printQueue, 0, 0, work->stringBuffer,
                          work->font, color);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer,
                                      work->messages[BattleSubwayRecords_Text_Empty]);
        PrintWindow_Print(&work->printWindows[INFO_WINDOW_LOCATION], work->printQueue, 0, 0, work->stringBuffer,
                          work->font, color);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->stringBuffer,
                                      work->messages[BattleSubwayRecords_Text_Empty_2]);
        PrintWindow_Print(&work->printWindows[INFO_WINDOW_LOCATION], work->printQueue, 0, 16, work->stringBuffer,
                          work->font, color);
        text = EasyChatData_ToString(message, HEAPID_BATTLE_SUBWAY_RECORDS);
        PrintWindow_Print(&work->printWindows[INFO_WINDOW_QUOTE], work->printQueue, 0, 0, text, work->font, color);
        GFL_StringBufFree(text);
    } else {
        BmpWindow_Transfer(work->windows[INFO_WINDOW_NAME]);
        BmpWindow_Transfer(work->windows[INFO_WINDOW_LOCATION]);
        BmpWindow_Transfer(work->windows[INFO_WINDOW_QUOTE]);
    }
    GFL_StringBufFree(name);
}

static int BSubwayRecords_GetInput(BSubwayRecordsWork *work) {
    int input = GFL_HIDGetTouchPressedRect(sBSubwayRecordsTouchRects);

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        input = INPUT_BACK;
    }
    BSubwayRecords_HandleInput(work, input);
    return input;
}

static void BSubwayRecords_HandleInput(BSubwayRecordsWork *work, int input) {
    switch (input) {
    case INPUT_PREVIOUS_PAGE:
        if (BSubwayRecords_StepPage(work, input)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetSequence(work->actors[ACTOR_ARROW_LEFT], 12);
            BSubwayRecords_ShowPage(work, work->page);
        }
        break;
    case INPUT_NEXT_PAGE:
        if (BSubwayRecords_StepPage(work, input)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            CellActor_SetSequence(work->actors[ACTOR_ARROW_RIGHT], 13);
            BSubwayRecords_ShowPage(work, work->page);
        }
        break;
    case INPUT_BACK:
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        work->state = STATE_WAIT_BACK;
        CellActor_SetSequence(work->actors[ACTOR_BACK], 9);
        break;
    }
}

static void BSubwayRecords_InitPages(BSubwayRecordsWork *work) {
    work->page = 0;
    work->pageCount = work->count / RECORDS_PER_PAGE;
    if (work->count % RECORDS_PER_PAGE != 0) {
        work->pageCount++;
    }
}

// Shows the page's arrows when there is a page to go to
static void BSubwayRecords_UpdateArrows(BSubwayRecordsWork *work, int page, int pageCount) {
    if (pageCount == 1) {
        CellActor_SetVisible(work->actors[ACTOR_ARROW_LEFT], FALSE);
        CellActor_SetVisible(work->actors[ACTOR_ARROW_RIGHT], FALSE);
        return;
    }
    if (page == 0) {
        CellActor_SetVisible(work->actors[ACTOR_ARROW_LEFT], FALSE);
        CellActor_SetVisible(work->actors[ACTOR_ARROW_RIGHT], TRUE);
    } else if (page != 0 && page < pageCount - 1) {
        CellActor_SetVisible(work->actors[ACTOR_ARROW_LEFT], TRUE);
        CellActor_SetVisible(work->actors[ACTOR_ARROW_RIGHT], TRUE);
    } else if (page == pageCount - 1) {
        CellActor_SetVisible(work->actors[ACTOR_ARROW_LEFT], TRUE);
        CellActor_SetVisible(work->actors[ACTOR_ARROW_RIGHT], FALSE);
    }
}

// Turns the page back or forward if there is one, and returns whether it did
static BOOL BSubwayRecords_StepPage(BSubwayRecordsWork *work, int direction) {
    BOOL moved = FALSE;

    if (direction == PAGE_PREVIOUS) {
        if (work->page != 0) {
            work->page--;
            moved = TRUE;
        }
    } else if (direction == PAGE_NEXT) {
        if (work->page < work->pageCount - 1) {
            work->page++;
            moved = TRUE;
        }
    }
    return moved;
}

static void BSubwayRecords_ShowPage(BSubwayRecordsWork *work, int page) {
    work->page = page;
    BSubwayRecords_UpdateArrows(work, page, work->pageCount);
    BSubwayRecords_ShowFrames(work);
    BSubwayRecords_ShowRecord(work, work->records,
                              work->page * RECORDS_PER_PAGE + CursorMove_GetPosition(work->cursor));
}

// The number of records on a page, which is ten but for the last page
static int BSubwayRecords_GetPageSize(int page, int pageCount, int count) {
    int size = count - page * RECORDS_PER_PAGE;

    if (size > RECORDS_PER_PAGE) {
        size = RECORDS_PER_PAGE;
    }
    return size;
}

static void BSubwayRecords_ShowFrames(BSubwayRecordsWork *work) {
    StringBuf *name = GFL_StringBufCreate(0x10, HEAPID_BATTLE_SUBWAY_RECORDS);
    int size = BSubwayRecords_GetPageSize(work->page, work->pageCount, work->count);
    int i;

    for (i = 0; i < size; i++) {
        GFL_StringBufLoadFixedString(name, work->records[work->page * RECORDS_PER_PAGE + i].name, 8);
        BSubwayRecords_DrawFrame(work, i, name, work->records[work->page * RECORDS_PER_PAGE + i].female);
    }
    for (; i < RECORDS_PER_PAGE; i++) {
        BGWindowFrame_Hide(work->frames, i);
    }
    GFL_StringBufFree(name);
}

static void BSubwayRecords_DrawFrame(BSubwayRecordsWork *work, int index, StringBuf *name, BOOL female) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[index]), 4);
    if (female == FALSE) {
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->windows[index]), 0, 0, name, work->font,
                                       PRINT_COLOR(13, 12, 4));
    } else {
        GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->windows[index]), 0, 0, name, work->font,
                                       PRINT_COLOR(11, 10, 4));
    }
    BmpWindow_FlushChar(work->windows[index]);
    BGWindowFrame_WriteBmpWindow(work->frames, index, work->windows[index]);
    BGWindowFrame_Show(work->frames, index);
}
