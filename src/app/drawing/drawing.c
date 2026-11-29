// The ROM names this file oekaki.c.
#include "types.h"
#include "app/drawing/drawing.h"
#include "communication/union/union_app.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_math_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/drawing_board.h"

// drawing.c, which the ROM names: the drawing board of the Union Room. The parent collects what every member draws
// in a frame and sends it back to all of them, so that each machine draws the same lines; a newcomer gets the
// picture so far in chunks. Names are ours

#define DRAWING_COLOR_TEXT PRINT_COLOR(1, 2, 15)
#define DRAWING_COLOR_NAME_MINE PRINT_COLOR(3, 4, 0)

// Where the top screen's actors are. The SDK's FX32_ONE is a long, which keeps the sum it is in from folding
#define DRAWING_SUB_SURFACE_Y (256 * 0x1000L)

// The brushes are 6 by 6 pixels, in 8 pixel wide rows
#define DRAWING_BRUSH_SIZE 6
#define DRAWING_BRUSH_COUNT 3
#define DRAWING_COLOR_COUNT 8

typedef struct {
    int (*func)(DrawingWork *work, int seq);
    // Whether the sequence still runs in DRAWING_PROC_SEQUENCE_END
    BOOL runsAtEnd;
} DrawingSequence;

typedef struct {
    u16 x;
    u16 y;
    u16 sequence;
} DrawingButtonData;

typedef struct {
    u32 messageId;
    u32 type;
} DrawingMenuItem;

static BOOL Drawing_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Drawing_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Drawing_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void Drawing_VBlank(TCB *tcb, void *data);
static void Drawing_OnJoin(u8 netId, UnionAppMember *member, void *work);
static void Drawing_OnLeave(u8 netId, UnionAppMember *member, void *work);
static void Drawing_SetVRAMBanks(void);
static void Drawing_InitBG(void);
static void Drawing_InitWork(DrawingWork *work);
static void Drawing_FreeWork(DrawingWork *work);
static void Drawing_FreeBG(void);
static void Drawing_LoadGraphics(DrawingWork *work, ArcTool *arc);
static void Drawing_LoadActorResources(DrawingWork *work, ArcTool *arc);
static void Drawing_CreateActors(DrawingWork *work);
static void Drawing_CreateWindows(DrawingWork *work, GameProc *proc);
static void Drawing_FreeWindows(DrawingWork *work);
static void Drawing_SetCursorPosition(CellActor *actor, int x, int y);
static void Drawing_MakeEmptyTouch(DrawingTouchInfo *info, int color, int brush);
static void Drawing_UpdateTouch(DrawingWork *work);
static void Drawing_SetColorButtons(CellActor **buttons, int color);
static void Drawing_SetEndButton(CellActor *actor, BOOL pressed);
static int Drawing_SequenceMain(DrawingWork *work, int seq);
static void Drawing_DrawOthers(DrawingWork *work);
static int Drawing_SequenceNewcomer(DrawingWork *work, int seq);
static int Drawing_SequenceNewcomerWait(DrawingWork *work, int seq);
static int Drawing_SequenceNewcomerEnd(DrawingWork *work, int seq);
static int Drawing_SequenceEndSelectMessageWait(DrawingWork *work, int seq);
static int Drawing_SequenceEndSelect(DrawingWork *work, int seq);
static int Drawing_SequenceEndRequest(DrawingWork *work, int seq);
static int Drawing_SequenceEndAnswerWait(DrawingWork *work, int seq);
static int Drawing_SequenceEndOk(DrawingWork *work, int seq);
static int Drawing_SequenceEndLeave(DrawingWork *work, int seq);
static int Drawing_SequenceEndRefused(DrawingWork *work, int seq);
static int Drawing_SequenceEndMessage(DrawingWork *work, int seq);
static int Drawing_SequenceEndMessageWait(DrawingWork *work, int seq);
static int Drawing_SequenceEndWait(DrawingWork *work, int seq);
static int Drawing_SequenceParentEndSelectMessageWait(DrawingWork *work, int seq);
static int Drawing_SequenceParentEndSelect(DrawingWork *work, int seq);
static void Drawing_SetPlayerName(DrawingWork *work, int index, int netId);
static int Drawing_SequenceParentEndSend(DrawingWork *work, int seq);
static int Drawing_SequenceParentEndMessage(DrawingWork *work, int seq);
static int Drawing_SequenceParentEndMessageWait(DrawingWork *work, int seq);
static int Drawing_SequenceParentEndSyncWait(DrawingWork *work, int seq);
static int Drawing_Sequence21(DrawingWork *work, int seq);
static int Drawing_SequenceNoMembersMessage(DrawingWork *work, int seq);
static int Drawing_SequenceNoMembersMessageWait(DrawingWork *work, int seq);
static int Drawing_SequenceMemberLeft(DrawingWork *work, int seq);
static int Drawing_SequenceMemberLeftMessageWait(DrawingWork *work, int seq);
static int Drawing_SequenceMemberLeftWait(DrawingWork *work, int seq);
static void Drawing_DrawBrush(BmpWindow *window, const u8 *brush, int srcX, int srcY, int width, int height, int x,
                              int y, int brushWidth, int brushHeight);
static void Drawing_DrawLine(BmpWindow *window, const u8 *brush, int x, int y, int *oldX, int *oldY, int penDown,
                             int oldSize);
static void Drawing_SaveOldTouch(DrawingTouchInfo *touch, DrawingOldTouch *old);
static void Drawing_DrawTouches(BmpWindow *window, DrawingTouchInfo *touch, DrawingOldTouch *old, BOOL transfer);
static void Drawing_UpdateCursors(DrawingWork *work);
static void Drawing_UpdatePalette(u16 *angle);
static int Drawing_CountMembers(DrawingWork *work);
static void Drawing_PrintNames(BmpWindow **windows, u16 color, DrawingWork *work);
static void Drawing_SendTouch(DrawingWork *work);
static int Drawing_GetMemberCount(DrawingWork *work);
static BOOL Drawing_UpdateMembers(DrawingWork *work);
static void Drawing_PrintMessage(DrawingWork *work, int messageId, BOOL stream);
static BOOL Drawing_IsMessageDone(DrawingWork *work);
static void Drawing_ClearMessage(DrawingWork *work);
static void Drawing_SetEntry(DrawingWork *work, u8 limit);
static int Drawing_UpdateParent(DrawingWork *work);
static void Drawing_SetNextSequence(DrawingWork *work, int seq);
static void Drawing_UpdateSequence(DrawingWork *work, int procSequence);
static void Drawing_CloseMenu(DrawingWork *work);
static BOOL Drawing_IsMenuAreaTouched(DrawingWork *work);
static void Drawing_MakeTouchInfo(DrawingTouchInfo *info, DrawingTouchData *touchData, int color, int brush);
static int Drawing_CountJoined(DrawingWork *work);
static u32 Drawing_GetJoined(DrawingWork *work);
static void Drawing_ShowScreens(void);
static AppTaskMenu *Drawing_CreateMenu(DrawingWork *work);
static int Drawing_UpdateMenu(DrawingWork *work);
static void Drawing_FreeMenu(DrawingWork *work);
static void Drawing_RecordMetTrainers(DrawingWork *work);
static void Drawing_FlushPrint(DrawingWork *work);
static void Drawing_SendRequest(DrawingWork *work);
static int Drawing_QueuePrevious(DrawingQueue *queue);
static void Drawing_QueueAdvanceChild(DrawingQueue *queue);
static void Drawing_QueueAdvanceParent(DrawingQueue *queue);
static void Drawing_ClearTouchSizes(DrawingTouchInfo *touch);
static void Drawing_QueueNext(DrawingQueue *queue);
static void Drawing_QueuePop(DrawingTouchInfo *touch, DrawingQueue *queue);
static void Drawing_QueuePopAll(DrawingTouchInfo *touch, DrawingQueue *queue);

// The sequences, by DRAWING_SEQ_*
static DrawingSequence sSequenceTable[DRAWING_SEQUENCE_COUNT] = {
    { NULL, TRUE },
    { Drawing_SequenceNewcomer, FALSE },
    { Drawing_SequenceNewcomerWait, FALSE },
    { Drawing_SequenceNewcomerEnd, FALSE },
    { Drawing_SequenceMain, FALSE },
    { Drawing_SequenceEndSelectMessageWait, TRUE },
    { Drawing_SequenceEndSelect, TRUE },
    { Drawing_SequenceEndAnswerWait, TRUE },
    { Drawing_SequenceEndRequest, TRUE },
    { Drawing_SequenceEndOk, TRUE },
    { Drawing_SequenceEndLeave, TRUE },
    { Drawing_SequenceEndRefused, TRUE },
    { Drawing_SequenceEndMessage, TRUE },
    { Drawing_SequenceEndMessageWait, TRUE },
    { Drawing_SequenceEndWait, TRUE },
    { Drawing_SequenceParentEndSelectMessageWait, TRUE },
    { Drawing_SequenceParentEndSelect, TRUE },
    { Drawing_SequenceParentEndSend, TRUE },
    { Drawing_SequenceParentEndMessage, TRUE },
    { Drawing_SequenceParentEndMessageWait, TRUE },
    { Drawing_SequenceParentEndSyncWait, TRUE },
    { Drawing_Sequence21, TRUE },
    { Drawing_SequenceNoMembersMessage, TRUE },
    { Drawing_SequenceNoMembersMessageWait, TRUE },
    { Drawing_SequenceMemberLeft, TRUE },
    { Drawing_SequenceMemberLeftMessageWait, TRUE },
    { Drawing_SequenceMemberLeftWait, TRUE },
};

const GameProcFunctions DRAWING_PROC_FUNCTIONS = { Drawing_Init, Drawing_Main, Drawing_Exit };

enum {
    DRAWING_INIT_SETUP,
    DRAWING_INIT_DONE,
};

// What Drawing_UpdateMenu returns: the menu's answers, or that it still runs
enum {
    DRAWING_MENU_YES,
    DRAWING_MENU_NUMBER,
    DRAWING_MENU_RUNNING,
};

static BOOL Drawing_Init(GameProc *proc, u32 *state, void *param, void *data) {
    DrawingWork *work;
    ArcTool *arc;

    switch (*state) {
    case DRAWING_INIT_SETUP:
        GFL_BGSystemDisableAllA();
        GFL_BGSystemDisableAllB();
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_DRAWING, 0x50000);
        work = GFL_ProcInitSubsystem(proc, sizeof(DrawingWork), HEAPID_DRAWING);
        MI_CpuFill8(work, 0, sizeof(DrawingWork));
        GFL_BGSystemCreate(HEAPID_DRAWING);
        work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_DRAWING);
        work->messageData =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_DRAWING_BOARD, HEAPID_DRAWING);
        work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_DRAWING);
        Drawing_SetVRAMBanks();
        Drawing_InitBG();
        GFL_WipeSet(WIPE_MODE_BOTH, 9, 9, WIPE_COLOR_BLACK, 16, 1, HEAPID_DRAWING);
        work->param = param;
        arc = GFL_ArcSystemCreateFileHandle(ARCID_DRAWING, HEAPID_DRAWING);
        Drawing_LoadGraphics(work, arc);
        work->vblankTcb = GFL_VBlankTCBAdd(Drawing_VBlank, work, 0);
        Drawing_InitWork(work);
        Drawing_LoadActorResources(work, arc);
        Drawing_CreateActors(work);
        Drawing_CreateWindows(work, proc);
        Drawing_ShowScreens();
        DrawingComm_AddCommands(work);
        Drawing_RecordMetTrainers(work);
        GFL_NetSetIconScreen(TRUE, HEAPID_DRAWING);
        GFL_ArcToolFree(arc);
        (*state)++;
        break;
    case DRAWING_INIT_DONE:
        *state = DRAWING_INIT_SETUP;
        return TRUE;
    }
    return FALSE;
}

static BOOL Drawing_Main(GameProc *proc, u32 *state, void *param, void *data) {
    DrawingWork *work = data;

    // The parent forgets the leaving children that are gone
    if (NetSystem_GetNetId() == 0 && work->leavingBits != 0) {
        work->leavingBits &= Drawing_GetJoined(work);
    }
    work->procSequence = *state;
    Drawing_UpdateSequence(work, *state);
    switch (*state) {
    case DRAWING_PROC_SEQUENCE_FADE_IN:
        if (GFL_WipeIsFinished()) {
            UnionApp_SetCallbacks(work->param->app, Drawing_OnJoin, Drawing_OnLeave, work);
            if (NetSystem_GetNetId() == 0) {
                DrawingComm_LimitEntry(work, 1);
            }
            *state = DRAWING_PROC_SEQUENCE_MAIN;
        }
        break;
    case DRAWING_PROC_SEQUENCE_MAIN:
        if (sSequenceTable[work->seq].func != NULL) {
            *state = sSequenceTable[work->seq].func(work, *state);
        }
        Drawing_PrintNames(work->nameWindows, DRAWING_COLOR_TEXT, work);
        if (NetSystem_GetNetId() == 0) {
            int next = Drawing_UpdateParent(work);

            if (*state == DRAWING_PROC_SEQUENCE_MAIN) {
                *state = next;
            }
        }
        Drawing_UpdatePalette(&work->paletteAngle);
        break;
    case DRAWING_PROC_SEQUENCE_END:
        if (sSequenceTable[work->seq].func != NULL && sSequenceTable[work->seq].runsAtEnd) {
            *state = sSequenceTable[work->seq].func(work, *state);
        }
        break;
    case DRAWING_PROC_SEQUENCE_FADE_OUT:
        if (GFL_WipeIsFinished()) {
            NetCommand_RemoveTable(DRAWING_NET_COMMAND_BASE);
            UnionApp_RequestStart(work->param->app);
            *state = DRAWING_PROC_SEQUENCE_START_WAIT;
        }
        break;
    case DRAWING_PROC_SEQUENCE_START_WAIT:
        if (UnionApp_IsStarted(work->param->app)) {
            return TRUE;
        }
        break;
    }
    Drawing_SendRequest(work);
    CellActorSystem_Draw();
    GFL_TCBExManagerUpdate(work->tcbManager);
    Drawing_FlushPrint(work);
    if (GFL_WipeIsFinished() && GFL_NetErrorCheck()) {
        return TRUE;
    }
    return FALSE;
}

enum {
    DRAWING_EXIT_FREE,
    DRAWING_EXIT_DELAY,
    DRAWING_EXIT_WAIT_ALONE,
    DRAWING_EXIT_RELEASE,
};

static BOOL Drawing_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    DrawingWork *work = data;

    switch (*state) {
    case DRAWING_EXIT_FREE:
        GFL_TCBRemove(work->vblankTcb);
        CellActorSystem_FreeChars(work->resources[DRAWING_RESOURCE_SUB].chars);
        CellActorSystem_FreePltt(work->resources[DRAWING_RESOURCE_SUB].palette);
        CellActorSystem_FreeCellAnims(work->resources[DRAWING_RESOURCE_SUB].cellAnims);
        CellActorSystem_FreeChars(work->resources[DRAWING_RESOURCE_COMMON].chars);
        CellActorSystem_FreePltt(work->resources[DRAWING_RESOURCE_COMMON].palette);
        CellActorSystem_FreeCellAnims(work->resources[DRAWING_RESOURCE_COMMON].cellAnims);
        CellActorSystem_FreeChars(work->resources[DRAWING_RESOURCE_MAIN].chars);
        CellActorSystem_FreePltt(work->resources[DRAWING_RESOURCE_MAIN].palette);
        CellActorSystem_FreeCellAnims(work->resources[DRAWING_RESOURCE_MAIN].cellAnims);
        CellActorUnit_Delete(work->actorUnit);
        CellActorSystem_Delete();
        if (work->menu != NULL) {
            Drawing_FreeMenu(work);
        }
        Drawing_FreeWindows(work);
        Drawing_FreeBG();
        GFL_MessageDataFree(work->messageData);
        GFL_WordSetSystemFree(work->wordSet);
        GFL_FontFree(work->font);
        (*state)++;
        break;
    case DRAWING_EXIT_DELAY:
        (*state)++;
        break;
    case DRAWING_EXIT_WAIT_ALONE:
        if (work->waitAlone) {
            if (Drawing_GetJoined(work) == 1) {
                (*state)++;
            }
        } else {
            (*state)++;
        }
        break;
    case DRAWING_EXIT_RELEASE:
        Drawing_FreeWork(work);
        GFL_ProcReleaseSubsystem(proc);
        GFL_HeapDelete(HEAPID_DRAWING);
        return TRUE;
    }
    return FALSE;
}

static void Drawing_VBlank(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
    GFL_BGSystemUpdate();
}

static void Drawing_OnJoin(u8 netId, UnionAppMember *member, void *data) {
    DrawingWork *work = data;

    if (NetSystem_GetNetId() == 0) {
        Drawing_RequestSend(work, DRAWING_NET_COMMAND_NEWCOMER, netId);
    }
    Drawing_RecordMetTrainers(work);
}

static void Drawing_OnLeave(u8 netId, UnionAppMember *member, void *data) {
}

static const BGSystemVRAMConfig sDrawingVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static void Drawing_SetVRAMBanks(void) {
    GFL_BGSystemSetVRAMBanks(&sDrawingVRAMConfig);
}

static void Drawing_InitBG(void) {
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&config);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x10000),
            0x4000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(0);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0),
            0x8000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(1, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(1);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xd800),
            GX_BG_CHARBASE(0x8000),
            0x4000,
            GX_BG_EXTPLTT_01,
            2,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf800),
            GX_BG_CHARBASE(0),
            0x4000,
            GX_BG_EXTPLTT_01,
            0,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
    }
    {
        BGSetup setup = {
            0,
            0,
            0x800,
            0,
            BGRES_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE(0xf000),
            GX_BG_CHARBASE(0x8000),
            0x4000,
            GX_BG_EXTPLTT_01,
            1,
            GX_BG_AREAOVER_XLU,
            FALSE,
        };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
    }
    GFL_BGSystemClearCharCore(0, 0x20, 0, HEAPID_DRAWING);
    GFL_BGSystemClearCharCore(4, 0x20, 0, HEAPID_DRAWING);
    GFL_BGSystemClearCharCore(1, 0x20, 0, HEAPID_DRAWING);
    GFL_BGSystemClearCharCore(5, 0x20, 0, HEAPID_DRAWING);
}

static void Drawing_InitWork(DrawingWork *work) {
    int i;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        work->nameBufs[i] = GFL_StringBufCreate(8, HEAPID_DRAWING);
        work->allTouch[i].size = 0;
        work->oldTouch[i].size = 0;
        work->members[i].member = NULL;
        work->members[i].old = NULL;
    }
    work->endBuf = GFL_StringBufCreate(10, HEAPID_DRAWING);
    work->messageBuf = GFL_StringBufCreate(80, HEAPID_DRAWING);
    work->color = 0;
    work->brush = 1;
    work->banFlag = DRAWING_BAN_NONE;
    work->menuOpen = FALSE;
    work->shareNumber = 2;
    work->shareBit = Drawing_GetJoined(work);
    work->unk9E74 = 0;
    work->waitAlone = FALSE;
    work->seq = DRAWING_SEQUENCE_NONE;
    work->joining = FALSE;
    work->joiningBits = 0;
    work->menu = NULL;
    NetSystem_GetNetId();
    Drawing_SetNextSequence(work, DRAWING_SEQUENCE_MAIN);
    GFL_MessageDataLoadStringBuffer(work->messageData, DrawingBoard_Text_Empty, work->endBuf);
    work->buffer = GFL_HeapAllocate(HEAPID_DRAWING, 0x3c00, FALSE, "oekaki.c", 0x31d);
    work->memberCount = 0;
}

static void Drawing_FreeWork(DrawingWork *work) {
    int i;

    GFL_HeapFree(work->buffer);
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        GFL_StringBufFree(work->nameBufs[i]);
    }
    GFL_StringBufFree(work->messageBuf);
    GFL_StringBufFree(work->endBuf);
}

static void Drawing_FreeBG(void) {
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

static void Drawing_LoadGraphics(DrawingWork *work, ArcTool *arc) {
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_MAIN_BG, 0, 12 * 0x20, HEAPID_DRAWING);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_SUB_BG, 0, 12 * 0x20, HEAPID_DRAWING);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 13 * 0x20, 0x20, HEAPID_DRAWING);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 13 * 0x20, 0x20, HEAPID_DRAWING);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, 2, 0, 0x2000, FALSE, HEAPID_DRAWING);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 2, 0, 0x600, FALSE, HEAPID_DRAWING);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 5, 0, 0x2000, FALSE, HEAPID_DRAWING);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, 5, 0, 0x600, FALSE, HEAPID_DRAWING);
    LoadSystemMessageBox(0, 1, 10, 0, HEAPID_DRAWING);
    LoadSystemMessageBox(0, 31, 11, 0, HEAPID_DRAWING);
}

static void Drawing_LoadActorResources(DrawingWork *work, ArcTool *arc) {
    ArcTool *commonArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_DRAWING);

    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sDrawingVRAMConfig, HEAPID_DRAWING);
    work->actorUnit = CellActorUnit_Create(53, 1, HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_MAIN].chars = CellActorSystem_LoadChars(arc, 3, FALSE, 0, HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_MAIN].palette = CellActorSystem_LoadPltt(arc, 0, 0, 0, HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_MAIN].cellAnims = CellActorSystem_LoadCellAnims(arc, 5, 8, HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_COMMON].chars =
        CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetTouchBarCharFile(), FALSE, 0, HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_COMMON].palette = CellActorSystem_LoadPlttRange(
        commonArc, AppMenuCommon_GetTouchBarPaletteFile(), 0, 11 * 0x20, 0, 3, HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_COMMON].cellAnims = CellActorSystem_LoadCellAnims(
        commonArc, AppMenuCommon_GetTouchBarCellFile(0), AppMenuCommon_GetTouchBarAnimFile(0), HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_SUB].chars = CellActorSystem_LoadChars(arc, 3, FALSE, 1, HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_SUB].palette = CellActorSystem_LoadPltt(arc, 0, 1, 0, HEAPID_DRAWING);
    work->resources[DRAWING_RESOURCE_SUB].cellAnims = CellActorSystem_LoadCellAnims(arc, 5, 8, HEAPID_DRAWING);
    GFL_ArcToolFree(commonArc);
}

// Where the buttons are, and their animations
static const DrawingButtonData sButtonData[DRAWING_BUTTON_COUNT] = {
    { 12, 172, 5 },   { 36, 172, 7 },   { 60, 172, 9 },   { 84, 172, 11 }, { 108, 172, 13 }, { 132, 172, 15 },
    { 156, 172, 17 }, { 180, 172, 19 }, { 224, 171, 21 }, { 20, 9, 29 },   { 36, 9, 32 },    { 52, 9, 33 },
};

static void Drawing_CreateActors(DrawingWork *work) {
    CellActorSetup setup;
    int i;

    setup.x = 0;
    setup.y = 0;
    setup.sequence = 0;
    setup.priority = 1;
    setup.bgPriority = 1;
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        setup.x = i * 40 + 24;
        setup.y = 64;
        work->cursors[i] =
            CellActor_Create(work->actorUnit, work->resources[DRAWING_RESOURCE_MAIN].chars,
                             work->resources[DRAWING_RESOURCE_MAIN].palette,
                             work->resources[DRAWING_RESOURCE_MAIN].cellAnims, &setup, 0, HEAPID_DRAWING);
        CellActor_SetAutoAnim(work->cursors[i], TRUE);
        CellActor_SetSequence(work->cursors[i], i);
        CellActor_SetVisible(work->cursors[i], FALSE);
    }
    for (i = 0; i < DRAWING_BUTTON_COUNT; i++) {
        setup.x = sButtonData[i].x;
        setup.y = sButtonData[i].y;
        work->buttons[i] =
            CellActor_Create(work->actorUnit, work->resources[DRAWING_RESOURCE_MAIN].chars,
                             work->resources[DRAWING_RESOURCE_MAIN].palette,
                             work->resources[DRAWING_RESOURCE_MAIN].cellAnims, &setup, 0, HEAPID_DRAWING);
        CellActor_SetAutoAnim(work->buttons[i], TRUE);
        CellActor_SetSequence(work->buttons[i], sButtonData[i].sequence);
        if (i >= DRAWING_BUTTON_END) {
            CellActor_SetBgPriority(work->buttons[i], 2);
        }
    }
    CellActor_SetSequence(work->buttons[0], 6);
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        setup.x = 24;
        setup.y = i * 32 + 32 + DRAWING_SUB_SURFACE_Y;
        work->nameActors[i] = CellActor_Create(
            work->actorUnit, work->resources[DRAWING_RESOURCE_SUB].chars, work->resources[DRAWING_RESOURCE_SUB].palette,
            work->resources[DRAWING_RESOURCE_SUB].cellAnims, &setup, 1, HEAPID_DRAWING);
        CellActor_SetAutoAnim(work->nameActors[i], TRUE);
        CellActor_SetSequence(work->nameActors[i], i);
        CellActor_SetPriority(work->nameActors[i], 1);
        CellActor_SetVisible(work->nameActors[i], FALSE);
    }
    setup.x = 212;
    setup.y = 160;
    work->endButton = CellActor_Create(work->actorUnit, work->resources[DRAWING_RESOURCE_COMMON].chars,
                                       work->resources[DRAWING_RESOURCE_COMMON].palette,
                                       work->resources[DRAWING_RESOURCE_COMMON].cellAnims, &setup, 0, HEAPID_DRAWING);
    CellActor_SetAutoAnim(work->endButton, TRUE);
    CellActor_SetSequence(work->endButton, 1);
    CellActor_SetVisible(work->endButton, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void Drawing_CreateWindows(DrawingWork *work, GameProc *proc) {
    int i;

    BmpWindow_InitAllocator(HEAPID_DRAWING);
    work->messageWindow = BmpWindow_CreateDynamic(0, 2, 1, 27, 4, 13, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    PrintWindow_Init(&work->messagePrint, work->messageWindow);
    work->drawWindow = BmpWindow_CreateDynamic(1, 1, 2, 30, 15, 0, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->drawWindow), 2);
    work->tcbManager = GFL_TCBExManagerCreate(HEAPID_DRAWING, HEAPID_DRAWING, 32, 32);
    work->nameQueue = PrintQueue_CreateDefault(HEAPID_DRAWING);
    work->printQueue = PrintQueue_CreateDefault(HEAPID_DRAWING);
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        work->nameWindows[i] = BmpWindow_CreateDynamic(4, 5, i * 4 + 3, 10, 2, 13, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(work->nameWindows[i]), 0);
        PrintWindow_Init(&work->namePrint[i], work->nameWindows[i]);
        BmpWindow_TransferNow(work->nameWindows[i]);
    }
    Drawing_PrintNames(work->nameWindows, DRAWING_COLOR_TEXT, work);
}

static void Drawing_FreeWindows(DrawingWork *work) {
    int i;

    GFL_TCBExManagerFreeTasks(work->tcbManager);
    GFL_TCBExManagerFree(work->tcbManager);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    PrintQueue_Clear(work->nameQueue);
    PrintQueue_Free(work->nameQueue);
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        BmpWindow_Free(work->nameWindows[i]);
    }
    BmpWindow_Free(work->drawWindow);
    BmpWindow_Free(work->messageWindow);
    BmpWindow_FreeAllocator();
}

// Puts a pen's tip at a point
static void Drawing_SetCursorPosition(CellActor *actor, int x, int y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y - 8;
    CellActor_SetPosition(actor, &pos);
}

// The touch of a frame in which the pen is up
static void Drawing_MakeEmptyTouch(DrawingTouchInfo *info, int color, int brush) {
    DrawingTouchData touchData;

    touchData.size = 0;
    touchData.points[0].x = 0;
    touchData.points[0].y = 0;
    Drawing_MakeTouchInfo(info, &touchData, color, brush);
}

// The picture
static const TouchRect sDrawAreaRects[] = {
    { 16, 136, 8, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The buttons, in the order of DRAWING_BUTTON_*
static const TouchRect sDrawingButtonRects[] = {
    { 150, 189, 0, 23 },         { 150, 189, 24, 47 },   { 150, 189, 48, 71 },   { 150, 189, 72, 95 },
    { 150, 189, 96, 119 },       { 150, 189, 120, 143 }, { 150, 189, 144, 167 }, { 150, 189, 168, 191 },
    { 150, 189, 192, 255 },      { 1, 13, 14, 26 },      { 1, 13, 30, 42 },      { 1, 13, 46, 58 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// Handles the buttons, and queues what the player draws this frame
static void Drawing_UpdateTouch(DrawingWork *work) {
    DrawingTouchData touchData;
    u32 cursorX;
    u32 cursorY;
    DrawingTouchInfo info;
    u32 x;
    u32 y;
    BOOL endPressed = FALSE;
    int button;
    int drawArea;

    button = GFL_HIDGetTouchPressedRect(sDrawingButtonRects);
    if (button != TOUCH_RECT_NONE) {
        switch (button) {
        case DRAWING_BUTTON_COLOR:
        case DRAWING_BUTTON_COLOR + 1:
        case DRAWING_BUTTON_COLOR + 2:
        case DRAWING_BUTTON_COLOR + 3:
        case DRAWING_BUTTON_COLOR + 4:
        case DRAWING_BUTTON_COLOR + 5:
        case DRAWING_BUTTON_COLOR + 6:
        case DRAWING_BUTTON_COLOR + 7:
            if (work->color != button) {
                work->color = button;
                Drawing_SetColorButtons(work->buttons, button);
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            break;
        case DRAWING_BUTTON_END:
            if (work->seq == DRAWING_SEQUENCE_MAIN) {
                if (NetSystem_GetNetId() == 0) {
                    // Not while a member that joined has yet to get the picture
                    if (work->shareBit != Drawing_GetJoined(work)) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT4);
                    } else {
                        work->banFlag = DRAWING_BAN_ON;
                        Drawing_PrintMessage(work, DrawingBoard_Text_WouldLikeStopDrawing, TRUE);
                        endPressed = TRUE;
                        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_SELECT_MESSAGE_WAIT);
                        Drawing_SetEndButton(work->endButton, TRUE);
                        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                    }
                } else {
                    // Nor while the parent has its menu open
                    if (work->allTouch[0].banFlag == DRAWING_BAN_ON) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT4);
                    } else {
                        Drawing_PrintMessage(work, DrawingBoard_Text_WouldLikeStopDrawing, TRUE);
                        endPressed = TRUE;
                        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_SELECT_MESSAGE_WAIT);
                        Drawing_SetEndButton(work->endButton, TRUE);
                        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                    }
                }
            }
            break;
        case DRAWING_BUTTON_BRUSH:
        case DRAWING_BUTTON_BRUSH + 1:
        case DRAWING_BUTTON_BRUSH + 2: {
            int i;

            for (i = 0; i < DRAWING_BRUSH_COUNT; i++) {
                if (button - DRAWING_BUTTON_BRUSH == i) {
                    CellActor_SetSequence(work->buttons[DRAWING_BUTTON_BRUSH + i], i * 2 + 30);
                } else {
                    CellActor_SetSequence(work->buttons[DRAWING_BUTTON_BRUSH + i], i * 2 + 29);
                }
            }
            if (work->brush != button - DRAWING_BUTTON_BRUSH) {
                work->brush = button - DRAWING_BUTTON_BRUSH;
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            break;
        }
        }
    }

    // The player's own pen
    drawArea = GFL_HIDGetTouchHeldRect(sDrawAreaRects);
    CellActor_SetVisible(work->cursors[NetSystem_GetNetId()], FALSE);
    if (drawArea != TOUCH_RECT_NONE) {
        GFL_HIDGetTouchHeldPoint(&cursorX, &cursorY);
        Drawing_SetCursorPosition(work->cursors[NetSystem_GetNetId()], cursorX, cursorY);
        CellActor_SetVisible(work->cursors[NetSystem_GetNetId()], TRUE);
    }

    x = 0;
    y = 0;
    if (GFL_HIDIsTouchHeld() == TRUE) {
        // A line from the point of the frame before
        GFL_HIDGetTouchHeldPoint(&x, &y);
        touchData.size = 2;
        touchData.points[0].x = work->touchData.points[1].x;
        touchData.points[0].y = work->touchData.points[1].y;
        touchData.points[1].x = x;
        touchData.points[1].y = y;
        Drawing_MakeTouchInfo(&info, &touchData, work->color, work->brush);
        if (endPressed == TRUE) {
            info.size = 0;
        }
    } else {
        touchData.points[1].x = 0;
        touchData.points[1].y = 0;
        Drawing_MakeEmptyTouch(&info, work->color, work->brush);
    }
    Drawing_QueuePush(&info, &work->queue, 0);
    if (NetSystem_GetNetId() == 0) {
        Drawing_QueueAdvanceParent(&work->queue);
    } else {
        Drawing_QueueAdvanceChild(&work->queue);
    }
    work->touchData = touchData;
}

// Shows the picked color's button as pressed
static void Drawing_SetColorButtons(CellActor **buttons, int color) {
    int i;

    for (i = 0; i < DRAWING_COLOR_COUNT; i++) {
        if (i == color) {
            CellActor_SetSequence(buttons[i], sButtonData[i].sequence + 1);
        } else {
            CellActor_SetSequence(buttons[i], sButtonData[i].sequence);
        }
    }
}

static void Drawing_SetEndButton(CellActor *actor, BOOL pressed) {
    if (pressed == TRUE) {
        CellActor_SetSequence(actor, 9);
    } else {
        CellActor_SetSequence(actor, 1);
    }
}

static int Drawing_SequenceMain(DrawingWork *work, int seq) {
    Drawing_UpdateTouch(work);
    if (NetSystem_GetNetId() == 0) {
        // A parent with no children has nobody to send to
        if (Drawing_CountMembers(work) != 1) {
            Drawing_SendTouch(work);
        }
    } else {
        Drawing_SendTouch(work);
    }
    Drawing_UpdateCursors(work);
    Drawing_DrawTouches(work->drawWindow, work->allTouch, work->oldTouch, TRUE);
    return seq;
}

// Draws what has arrived while the player cannot draw
static void Drawing_DrawOthers(DrawingWork *work) {
    Drawing_UpdateCursors(work);
    Drawing_DrawTouches(work->drawWindow, work->allTouch, work->oldTouch, FALSE);
}

static int Drawing_SequenceNewcomer(DrawingWork *work, int seq) {
    if (work->newcomerId == NetSystem_GetNetId()) {
        Drawing_PrintMessage(work, DrawingBoard_Text_JoinedDrawingSession, FALSE);
    } else {
        Drawing_PrintMessage(work, DrawingBoard_Text_HasJoined, FALSE);
    }
    Drawing_SetNextSequence(work, DRAWING_SEQUENCE_NEWCOMER_WAIT);
    Drawing_CloseMenu(work);
    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3,
                            -6);
    Drawing_DrawOthers(work);
    return seq;
}

// Waits for DRAWING_NET_COMMAND_PICTURE_END
static int Drawing_SequenceNewcomerWait(DrawingWork *work, int seq) {
    int i;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        CellActor_SetVisible(work->cursors[i], FALSE);
    }
    return seq;
}

static int Drawing_SequenceNewcomerEnd(DrawingWork *work, int seq) {
    reg_G2_BLDCNT = 0;
    Drawing_SetEntry(work, 1);
    Drawing_SetNextSequence(work, DRAWING_SEQUENCE_MAIN);
    Drawing_DrawOthers(work);
    work->joining = FALSE;
    return seq;
}

static int Drawing_SequenceEndSelectMessageWait(DrawingWork *work, int seq) {
    if (Drawing_IsMessageDone(work)) {
        if (work->menu == NULL) {
            work->menu = Drawing_CreateMenu(work);
        }
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_SELECT);
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceEndSelect(DrawingWork *work, int seq) {
    work->myTouch.size = 0;
    // The parent has its own menu open
    if (work->allTouch[0].banFlag == DRAWING_BAN_ON && NetSystem_GetNetId() != 0) {
        Drawing_DrawOthers(work);
        AppTaskMenu_UpdateText(work->menu);
        if (Drawing_IsMenuAreaTouched(work)) {
            GFL_SoundSEPlay(SEQ_SE_SELECT4);
        }
        return seq;
    }
    if (NetSystem_GetNetId() == 0 && work->leavingBits != 0) {
        Drawing_DrawOthers(work);
        AppTaskMenu_UpdateText(work->menu);
        return seq;
    }
    switch (Drawing_UpdateMenu(work)) {
    case DRAWING_MENU_YES:
        if (NetSystem_GetNetId() == 0) {
            Drawing_SetNextSequence(work, DRAWING_SEQUENCE_PARENT_END_SELECT_MESSAGE_WAIT);
            Drawing_PrintMessage(work, DrawingBoard_Text_IfLeaderDropsOut, TRUE);
        } else {
            Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_REQUEST);
            BmpWindow_ClearFrame(work->messageWindow, 2);
        }
        BmpWindow_TransferNow(work->drawWindow);
        break;
    case DRAWING_MENU_NUMBER:
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_MAIN);
        Drawing_SetEndButton(work->endButton, FALSE);
        BmpWindow_ClearFrame(work->messageWindow, 2);
        BmpWindow_TransferNow(work->drawWindow);
        if (NetSystem_GetNetId() == 0) {
            DrawingComm_LimitEntry(work, 1);
            work->banFlag = DRAWING_BAN_NONE;
        }
        break;
    }
    Drawing_DrawOthers(work);
    return seq;
}

// Asks the parent to leave
static int Drawing_SequenceEndRequest(DrawingWork *work, int seq) {
    DrawingSignal signal;

    MI_CpuFill8(&signal, 0, sizeof(signal));
    signal.type = DRAWING_SIGNAL_LEAVE_REQUEST;
    signal.netId = NetSystem_GetNetId();
    if (GFL_NetSendCommand(NetHandle_GetOwn(), DRAWING_NET_COMMAND_SIGNAL, sizeof(signal), &signal)) {
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_ANSWER_WAIT);
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceEndAnswerWait(DrawingWork *work, int seq) {
    work->myTouch.size = 0;
    work->signalWait = 0;
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceEndOk(DrawingWork *work, int seq) {
    work->myTouch.size = 0;
    work->signalWait++;
    if (work->signalWait > 30) {
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_LEAVE);
        work->signalWait = 0;
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceEndLeave(DrawingWork *work, int seq) {
    DrawingSignal signal;

    MI_CpuFill8(&signal, 0, sizeof(signal));
    signal.type = DRAWING_SIGNAL_LEAVE;
    signal.netId = NetSystem_GetNetId();
    if (GFL_NetSendCommand(NetHandle_GetOwn(), DRAWING_NET_COMMAND_SIGNAL, sizeof(signal), &signal)) {
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_MESSAGE);
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceEndRefused(DrawingWork *work, int seq) {
    work->myTouch.size = 0;
    work->leaving = FALSE;
    Drawing_SetNextSequence(work, DRAWING_SEQUENCE_MAIN);
    Drawing_SetEndButton(work->endButton, FALSE);
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceEndMessage(DrawingWork *work, int seq) {
    Drawing_PrintMessage(work, DrawingBoard_Text_DrawingSessionEnded, TRUE);
    Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_MESSAGE_WAIT);
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceEndMessageWait(DrawingWork *work, int seq) {
    if (Drawing_IsMessageDone(work)) {
        work->wait = 0;
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_WAIT);
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceEndWait(DrawingWork *work, int seq) {
    work->wait++;
    if (work->wait > 60) {
        GFL_WipeSet(WIPE_MODE_BOTH, 8, 8, WIPE_COLOR_BLACK, 16, 1, HEAPID_DRAWING);
        seq = DRAWING_PROC_SEQUENCE_FADE_OUT;
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceParentEndSelectMessageWait(DrawingWork *work, int seq) {
    if (Drawing_IsMessageDone(work)) {
        if (work->menu == NULL) {
            work->menu = Drawing_CreateMenu(work);
        }
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_PARENT_END_SELECT);
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceParentEndSelect(DrawingWork *work, int seq) {
    int result = Drawing_UpdateMenu(work);

    if (work->shareNumber != Drawing_GetMemberCount(work) || work->leavingBits != 0) {
        Drawing_DrawOthers(work);
        return seq;
    }
    switch (result) {
    case DRAWING_MENU_YES:
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_PARENT_END_SEND);
        UnionApp_CloseEntry(work->param->app);
        break;
    case DRAWING_MENU_NUMBER:
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_MAIN);
        Drawing_SetEndButton(work->endButton, FALSE);
        BmpWindow_ClearFrame(work->messageWindow, 2);
        if (NetSystem_GetNetId() == 0) {
            DrawingComm_LimitEntry(work, 1);
            work->banFlag = DRAWING_BAN_NONE;
        }
        break;
    }
    Drawing_DrawOthers(work);
    return seq;
}

// Puts a member's name in a slot of the messages
static void Drawing_SetPlayerName(DrawingWork *work, int index, int netId) {
    UnionAppMember *member = UnionApp_GetMember(work->param->app, netId);

    if (member != NULL) {
        copyVarForText(work->wordSet, index, &member->info);
    }
}

static int Drawing_SequenceParentEndSend(DrawingWork *work, int seq) {
    if (GFL_NetSendCommand(NetHandle_Get(GFL_NET_NETID_SERVER), DRAWING_NET_COMMAND_PARENT_END, 0, NULL)) {
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_PARENT_END_MESSAGE);
        Drawing_SetPlayerName(work, 0, 0);
        seq = DRAWING_PROC_SEQUENCE_END;
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceParentEndMessage(DrawingWork *work, int seq) {
    Drawing_SetPlayerName(work, 0, 0);
    Drawing_PrintMessage(work, DrawingBoard_Text_LeaderHasLeftGroup, TRUE);
    Drawing_SetNextSequence(work, DRAWING_SEQUENCE_PARENT_END_MESSAGE_WAIT);
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceParentEndMessageWait(DrawingWork *work, int seq) {
    if (Drawing_IsMessageDone(work)) {
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_PARENT_END_SYNC_WAIT);
        NetHandle_SendTimingPairToMachines(NetHandle_GetOwn(), 200, 0x29, (u16)work->shareBit);
    }
    Drawing_DrawOthers(work);
    return seq;
}

// Waits until every member is at the same point, or gone
static int Drawing_SequenceParentEndSyncWait(DrawingWork *work, int seq) {
    NetHandle *handle = NetHandle_GetOwn();
    int i;
    u32 bits = 0;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        if (GFL_NetIsNegotiated((u8)i) == TRUE) {
            bits |= 1 << i;
        }
    }
    if (NetHandle_IsTimingPairRecv(handle, 200, 0x29) || Drawing_CountJoined(work) == 1 || bits != work->shareBit) {
        GFL_WipeSet(WIPE_MODE_BOTH, 8, 8, WIPE_COLOR_BLACK, 16, 1, HEAPID_DRAWING);
        seq = DRAWING_PROC_SEQUENCE_FADE_OUT;
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_Sequence21(DrawingWork *work, int seq) {
    return seq;
}

static int Drawing_SequenceNoMembersMessage(DrawingWork *work, int seq) {
    Drawing_PrintMessage(work, DrawingBoard_Text_ThereNoMembersGroup, TRUE);
    Drawing_SetNextSequence(work, DRAWING_SEQUENCE_NO_MEMBERS_MESSAGE_WAIT);
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceNoMembersMessageWait(DrawingWork *work, int seq) {
    if (Drawing_IsMessageDone(work)) {
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_END_WAIT);
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceMemberLeft(DrawingWork *work, int seq) {
    Drawing_PrintMessage(work, DrawingBoard_Text_HasLeft, TRUE);
    Drawing_CloseMenu(work);
    Drawing_SetNextSequence(work, DRAWING_SEQUENCE_MEMBER_LEFT_MESSAGE_WAIT);
    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    if (NetSystem_GetNetId() == 0) {
        Drawing_SetEntry(work, 0);
    }
    work->leftCount = Drawing_CountJoined(work);
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceMemberLeftMessageWait(DrawingWork *work, int seq) {
    if ((work->leftCount != 0 && work->leftCount != Drawing_CountJoined(work)) ||
        !(Drawing_GetJoined(work) & work->leavingBits)) {
        work->leftCount = 0;
    }
    if (Drawing_IsMessageDone(work)) {
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_MEMBER_LEFT_WAIT);
        work->wait = 0;
    }
    Drawing_DrawOthers(work);
    return seq;
}

static int Drawing_SequenceMemberLeftWait(DrawingWork *work, int seq) {
    if ((work->leftCount != 0 && work->leftCount != Drawing_CountJoined(work)) ||
        !(Drawing_GetJoined(work) & work->leavingBits)) {
        work->leftCount = 0;
    }
    work->wait++;
    if (work->wait > 60 && work->leftCount == 0) {
        Drawing_ClearMessage(work);
        Drawing_SetNextSequence(work, DRAWING_SEQUENCE_MAIN);
        if (NetSystem_GetNetId() == 0) {
            work->banFlag = DRAWING_BAN_NONE;
            Drawing_SetEntry(work, 1);
        }
        work->shareNumber = UnionApp_CountJoined(work->param->app);
        work->shareBit = UnionApp_GetJoined(work->param->app);
    }
    Drawing_DrawOthers(work);
    return seq;
}

void Drawing_SetStatus(DrawingWork *work, int seq, int netId) {
    switch (seq) {
    case DRAWING_SEQUENCE_NEWCOMER:
        if (work->leaving == TRUE) {
            return;
        }
        if (work->seq == DRAWING_SEQUENCE_END_SELECT || work->seq == DRAWING_SEQUENCE_PARENT_END_SELECT) {
            Drawing_CloseMenu(work);
        }
        Drawing_SetEndButton(work->endButton, FALSE);
        Drawing_SetPlayerName(work, 0, netId);
        work->newcomerId = netId;
        work->leavingBits = 0;
        break;
    case DRAWING_SEQUENCE_NEWCOMER_END:
        Drawing_ClearMessage(work);
        break;
    case DRAWING_SEQUENCE_MEMBER_LEFT:
        if (work->leaving == TRUE) {
            return;
        }
        Drawing_SetPlayerName(work, 0, netId);
        if (netId == NetSystem_GetNetId()) {
            return;
        }
        if (NetSystem_GetNetId() == 0) {
            work->leavingBits &= 0xffff ^ netId;
        }
        if (work->seq == DRAWING_SEQUENCE_END_SELECT || work->seq == DRAWING_SEQUENCE_PARENT_END_SELECT) {
            Drawing_CloseMenu(work);
            BmpWindow_TransferNow(work->drawWindow);
        }
        Drawing_SetEndButton(work->endButton, FALSE);
        break;
    case DRAWING_SEQUENCE_END_OK:
        Drawing_RequestSend(work, DRAWING_NET_COMMAND_LEAVING, NetSystem_GetNetId());
        break;
    case DRAWING_SEQUENCE_END_REFUSED:
    case DRAWING_SEQUENCE_PARENT_END_MESSAGE:
        break;
    default:
        return;
    }
    Drawing_SetNextSequence(work, seq);
}

// The brushes, as rows of 4 bits per pixel. C is the color in each pixel that is set
// clang-format off
#define C(color, pixels) ((color) * (pixels))
#define BRUSH_SMALL(color) { \
    0x00,           0x00,           0x00,           0x00, \
    0x00,           0x00,           0x00,           0x00, \
    0x00,           C(color, 0x11), 0x00,           0x00, \
    0x00,           C(color, 0x11), 0x00,           0x00, \
    0x00,           0x00,           0x00,           0x00, \
    0x00,           0x00,           0x00,           0x00, \
}
#define BRUSH_MEDIUM(color) { \
    0x00,           0x00,           0x00,           0x00, \
    0x00,           C(color, 0x11), 0x00,           0x00, \
    C(color, 0x10), C(color, 0x11), C(color, 0x01), 0x00, \
    C(color, 0x10), C(color, 0x11), C(color, 0x01), 0x00, \
    0x00,           C(color, 0x11), 0x00,           0x00, \
    0x00,           0x00,           0x00,           0x00, \
}
#define BRUSH_LARGE(color) { \
    C(color, 0x10), C(color, 0x11), C(color, 0x01), 0x00, \
    C(color, 0x11), C(color, 0x11), C(color, 0x11), 0x00, \
    C(color, 0x11), C(color, 0x11), C(color, 0x11), 0x00, \
    C(color, 0x11), C(color, 0x11), C(color, 0x11), 0x00, \
    C(color, 0x11), C(color, 0x11), C(color, 0x11), 0x00, \
    C(color, 0x10), C(color, 0x11), C(color, 0x01), 0x00, \
}
// clang-format on

// The pixels of each brush in each color
static const u8 sBrushPatterns[DRAWING_BRUSH_COUNT][DRAWING_COLOR_COUNT][DRAWING_BRUSH_SIZE * 4] = {
    {
        BRUSH_SMALL(1),
        BRUSH_SMALL(2),
        BRUSH_SMALL(3),
        BRUSH_SMALL(4),
        BRUSH_SMALL(5),
        BRUSH_SMALL(6),
        BRUSH_SMALL(7),
        BRUSH_SMALL(8),
    },
    {
        BRUSH_MEDIUM(1),
        BRUSH_MEDIUM(2),
        BRUSH_MEDIUM(3),
        BRUSH_MEDIUM(4),
        BRUSH_MEDIUM(5),
        BRUSH_MEDIUM(6),
        BRUSH_MEDIUM(7),
        BRUSH_MEDIUM(8),
    },
    {
        BRUSH_LARGE(1),
        BRUSH_LARGE(2),
        BRUSH_LARGE(3),
        BRUSH_LARGE(4),
        BRUSH_LARGE(5),
        BRUSH_LARGE(6),
        BRUSH_LARGE(7),
        BRUSH_LARGE(8),
    },
};

// Draws a brush into the picture, clipped at the left and the top
static void Drawing_DrawBrush(BmpWindow *window, const u8 *brush, int srcX, int srcY, int width, int height, int x,
                              int y, int brushWidth, int brushHeight) {
    GFLBitmap *bitmap;

    if (x < 0) {
        int clip = -x;

        if (clip > brushWidth) {
            clip = brushWidth;
        }
        srcX += clip;
        x = 0;
        width -= clip;
    }
    if (y < 0) {
        int clip = -y;

        if (clip > brushHeight) {
            clip = brushHeight;
        }
        srcY += clip;
        y = 0;
        height -= clip;
    }
    bitmap = GFL_BitmapWrap((void *)brush, 8, 8, 0x20, HEAPID_DRAWING);
    GFL_BitmapCopyArea(bitmap, BmpWindow_GetBitmap(window), srcX, srcY, x, y, width, height, 0);
    GFL_BitmapFree(bitmap);
}

// Draws a line with a brush from *oldX, *oldY to x, y, and makes that the old point
static void Drawing_DrawLine(BmpWindow *window, const u8 *brush, int x, int y, int *oldX, int *oldY, int penDown,
                             int oldSize) {
    int x0 = *oldX;
    int y0 = *oldY;
    int xEnd = x;
    int dx;
    int yEnd = y;
    int dy;
    int step;
    int error;

    if (!penDown && !oldSize) {
        *oldX = x;
        *oldY = y;
        return;
    }
    dx = x - x0;
    if (dx < 0) {
        dx = -dx;
    }
    dy = y - y0;
    if (dy < 0) {
        dy = -dy;
    }
    if (dx > dy) {
        if (x0 > x) {
            if (y0 > y) {
                step = 1;
            } else {
                step = -1;
            }
            xEnd = x0;
            x0 = x;
            y0 = y;
        } else {
            if (y0 < y) {
                step = 1;
            } else {
                step = -1;
            }
        }
        Drawing_DrawBrush(window, brush, 0, 0, DRAWING_BRUSH_SIZE, DRAWING_BRUSH_SIZE, x0, y0, DRAWING_BRUSH_SIZE,
                          DRAWING_BRUSH_SIZE);
        error = dx >> 1;
        for (x0++; x0 <= xEnd; x0++) {
            error -= dy;
            if (error < 0) {
                error += dx;
                y0 += step;
            }
            Drawing_DrawBrush(window, brush, 0, 0, DRAWING_BRUSH_SIZE, DRAWING_BRUSH_SIZE, x0, y0, DRAWING_BRUSH_SIZE,
                              DRAWING_BRUSH_SIZE);
        }
    } else {
        if (y0 > y) {
            if (x0 > x) {
                step = 1;
            } else {
                step = -1;
            }
            yEnd = y0;
            y0 = y;
            x0 = x;
        } else {
            if (x0 < x) {
                step = 1;
            } else {
                step = -1;
            }
        }
        Drawing_DrawBrush(window, brush, 0, 0, DRAWING_BRUSH_SIZE, DRAWING_BRUSH_SIZE, x0, y0, DRAWING_BRUSH_SIZE,
                          DRAWING_BRUSH_SIZE);
        error = dy >> 1;
        for (y0++; y0 <= yEnd; y0++) {
            error -= dx;
            if (error < 0) {
                error += dy;
                x0 += step;
            }
            Drawing_DrawBrush(window, brush, 0, 0, DRAWING_BRUSH_SIZE, DRAWING_BRUSH_SIZE, x0, y0, DRAWING_BRUSH_SIZE,
                              DRAWING_BRUSH_SIZE);
        }
    }
    *oldX = x;
    *oldY = y;
}

// Keeps where each member's line ended
static void Drawing_SaveOldTouch(DrawingTouchInfo *touch, DrawingOldTouch *old) {
    int i;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        old[i].size = touch[i].size;
        if (touch[i].size != 0) {
            old[i].x = touch[i].x[touch[i].size - 1];
            old[i].y = touch[i].y[touch[i].size - 1];
        }
    }
}

// Draws every member's line of the frame, and clears the touches
static void Drawing_DrawTouches(BmpWindow *window, DrawingTouchInfo *touch, DrawingOldTouch *old, BOOL transfer) {
    int i;
    BOOL drawn = FALSE;
    int x;
    int y;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        if (touch[i].size == 2) {
            x = touch[i].x[0] - 9;
            y = touch[i].y[0] - 17;
            Drawing_DrawLine(window, sBrushPatterns[touch[i].brush][touch[i].color], touch[i].x[1] - 9,
                             touch[i].y[1] - 17, &x, &y, TRUE, old[i].size);
            drawn = TRUE;
        }
    }
    if (drawn && transfer) {
        BmpWindow_TransferNow(window);
    }
    Drawing_SaveOldTouch(touch, old);
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        touch[i].size = 0;
    }
}

// Shows the other members' pens where they draw
static void Drawing_UpdateCursors(DrawingWork *work) {
    DrawingTouchInfo *touch = work->allTouch;
    int i;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        if (i != NetSystem_GetNetId()) {
            if (touch[i].size != 0 && UnionApp_GetMember(work->param->app, i) != NULL) {
                CellActor_SetVisible(work->cursors[i], TRUE);
                Drawing_SetCursorPosition(work->cursors[i], touch[i].x[touch[i].size - 1],
                                          touch[i].y[touch[i].size - 1]);
            } else {
                CellActor_SetVisible(work->cursors[i], FALSE);
            }
        }
    }
}

// Pulses the green of a color of the actors' palette
static void Drawing_UpdatePalette(u16 *angle) {
    u16 color;

    *angle += 20;
    if (*angle > 360) {
        *angle = 0;
    }
    color = GX_RGB(29, GFL_MathSinDegWrap(*angle) * 10 / FX16_ONE + 15, 0);
    GX_LoadOBJPltt(&color, 12 * sizeof(u16), sizeof(u16));
}

static int Drawing_CountMembers(DrawingWork *work) {
    int i;
    int count = 0;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        if (UnionApp_GetMember(work->param->app, i) != NULL) {
            count++;
        }
    }
    return count;
}

// Prints the members' names on the top screen when the members have changed
static void Drawing_PrintNames(BmpWindow **windows, u16 color, DrawingWork *work) {
    int myId = NetSystem_GetNetId();
    int i;

    if (!Drawing_UpdateMembers(work)) {
        return;
    }
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        if (work->members[i].member == NULL) {
            CellActor_SetVisible(work->nameActors[i], FALSE);
        } else {
            CellActor_SetVisible(work->nameActors[i], TRUE);
        }
    }
    PrintQueue_Clear(work->nameQueue);
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        GFL_BitmapFillArea(BmpWindow_GetBitmap(windows[i]), 0, 0, 80, 16, 0);
    }
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        if (work->members[i].member != NULL) {
            textCopy(work->members[i].member->info.name, work->nameBufs[i]);
            if (myId == i) {
                PrintWindow_Print(&work->namePrint[i], work->nameQueue, 0, 0, work->nameBufs[i], work->font,
                                  DRAWING_COLOR_NAME_MINE);
            } else {
                PrintWindow_Print(&work->namePrint[i], work->nameQueue, 0, 0, work->nameBufs[i], work->font, color);
            }
        }
        BmpWindow_TransferNow(windows[i]);
    }
}

// Sends the oldest frame of the queue: the parent every member's touch, a child its own
static void Drawing_SendTouch(DrawingWork *work) {
    NetHandle *handle;

    if (NetSystem_GetNetId() == 0) {
        handle = NetHandle_GetOwn();
        if (GFL_NetIsSendQueueEmpty(handle)) {
            Drawing_QueuePopAll(work->sendTouch, &work->queue);
            work->sendTouch[0].banFlag = work->banFlag;
            if (GFL_NetSendCommand(handle, DRAWING_NET_COMMAND_ALL_TOUCH, sizeof(work->sendTouch), work->sendTouch) ==
                TRUE) {
                Drawing_QueueNext(&work->queue);
            }
        }
    } else {
        handle = NetHandle_GetOwn();
        Drawing_QueuePop(&work->myTouch, &work->queue);
        if (GFL_NetIsSendQueueEmpty(handle)) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), DRAWING_NET_COMMAND_TOUCH, sizeof(work->myTouch),
                                   &work->myTouch) == TRUE) {
                Drawing_QueueNext(&work->queue);
            }
        }
    }
}

static int Drawing_GetMemberCount(DrawingWork *work) {
    return UnionApp_CountJoined(work->param->app);
}

// Reads the members, and returns whether any has changed
static BOOL Drawing_UpdateMembers(DrawingWork *work) {
    BOOL changed = FALSE;
    int i;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        work->members[i].old = work->members[i].member;
        work->members[i].member = UnionApp_GetMember(work->param->app, i);
    }
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        if (work->members[i].old != work->members[i].member) {
            changed = TRUE;
        }
    }
    return changed;
}

// Prints a message in the message window, at once or a character at a time
static void Drawing_PrintMessage(DrawingWork *work, int messageId, BOOL stream) {
    StringBuf *format = GFL_StringBufCreate(80, HEAPID_DRAWING);

    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, format);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->messageBuf, format);
    GFL_StringBufFree(format);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), 15);
    BmpWindow_DrawFrame(work->messageWindow, FALSE, 1, 10);
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
    }
    if (!stream) {
        PrintWindow_Print(&work->messagePrint, work->printQueue, 0, 0, work->messageBuf, work->font,
                          DRAWING_COLOR_TEXT);
    } else {
        work->stream = PrintStream_Create(work->messageWindow, 0, 0, work->messageBuf, work->font,
                                          TextSpeed_GetCurrentWait(), work->tcbManager, 1, HEAPID_DRAWING, 0xf0f);
    }
    BmpWindow_TransferNow(work->messageWindow);
}

static BOOL Drawing_IsMessageDone(DrawingWork *work) {
    u32 state = PrintStream_GetState(work->stream);

    if (state == PRINT_STREAM_PAUSED) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            PrintStream_Continue(work->stream);
        }
        return FALSE;
    }
    if (state == PRINT_STREAM_DONE) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
        return TRUE;
    }
    if (work->stream == NULL) {
        return TRUE;
    }
    return FALSE;
}

static void Drawing_ClearMessage(DrawingWork *work) {
    BmpWindow_ClearFrame(work->messageWindow, 0);
}

// The parent's: lets up to `limit` more players enter
static void Drawing_SetEntry(DrawingWork *work, u8 limit) {
    if (NetSystem_GetNetId() == 0) {
        Drawing_CountJoined(work);
        DrawingComm_LimitEntry(work, limit);
    }
}

// The parent's update: follows the members that come and go, and returns the proc's next sequence
static int Drawing_UpdateParent(DrawingWork *work) {
    int count = Drawing_GetMemberCount(work);

    switch (count) {
    case 1:
        // Everyone else has left
        if (work->seq <= DRAWING_SEQUENCE_PARENT_END_SELECT) {
            if (Drawing_GetJoined(work) != 1) {
                work->waitAlone = TRUE;
            }
            work->nextSequence = DRAWING_SEQUENCE_NO_MEMBERS_MESSAGE;
            if (work->menuOpen) {
                Drawing_CloseMenu(work);
                CellActor_SetSequence(work->buttons[DRAWING_BUTTON_END], 21);
            }
            return DRAWING_PROC_SEQUENCE_END;
        }
        break;
    case 2:
    case 3:
    case 4:
        if (count < work->memberCount) {
            if (work->banFlag == DRAWING_BAN_ON) {
                Drawing_SetEntry(work, 0);
            } else if (!work->joining) {
                Drawing_SetEntry(work, 1);
            } else {
                Drawing_SetEntry(work, 0);
            }
        }
        break;
    case 0:
    case DRAWING_MEMBER_MAX:
        break;
    }
    if (count < work->memberCount) {
        work->shareNumber = Drawing_CountJoined(work);
        work->shareBit = Drawing_GetJoined(work);
        // The member that was joining is the one that left
        if (work->joining && !(work->shareBit & work->joiningBits)) {
            Drawing_SetEntry(work, 1);
            work->banFlag = DRAWING_BAN_NONE;
            work->joining = FALSE;
            work->joiningBits = 0;
        }
    }
    work->memberCount = Drawing_GetMemberCount(work);
    if (work->shareNumber < Drawing_CountJoined(work)) {
        work->banFlag = DRAWING_BAN_ON;
        work->joining = TRUE;
        work->joiningBits = Drawing_GetJoined(work) ^ work->shareBit;
    }
    return DRAWING_PROC_SEQUENCE_MAIN;
}

static void Drawing_SetNextSequence(DrawingWork *work, int seq) {
    work->nextSequence = seq;
}

// Changes to the next sequence, which while the proc ends has to be one that runs then
static void Drawing_UpdateSequence(DrawingWork *work, int procSequence) {
    if (work->seq != work->nextSequence) {
        if (procSequence != DRAWING_PROC_SEQUENCE_END) {
            work->seq = work->nextSequence;
        } else if (sSequenceTable[work->nextSequence].runsAtEnd) {
            work->seq = work->nextSequence;
        }
    }
}

static void Drawing_CloseMenu(DrawingWork *work) {
    if (work->menuOpen) {
        if (work->menu != NULL) {
            Drawing_FreeMenu(work);
        }
        work->menuOpen = FALSE;
    }
}

// Where the menu comes up
static const TouchRect sMenuAreaRects[] = {
    { 48, 112, 200, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static BOOL Drawing_IsMenuAreaTouched(DrawingWork *work) {
    if (GFL_HIDGetTouchPressedRect(sMenuAreaRects) != TOUCH_RECT_NONE) {
        return TRUE;
    }
    return FALSE;
}

// Makes what is sent of the touch screen's points
static void Drawing_MakeTouchInfo(DrawingTouchInfo *info, DrawingTouchData *touchData, int color, int brush) {
    int last;
    int i;

    if (touchData->size != 0) {
        info->x[0] = touchData->points[0].x;
        info->y[0] = touchData->points[0].y;
        last = touchData->size - 1;
        info->x[1] = touchData->points[last].x;
        info->y[1] = touchData->points[last].y;
        // A point at the origin is no point
        for (i = 0; i < 2; i++) {
            if (info->x[i] + info->y[i] == 0) {
                touchData->size = 0;
            }
        }
    }
    if (touchData->size >= 2) {
        info->size = 2;
    } else {
        info->size = touchData->size;
    }
    info->color = color;
    info->brush = brush;
}

static int Drawing_CountJoined(DrawingWork *work) {
    return UnionApp_CountJoined(work->param->app);
}

static u32 Drawing_GetJoined(DrawingWork *work) {
    return UnionApp_GetJoined(work->param->app);
}

static void Drawing_ShowScreens(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_BGSystemSetBGEnabled(1, TRUE);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
}

static const DrawingMenuItem sDrawingMenuItems[] = {
    { DrawingBoard_Text_Yes, 0 },
    { DrawingBoard_Text_No, 0 },
};

// The Yes and No of the question whether to leave
static AppTaskMenu *Drawing_CreateMenu(DrawingWork *work) {
    AppTaskMenuInit init;
    AppTaskMenu *menu;
    int i;

    work->menuResource = AppTaskMenuResource_Create(0, 2, work->font, work->printQueue, HEAPID_DRAWING);
    for (i = 0; i < 2; i++) {
        work->menuItems[i].str = GFL_MessageDataLoadStringBufferNew(work->messageData, sDrawingMenuItems[i].messageId);
        work->menuItems[i].color = PRINT_COLOR(14, 15, 3);
        work->menuItems[i].type = sDrawingMenuItems[i].type;
    }
    init.heapId = HEAPID_DRAWING;
    init.itemCount = 2;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = 21;
    init.y = 7;
    init.width = 10;
    init.height = 3;
    menu = AppTaskMenu_Create(&init, work->menuResource);
    work->menuOpen = TRUE;
    return menu;
}

// Returns the item picked, or 2 while none is
static int Drawing_UpdateMenu(DrawingWork *work) {
    int result = DRAWING_MENU_RUNNING;

    AppTaskMenu_Update(work->menu);
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        if (AppTaskMenu_GetCursorPosition(work->menu) == 0) {
            result = DRAWING_MENU_YES;
        } else {
            result = DRAWING_MENU_NUMBER;
        }
        Drawing_FreeMenu(work);
    }
    return result;
}

static void Drawing_FreeMenu(DrawingWork *work) {
    AppTaskMenu_Free(work->menu);
    GFL_StringBufFree(work->menuItems[1].str);
    GFL_StringBufFree(work->menuItems[0].str);
    AppTaskMenuResource_Free(work->menuResource);
    work->menu = NULL;
}

// Records the other members as trainers the player has met
static void Drawing_RecordMetTrainers(DrawingWork *work) {
    RivalDataSave *rivalData = getHollow_RivalData(GameData_GetSaveControl(work->param->gameData));
    int i;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        UnionAppMember *member = UnionApp_GetMember(work->param->app, i);

        if (member != NULL && i != NetSystem_GetNetId()) {
            Misc_AddMetTrainer(rivalData, getIDAsUInt(&member->info));
        }
    }
}

static void Drawing_FlushPrint(DrawingWork *work) {
    int i;

    PrintQueue_Main(work->nameQueue);
    PrintQueue_Main(work->printQueue);
    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        PrintWindow_Flush(&work->namePrint[i], work->nameQueue);
    }
    PrintWindow_Flush(&work->messagePrint, work->printQueue);
}

// Sends the command that waits, until it goes out
static void Drawing_SendRequest(DrawingWork *work) {
    switch (work->sendCommand) {
    case DRAWING_NET_COMMAND_NEWCOMER:
        if (GFL_NetSendCommand(NetHandle_Get(GFL_NET_NETID_SERVER), DRAWING_NET_COMMAND_NEWCOMER, 1, &work->sendArg)) {
            work->sendCommand = 0;
        }
        break;
    case DRAWING_NET_COMMAND_PICTURE_END:
        if (GFL_NetSendCommand(NetHandle_Get(GFL_NET_NETID_SERVER), DRAWING_NET_COMMAND_PICTURE_END, 0, NULL)) {
            work->sendCommand = 0;
        }
        break;
    case DRAWING_NET_COMMAND_SIGNAL:
        if (GFL_NetSendCommand(NetHandle_Get(GFL_NET_NETID_SERVER), DRAWING_NET_COMMAND_SIGNAL, sizeof(DrawingSignal),
                               &work->signal)) {
            work->sendCommand = 0;
        }
        break;
    case DRAWING_NET_COMMAND_LEAVING:
        if (GFL_NetSendCommand(NetHandle_GetOwn(), DRAWING_NET_COMMAND_LEAVING, 0, NULL)) {
            work->sendCommand = 0;
        }
        break;
    }
}

void Drawing_RequestSend(DrawingWork *work, int command, int arg) {
    if (work->sendCommand == 0) {
        work->sendCommand = command;
        work->sendArg = arg;
    }
}

// The frame before the one that is being filled
static int Drawing_QueuePrevious(DrawingQueue *queue) {
    int index = queue->end - 1;

    if (index < 0) {
        index = DRAWING_QUEUE_SIZE - 1;
    }
    return index;
}

// A child's: goes on to the next frame, unless this one and the one before are both empty
static void Drawing_QueueAdvanceChild(DrawingQueue *queue) {
    if (queue->fifo[queue->end][0].size != 0 || queue->fifo[Drawing_QueuePrevious(queue)][0].size != 0) {
        queue->end++;
        if (queue->end >= DRAWING_QUEUE_SIZE) {
            queue->end = 0;
        }
    }
}

// The parent's: the same for the touches of every member
static void Drawing_QueueAdvanceParent(DrawingQueue *queue) {
    int i;
    int empty = 0;
    int emptyPrevious = 0;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        if (queue->fifo[queue->end][i].size == 0) {
            empty++;
        }
    }
    if (empty == DRAWING_MEMBER_MAX) {
        int prev = Drawing_QueuePrevious(queue);

        for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
            if (queue->fifo[prev][i].size == 0) {
                emptyPrevious++;
            }
        }
    }
    if (emptyPrevious != DRAWING_MEMBER_MAX) {
        queue->end++;
        if (queue->end >= DRAWING_QUEUE_SIZE) {
            queue->end = 0;
        }
    }
}

static void Drawing_ClearTouchSizes(DrawingTouchInfo *touch) {
    int i;

    for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
        touch[i].size = 0;
    }
}

// Drops the oldest frame, once it has been sent
static void Drawing_QueueNext(DrawingQueue *queue) {
    if (queue->start != queue->end) {
        Drawing_ClearTouchSizes(queue->fifo[queue->start]);
        queue->start++;
        if (queue->start >= DRAWING_QUEUE_SIZE) {
            queue->start = 0;
        }
    }
}

void Drawing_QueuePush(DrawingTouchInfo *touch, DrawingQueue *queue, int netId) {
    queue->fifo[queue->end][netId] = *touch;
}

// A child's touch of the oldest frame, or an empty one
static void Drawing_QueuePop(DrawingTouchInfo *touch, DrawingQueue *queue) {
    if (queue->start != queue->end) {
        *touch = queue->fifo[queue->start][0];
    } else {
        touch->size = 0;
    }
}

// Every member's touch of the oldest frame, or empty ones
static void Drawing_QueuePopAll(DrawingTouchInfo *touch, DrawingQueue *queue) {
    int i;

    if (queue->start != queue->end) {
        for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
            touch[i] = queue->fifo[queue->start][i];
        }
    } else {
        for (i = 0; i < DRAWING_MEMBER_MAX; i++) {
            touch[i].size = 0;
        }
    }
}
