// The ROM names this file pms_input_view.c.
#include "app/easy_chat/easy_chat_input_view.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input.h"
#include "app/easy_chat/easy_chat_input_view_category.h"
#include "app/easy_chat/easy_chat_input_view_edit.h"
#include "app/easy_chat/easy_chat_input_view_menu.h"
#include "app/easy_chat/easy_chat_input_view_word_window.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "system/easy_chat/easy_chat_input_param.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"

// The phrase input's screens: the input sends commands, each of which runs as a task until the screens' parts have
// finished moving, and the parts share the graphics and the message window set up here. The names are ours, guessed

// How many commands can run at once
#define PMSIV_COMMAND_MAX 4

// The message file of the phrase input's texts
#define PMSIV_MSG_FILE TEXT_BANK_PMS_INPUT

struct PMSInputView {
    TCB *mainTask;
    TCB *vintrTask;
    TCB *cmdTask[PMSIV_COMMAND_MAX];
    const PMSInputWork *mwk;
    const PMSInputData *dwk;
    CellActorUnit *actUnit;
    // The OBJ graphics, for each screen
    PMSIVObjRes objRes[2];
    PMSIVObjRes objRes2[2];
    PMSIVEdit *edit;
    PMSIVCategory *category;
    PMSIVWordWin *wordWin;
    // Never read or written
    void *padding60;
    PMSIVMenu *menu;
    // The two colors of the edit area's text
    GXRgb colors[2];
    BmpWin *msgWin;
    BOOL msgPrinting;
    // 1 while the cursor is on the buttons
    u8 status;
    int *keyMode;
    PrintQueue *printQueue;
    Font *font;
    BOOL lowerScreenChanged;
    BOOL lowerScreenCategories;
    ArcTool *arc;
};

typedef struct {
    PMSInputView *vwk;
    const PMSInputWork *mwk;
    const PMSInputData *dwk;
    u32 cmd;
    int storePos;
    int seq;
} PMSIVCommandWork;

static void PMSIView_MainTask(TCB *tcb, void *data);
static void PMSIView_VintrTask(TCB *tcb, void *data);
static void PMSIView_DeleteCommand(PMSIVCommandWork *cwk);
static void PMSIView_CmdInit(TCB *tcb, void *data);
static void PMSIView_SetupObjGraphic(PMSIVCommandWork *cwk, ArcTool *arc);
static void PMSIView_CmdQuit(TCB *tcb, void *data);
static void PMSIView_SetupBG(PMSIVCommandWork *cwk);
static void PMSIView_CmdFadeIn(TCB *tcb, void *data);
static void PMSIView_CmdUpdateEditArea(TCB *tcb, void *data);
static void PMSIView_CmdChangeKTEditArea(TCB *tcb, void *data);
static void PMSIView_CmdChangeKTCategory(TCB *tcb, void *data);
static void PMSIView_CmdChangeKTWordWin(TCB *tcb, void *data);
static void PMSIView_CmdEditAreaToButton(TCB *tcb, void *data);
static void PMSIView_CmdButtonToEditArea(TCB *tcb, void *data);
static void PMSIView_CmdButtonToEditAreaSelect(TCB *tcb, void *data);
static void PMSIView_CmdEditAreaToCategory(TCB *tcb, void *data);
static void PMSIView_CmdCategoryToEditArea(TCB *tcb, void *data);
static void PMSIView_CmdCategoryToWordWin(TCB *tcb, void *data);
static void PMSIView_CmdWordWinToCategory(TCB *tcb, void *data);
static void PMSIView_CmdWordWinToEditArea(TCB *tcb, void *data);
static void PMSIView_CmdWordWinToButton(TCB *tcb, void *data);
static void PMSIView_CmdMoveEditAreaCursor(TCB *tcb, void *data);
static void PMSIView_CmdMoveButtonCursor(TCB *tcb, void *data);
static void PMSIView_CmdMoveCategoryCursor(TCB *tcb, void *data);
static void PMSIView_CmdMoveWordWinCursor(TCB *tcb, void *data);
static void PMSIView_CmdScrollWordWin(TCB *tcb, void *data);
static void PMSIView_CmdPushButton(TCB *tcb, void *data);
static void PMSIView_CmdNop22(TCB *tcb, void *data);
static void PMSIView_CmdUpdateEditAreaCursor(TCB *tcb, void *data);
static void PMSIView_CmdNop26(TCB *tcb, void *data);
static void PMSIView_CmdNop27(TCB *tcb, void *data);
static void PMSIView_CmdNop28(TCB *tcb, void *data);
static void PMSIView_CmdNop29(TCB *tcb, void *data);
static void PMSIView_CmdChangeCategoryMode(TCB *tcb, void *data);
static void PMSIView_CmdRedrawWordWin(TCB *tcb, void *data);
static void PMSIView_CmdFlashSearchErase(TCB *tcb, void *data);
static void PMSIView_CmdMoveCategory(TCB *tcb, void *data);
static void PMSIView_CmdMoveWordWin(TCB *tcb, void *data);
static void PMSIView_CmdChangeCategoryModeDisable(TCB *tcb, void *data);
static void PMSIView_CmdChangeCategoryModeEnable(TCB *tcb, void *data);
static void PMSIView_PrintMessage(PMSIVCommandWork *cwk, u32 msg);
static void PMSIView_FlushMessage(PMSInputView *vwk);

static const BGSysVRAMConfig sPMSIViewVRAMConfig = {
    GX_VRAM_BG_128_B, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_A,  GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_64K,
};

enum {
    PMSIV_FOCUS_EDIT = 0,
    PMSIV_FOCUS_BUTTON = 1,
};

PMSInputView *PMSIView_Create(const PMSInputWork *mwk, const PMSInputData *dwk) {
    PMSInputView *vwk;
    int i;

    vwk = GFL_HeapAllocate(HEAPID_PMS_INPUT, sizeof(PMSInputView), FALSE, "pms_input_view.c", 223);
    if (vwk) {
        vwk->menu = NULL;
        vwk->printQueue = NULL;
        vwk->mwk = mwk;
        vwk->dwk = dwk;
        vwk->keyMode = PMSInput_GetKeyModePtr(mwk);
        ClActSys_Create(&gClActSysSetupSplitScreens, &sPMSIViewVRAMConfig, HEAPID_PMS_INPUT);
        vwk->actUnit = ClActUnit_Create(128, 0, HEAPID_PMS_INPUT);
        GFL_BGSysCreate(HEAPID_PMS_INPUT);
        BmpWin_InitAllocator(HEAPID_PMS_INPUT);
        GX_SetMasterBrightness(-16);
        GXS_SetMasterBrightness(-16);
        vwk->mainTask = GFL_TCBMgrAddTask(PMSInput_GetTCBManager(mwk), PMSIView_MainTask, vwk, 2);
        vwk->vintrTask = PMSIView_AddVTask(PMSIView_VintrTask, vwk, 1);
        for (i = 0; i < PMSIV_COMMAND_MAX; i++) {
            vwk->cmdTask[i] = NULL;
        }
        vwk->msgPrinting = FALSE;
        vwk->status = PMSIV_FOCUS_EDIT;
        vwk->lowerScreenChanged = FALSE;
        vwk->lowerScreenCategories = FALSE;
        vwk->arc = GFL_ArcSysCreateFileHandle(ARCID_PMSI, HEAPID_PMS_INPUT);
    }
    return vwk;
}

void PMSIView_Delete(PMSInputView *vwk) {
    int i;

    if (vwk) {
        GFL_ArcToolFree(vwk->arc);
        for (i = 0; i < PMSIV_COMMAND_MAX; i++) {
            if (vwk->cmdTask[i]) {
                GFL_TCBRemove(vwk->cmdTask[i]);
            }
        }
        GFL_TCBRemove(vwk->mainTask);
        GFL_TCBRemove(vwk->vintrTask);
        PMSIVMenu_Delete(vwk->menu);
        ClActUnit_Delete(vwk->actUnit);
        for (i = 0; i < 2; i++) {
            ClActSys_FreePltt(vwk->objRes[i].palette);
            ClActSys_FreeChars(vwk->objRes[i].chars);
            ClActSys_FreeCellAnims(vwk->objRes[i].cellAnims);
            ClActSys_FreePltt(vwk->objRes2[i].palette);
            ClActSys_FreeChars(vwk->objRes2[i].chars);
            ClActSys_FreeCellAnims(vwk->objRes2[i].cellAnims);
        }
        ClActSys_Delete();
        BmpWin_FreeAllocator();
        GFL_BGSysFree();
        GFL_HeapFree(vwk);
    }
}

TCB *PMSIView_AddVTask(TCBFunc func, void *wk, u32 priority) {
    return GFL_VBlankTCBAdd(func, wk, priority);
}

static void PMSIView_MainTask(TCB *tcb, void *data) {
    PMSInputView *vwk = data;

    ClActSys_Draw();
    if (vwk->menu != NULL) {
        PMSIVMenu_Main(vwk->menu);
    }
    if (vwk->printQueue != NULL) {
        PrintQueue_Main(vwk->printQueue);
        PMSIView_FlushMessage(vwk);
    }
}

static void PMSIView_VintrTask(TCB *tcb, void *data) {
    PMSInputView *vwk = data;

    if (vwk->lowerScreenChanged) {
        vwk->lowerScreenChanged = FALSE;
    }
    GFL_BGSysUpdate();
    ClActSys_VBlank();
}

void PMSIView_SetCommand(PMSInputView *vwk, int cmd) {
    TCBFunc funcs[PMSIV_CMD_COUNT] = {
        PMSIView_CmdInit,
        PMSIView_CmdQuit,
        PMSIView_CmdFadeIn,
        PMSIView_CmdUpdateEditArea,
        PMSIView_CmdChangeKTEditArea,
        PMSIView_CmdChangeKTCategory,
        PMSIView_CmdChangeKTWordWin,
        PMSIView_CmdEditAreaToButton,
        PMSIView_CmdButtonToEditArea,
        PMSIView_CmdButtonToEditAreaSelect,
        PMSIView_CmdEditAreaToCategory,
        PMSIView_CmdCategoryToEditArea,
        PMSIView_CmdCategoryToWordWin,
        PMSIView_CmdWordWinToCategory,
        PMSIView_CmdWordWinToEditArea,
        PMSIView_CmdWordWinToButton,
        PMSIView_CmdMoveEditAreaCursor,
        PMSIView_CmdMoveButtonCursor,
        PMSIView_CmdMoveCategoryCursor,
        PMSIView_CmdMoveWordWinCursor,
        PMSIView_CmdScrollWordWin,
        PMSIView_CmdPushButton,
        PMSIView_CmdNop22,
        PMSIView_CmdUpdateEditAreaCursor,
        PMSIView_CmdChangeCategoryModeDisable,
        PMSIView_CmdChangeCategoryModeEnable,
        PMSIView_CmdNop26,
        PMSIView_CmdNop27,
        PMSIView_CmdNop28,
        PMSIView_CmdNop29,
        PMSIView_CmdChangeCategoryMode,
        PMSIView_CmdRedrawWordWin,
        PMSIView_CmdFlashSearchErase,
        PMSIView_CmdMoveCategory,
        PMSIView_CmdMoveWordWin,
    };

    if (cmd < PMSIV_CMD_COUNT) {
        PMSIVCommandWork *cwk =
            GFL_HeapAllocate(HEAPID_PMS_INPUT, sizeof(PMSIVCommandWork), FALSE, "pms_input_view.c", 493);
        if (cwk) {
            int i;

            cwk->seq = 0;
            cwk->cmd = cmd;
            cwk->vwk = vwk;
            cwk->mwk = vwk->mwk;
            cwk->dwk = vwk->dwk;
            for (i = 0; i < PMSIV_COMMAND_MAX; i++) {
                if (vwk->cmdTask[i] == NULL) {
                    cwk->storePos = i;
                    vwk->cmdTask[i] = GFL_TCBMgrAddTask(PMSInput_GetTCBManager(vwk->mwk), funcs[cmd], cwk, 1);
                    break;
                }
            }
        }
    }
}

BOOL PMSIView_WaitCommandAll(PMSInputView *vwk) {
    int i;

    for (i = 0; i < PMSIV_COMMAND_MAX; i++) {
        if (vwk->cmdTask[i] != NULL) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL PMSIView_WaitCommand(PMSInputView *vwk, int cmd) {
    int i;

    for (i = 0; i < PMSIV_COMMAND_MAX; i++) {
        if (vwk->cmdTask[i] != NULL) {
            PMSIVCommandWork *cwk = GFL_TCBGetData(vwk->cmdTask[i]);
            if (cwk->cmd == cmd) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static void PMSIView_DeleteCommand(PMSIVCommandWork *cwk) {
    GFL_TCBRemove(cwk->vwk->cmdTask[cwk->storePos]);
    cwk->vwk->cmdTask[cwk->storePos] = NULL;
    GFL_HeapFree(cwk);
}

static void PMSIView_CmdInit(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    ArcTool *arc;

    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSysInitVRAM(GX_VRAM_NONE);
    GFL_BGSysDisableAllA();
    GFL_BGSysDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);

    arc = GFL_ArcSysCreateFileHandle(ARCID_PMSI, HEAPID_PMS_INPUT);
    PMSIView_SetupBG(cwk);
    PMSIView_SetupObjGraphic(cwk, arc);

    cwk->vwk->edit = PMSIVEdit_Create(cwk->vwk, cwk->mwk, cwk->dwk);
    PMSIVEdit_SetupGraphicDatas(cwk->vwk->edit, arc);
    cwk->vwk->category = PMSIVCategory_Create(cwk->vwk, cwk->mwk, cwk->dwk);
    PMSIVCategory_SetupGraphicDatas(cwk->vwk->category, arc);
    cwk->vwk->wordWin = PMSIVWordWin_Create(cwk->vwk, cwk->mwk, cwk->dwk);
    PMSIVWordWin_SetupGraphicDatas(cwk->vwk->wordWin);

    loadBGScrToVramByFileNoReserveNegAlign(arc, 30, 5, 0, 0, FALSE, HEAPID_PMS_INPUT);
    GFL_BGSysLoadArcNCGRStatic(arc, 18, 5, 0, 0, FALSE, HEAPID_PMS_INPUT);
    loadBGScrToVramByFileNoReserveNegAlign(arc, 31, 6, 0, 0, FALSE, HEAPID_PMS_INPUT);
    GFL_BGSysLoadArcNCGRStatic(arc, 18, 6, 0, 0, FALSE, HEAPID_PMS_INPUT);
    GFL_BGSysSetBGEnabled(6, FALSE);
    GFL_G2DIOLoadArcNCLR(arc, 4, 4, 0x80, 0xa0, 0x20, HEAPID_PMS_INPUT);

    cwk->vwk->colors[0] = GX_RGB(11, 10, 10);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0xbc, &cwk->vwk->colors[0], sizeof(GXRgb));
    cwk->vwk->colors[1] = GX_RGB(20, 20, 21);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0xbe, &cwk->vwk->colors[1], sizeof(GXRgb));

    GFL_BGSysLoadArcNCGRStatic(arc, 18, 7, 0, 0, FALSE, HEAPID_PMS_INPUT);
    loadBGScrToVramByFileNoReserveNegAlign(arc, 24, 7, 0, 0, FALSE, HEAPID_PMS_INPUT);
    GFL_BGSysSetScrPaletteNo(7, 0, 0, 32, 32, 5);
    cwk->vwk->msgWin = BmpWin_CreateDynamic(7, 3, 5, 26, 7, 5, TRUE);
    GFL_BitmapFill(BmpWin_GetBitmap(cwk->vwk->msgWin), 7);
    cwk->vwk->msgPrinting = FALSE;
    if (PMSInput_HasStartSentence(cwk->mwk) || PMSInput_GetInputMode(cwk->mwk) != PMSI_MODE_SENTENCE) {
        PMSIView_PrintMessage(cwk, 1);
    } else {
        PMSIView_PrintMessage(cwk, 0);
    }
    PMSIView_SetLowerScreen(cwk->vwk, FALSE);

    cwk->vwk->menu = PMSIVMenu_Create(cwk->vwk, cwk->mwk, cwk->dwk);
    PMSIVMenu_SetupEditButtons(cwk->vwk->menu);

    GFL_BGSysSetBGEnabled(0, TRUE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GX_DispOn();
    GFL_BGSysLoadArcNCGRStatic(arc, 16, 3, 0, 0, FALSE, HEAPID_PMS_INPUT);
    GFL_BGSysLoadArcNCGRStatic(arc, 17, 3, 0x60, 0, FALSE, HEAPID_PMS_INPUT);
    GFL_ArcToolFree(arc);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_SetupObjGraphic(PMSIVCommandWork *cwk, ArcTool *arc) {
    PMSInputView *vwk = cwk->vwk;
    int i;

    for (i = 0; i < 2; i++) {
        vwk->objRes[i].palette = ClActSys_LoadPltt(arc, 7, i, 0, HEAPID_PMS_INPUT);
        vwk->objRes[i].chars = ClActSys_LoadChars(arc, 19, FALSE, i, HEAPID_PMS_INPUT);
        vwk->objRes[i].cellAnims = ClActSys_LoadCellAnims(arc, 36, 42, HEAPID_PMS_INPUT);
        vwk->objRes2[i].palette = ClActSys_LoadPltt(arc, 1, i, 0xe0, HEAPID_PMS_INPUT);
        vwk->objRes2[i].chars = ClActSys_LoadChars(arc, 46, FALSE, i, HEAPID_PMS_INPUT);
        vwk->objRes2[i].cellAnims = ClActSys_LoadCellAnims(arc, 34, 40, HEAPID_PMS_INPUT);
    }
}

enum {
    PMSIV_QUIT_STEP_START_FADE = 0,
    PMSIV_QUIT_STEP_WAIT_FADE = 1,
};

static void PMSIView_CmdQuit(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case PMSIV_QUIT_STEP_START_FADE:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 5, 1, HEAPID_PMS_INPUT);
        cwk->seq++;
        break;
    case PMSIV_QUIT_STEP_WAIT_FADE:
        if (GFL_WipeIsFinished()) {
            BmpWin_Free(cwk->vwk->msgWin);
            PMSIVEdit_Delete(cwk->vwk->edit);
            PMSIVCategory_Delete(cwk->vwk->category);
            PMSIVWordWin_Delete(cwk->vwk->wordWin);
            GFL_FontFree(vwk->font);
            PrintQueue_Clear(vwk->printQueue);
            PrintQueue_Free(vwk->printQueue);
            vwk->printQueue = NULL;
            GFL_BGSysReleaseBG(0);
            GFL_BGSysReleaseBG(1);
            GFL_BGSysReleaseBG(2);
            GFL_BGSysReleaseBG(3);
            GFL_BGSysReleaseBG(4);
            GFL_BGSysReleaseBG(5);
            GFL_BGSysReleaseBG(6);
            GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

static const BGSysLCDConfig sPMSIViewLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

static const BGSetup sPMSIViewBG0Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0xd800),
    GX_BG_CHARBASE(0x00000),
    0x8000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sPMSIViewBG1Setup = {
    0,
    0,
    0x1000,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0xe000),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_01,
    1,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sPMSIViewBG2Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0xf000),
    GX_BG_CHARBASE(0x18000),
    0x8000,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sPMSIViewBG3Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0xf800),
    GX_BG_CHARBASE(0x08000),
    0x5000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sPMSIViewBG4Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    1,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sPMSIViewBG5Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0800),
    GX_BG_CHARBASE(0x0c000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sPMSIViewBG6Setup = {
    0,
    0,
    0x1000,
    0,
    BGRES_256x512,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x1000),
    GX_BG_CHARBASE(0x14000),
    0x8000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};
static const BGSetup sPMSIViewBG7Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x2000),
    GX_BG_CHARBASE(0x1c000),
    0x4000,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static void PMSIView_SetupBG(PMSIVCommandWork *cwk) {
    PMSInputView *vwk = cwk->vwk;
    int i;

    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GFL_BGSysSetVRAMBanks(&sPMSIViewVRAMConfig);
    GFL_BGSysSetLCDConfig(&sPMSIViewLCDConfig);
    GFL_BGSysCreateBG(0, &sPMSIViewBG0Setup, BGMODE_TEXT);
    GFL_BGSysCreateBG(1, &sPMSIViewBG1Setup, BGMODE_TEXT);
    GFL_BGSysCreateBG(2, &sPMSIViewBG2Setup, BGMODE_TEXT);
    GFL_BGSysCreateBG(3, &sPMSIViewBG3Setup, BGMODE_TEXT);
    GFL_BGSysCreateBG(4, &sPMSIViewBG4Setup, BGMODE_TEXT);
    GFL_BGSysCreateBG(5, &sPMSIViewBG5Setup, BGMODE_TEXT);
    GFL_BGSysCreateBG(6, &sPMSIViewBG6Setup, BGMODE_TEXT);
    GFL_BGSysCreateBG(7, &sPMSIViewBG7Setup, BGMODE_TEXT);
    for (i = 0; i <= 7; i++) {
        GFL_BGSysClearScr(i);
        GFL_BGSysSetBGEnabled(i, TRUE);
    }
    vwk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_PMS_INPUT);
    vwk->printQueue = PrintQueue_Create(0x500, HEAPID_PMS_INPUT);
}

enum {
    PMSIV_FADEIN_STEP_START_FADE = 0,
    PMSIV_FADEIN_STEP_WAIT_FADE = 1,
};

static void PMSIView_CmdFadeIn(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;

    switch (cwk->seq) {
    case PMSIV_FADEIN_STEP_START_FADE:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 5, 1, HEAPID_PMS_INPUT);
        cwk->seq++;
        break;
    case PMSIV_FADEIN_STEP_WAIT_FADE:
        if (GFL_WipeIsFinished()) {
            cwk->seq++;
        }
        break;
    default:
        PMSIView_DeleteCommand(cwk);
        break;
    }
}

static void PMSIView_CmdUpdateEditArea(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    vwk->status = PMSIV_FOCUS_EDIT;
    PMSIVEdit_UpdateEditArea(vwk->edit);
    PMSIVEdit_MoveCursor(vwk->edit, PMSInput_GetEditAreaCursorPos(cwk->mwk));
    PMSIVMenu_UpdateSentenceType(vwk->menu);
    PMSIVMenu_UpdateEditButtons(vwk->menu);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdChangeKTEditArea(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;

    PMSIView_ChangeKTEditArea(cwk->vwk, cwk->mwk, cwk->dwk);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdChangeKTCategory(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;

    PMSIView_ChangeKTCategory(cwk->vwk, cwk->mwk, cwk->dwk);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdChangeKTWordWin(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;

    PMSIView_ChangeKTWordWin(cwk->vwk, cwk->mwk, cwk->dwk);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdEditAreaToButton(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    vwk->status = PMSIV_FOCUS_BUTTON;
    PMSIVEdit_VisibleCursor(vwk->edit, FALSE);
    PMSIVEdit_StopArrow(vwk->edit);
    PMSIVMenu_SetCursor(vwk->menu, PMSInput_GetButtonCursorPos(vwk->mwk), TRUE);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdButtonToEditArea(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    vwk->status = PMSIV_FOCUS_BUTTON;
    PMSIVEdit_VisibleCursor(vwk->edit, FALSE);
    PMSIVEdit_StopArrow(vwk->edit);
    PMSIVMenu_SetCursor(vwk->menu, PMSInput_GetButtonCursorPos(vwk->mwk), FALSE);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdButtonToEditAreaSelect(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    vwk->status = PMSIV_FOCUS_EDIT;
    PMSIVMenu_SetCursor(vwk->menu, PMSInput_GetButtonCursorPos(vwk->mwk), FALSE);
    PMSIVEdit_ActiveArrow(vwk->edit);
    PMSIVEdit_VisibleCursor(vwk->edit, TRUE);
    PMSIVEdit_MoveCursor(vwk->edit, PMSInput_GetEditAreaCursorPos(cwk->mwk));
    PMSIView_DeleteCommand(cwk);
}

enum {
    PMSIV_EDIT_TO_CATEGORY_STEP_SHOW_EDIT_CURSOR = 0,
    PMSIV_EDIT_TO_CATEGORY_STEP_START_TRANSITION = 1,
    PMSIV_EDIT_TO_CATEGORY_STEP_WAIT_TRANSITION = 2,
};

static void PMSIView_CmdEditAreaToCategory(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case PMSIV_EDIT_TO_CATEGORY_STEP_SHOW_EDIT_CURSOR:
        PMSIVEdit_VisibleCursor(vwk->edit, TRUE);
        PMSIVEdit_MoveCursor(vwk->edit, PMSInput_GetEditAreaCursorPos(cwk->mwk));
        cwk->seq++;
        break;
    case PMSIV_EDIT_TO_CATEGORY_STEP_START_TRANSITION:
        PMSInput_ResetSearch(cwk->mwk);
        PMSIVMenu_SetupCategoryButtons(vwk->menu);
        PMSIVEdit_StopCursor(vwk->edit);
        PMSIVEdit_StopArrow(vwk->edit);
        PMSIVCategory_StartEnableBG(vwk->category);
        PMSIVEdit_ScrollSet(vwk->edit, FALSE);
        if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_INITIAL) {
            PMSIVCategory_PrintSearchInput(vwk->category);
        }
        if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_GROUP) {
            PMSIView_PrintMessage(cwk, 2);
        } else {
            PMSIView_PrintMessage(cwk, 4);
        }
        cwk->seq++;
        break;
    case PMSIV_EDIT_TO_CATEGORY_STEP_WAIT_TRANSITION:
        flag1 = PMSIVCategory_WaitEnableBG(vwk->category);
        flag2 = PMSIVEdit_ScrollWait(vwk->edit);
        if (flag1 && flag2) {
            PMSIVCategory_MoveCursor(vwk->category, PMSInput_GetCategoryCursorPos(vwk->mwk));
            PMSIVCategory_VisibleCursor(vwk->category, TRUE);
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    PMSIV_MODE_DISABLE_STEP_START = 0,
    PMSIV_MODE_DISABLE_STEP_CHANGE_SCREEN = 1,
    PMSIV_MODE_DISABLE_STEP_WAIT_SCREEN = 2,
};

static void PMSIView_CmdChangeCategoryModeDisable(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case PMSIV_MODE_DISABLE_STEP_START:
        cwk->seq++;
        // fallthrough
    case PMSIV_MODE_DISABLE_STEP_CHANGE_SCREEN:
        PMSIVMenu_SetupCategoryButtons(vwk->menu);
        PMSIVCategory_ChangeModeScreen(vwk->category);
        PMSIVCategory_ChangeModeBG(vwk->category);
        if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_INITIAL) {
            PMSIVCategory_PrintSearchInput(vwk->category);
        }
        cwk->seq++;
        break;
    case PMSIV_MODE_DISABLE_STEP_WAIT_SCREEN:
        if (PMSIVCategory_WaitModeChange(vwk->category)) {
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    PMSIV_MODE_ENABLE_STEP_START_FLASH = 0,
    PMSIV_MODE_ENABLE_STEP_WAIT_FLASH = 1,
    PMSIV_MODE_ENABLE_STEP_WAIT_SCREEN = 2,
    PMSIV_MODE_ENABLE_STEP_SHOW_CURSOR = 3,
};

static void PMSIView_CmdChangeCategoryModeEnable(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case PMSIV_MODE_ENABLE_STEP_START_FLASH:
        PMSIVMenu_StartButton(vwk->menu, PMSIV_MENU_ACTION_CATEGORY_MODE);
        PMSIVCategory_StartResultList(vwk->category, FALSE);
        cwk->seq++;
        break;
    case PMSIV_MODE_ENABLE_STEP_WAIT_FLASH:
        flag1 = PMSIVCategory_WaitResultList(vwk->category, FALSE);
        flag2 = PMSIVMenu_WaitButton(vwk->menu, PMSIV_MENU_ACTION_CATEGORY_MODE);
        if (flag1 && flag2) {
            PMSIVMenu_EndButton(vwk->menu, PMSIV_MENU_ACTION_CATEGORY_MODE);
            PMSInput_ResetSearch(cwk->mwk);
            PMSIVMenu_SetupCategoryButtons(vwk->menu);
            PMSIVCategory_VisibleCursor(vwk->category, FALSE);
            PMSIVCategory_ChangeModeScreen(vwk->category);
            PMSIVCategory_ChangeModeBG(vwk->category);
            if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_INITIAL) {
                PMSIVCategory_PrintSearchInput(vwk->category);
            }
            if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_GROUP) {
                PMSIView_PrintMessage(cwk, 2);
            } else {
                PMSIView_PrintMessage(cwk, 4);
            }
            cwk->seq++;
        }
        break;
    case PMSIV_MODE_ENABLE_STEP_WAIT_SCREEN:
        if (PMSIVCategory_WaitModeChange(vwk->category)) {
            cwk->seq++;
        }
        break;
    case PMSIV_MODE_ENABLE_STEP_SHOW_CURSOR:
        PMSIVCategory_MoveCursor(vwk->category, PMSInput_GetCategoryCursorPos(vwk->mwk));
        PMSIVCategory_VisibleCursor(vwk->category, TRUE);
        PMSIView_DeleteCommand(cwk);
        break;
    }
}

enum {
    PMSIV_CATEGORY_TO_EDIT_STEP_START_BACK = 0,
    PMSIV_CATEGORY_TO_EDIT_STEP_WAIT_BACK = 1,
    PMSIV_CATEGORY_TO_EDIT_STEP_START_TRANSITION = 2,
    PMSIV_CATEGORY_TO_EDIT_STEP_WAIT_TRANSITION = 3,
};

static void PMSIView_CmdCategoryToEditArea(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case PMSIV_CATEGORY_TO_EDIT_STEP_START_BACK:
        if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_INITIAL) {
            PMSIVMenu_StartButton(vwk->menu, PMSIV_MENU_ACTION_SEARCH_BACK);
            PMSIVCategory_StartResultList(vwk->category, FALSE);
        } else {
            PMSIVMenu_StartReturn(vwk->menu);
        }
        cwk->seq++;
        break;
    case PMSIV_CATEGORY_TO_EDIT_STEP_WAIT_BACK:
        if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_INITIAL) {
            flag1 = PMSIVCategory_WaitResultList(vwk->category, FALSE);
            flag2 = PMSIVMenu_WaitButton(vwk->menu, PMSIV_MENU_ACTION_SEARCH_BACK);
        } else {
            flag1 = PMSIVMenu_WaitReturn(vwk->menu);
            flag2 = TRUE;
        }
        if (flag1 && flag2) {
            cwk->seq++;
        }
        break;
    case PMSIV_CATEGORY_TO_EDIT_STEP_START_TRANSITION:
        PMSIVMenu_SetupEditButtons(vwk->menu);
        PMSIVCategory_VisibleCursor(vwk->category, FALSE);
        PMSIVCategory_StartDisableBG(vwk->category);
        PMSIVEdit_ScrollSet(vwk->edit, TRUE);
        if (PMSInput_HasStartSentence(cwk->mwk) || PMSInput_GetInputMode(cwk->mwk) != PMSI_MODE_SENTENCE) {
            PMSIView_PrintMessage(cwk, 1);
        } else {
            PMSIView_PrintMessage(cwk, 0);
        }
        cwk->seq++;
        break;
    case PMSIV_CATEGORY_TO_EDIT_STEP_WAIT_TRANSITION:
        flag1 = PMSIVCategory_WaitDisableBG(vwk->category);
        flag2 = PMSIVEdit_ScrollWait(vwk->edit);
        if (flag1 && flag2) {
            PMSIVEdit_ActiveArrow(vwk->edit);
            PMSIVEdit_ActiveCursor(vwk->edit);
            vwk->status = PMSIV_FOCUS_EDIT;
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    PMSIV_CATEGORY_TO_WORDWIN_STEP_START = 0,
    PMSIV_CATEGORY_TO_WORDWIN_STEP_WAIT_CURSOR = 1,
    PMSIV_CATEGORY_TO_WORDWIN_STEP_WAIT_SUBMIT = 2,
    PMSIV_CATEGORY_TO_WORDWIN_STEP_WAIT_FADEOUT = 3,
    PMSIV_CATEGORY_TO_WORDWIN_STEP_WAIT_FADEIN = 4,
};

static void PMSIView_CmdCategoryToWordWin(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case PMSIV_CATEGORY_TO_WORDWIN_STEP_START:
        cwk->seq++;
        break;
    case PMSIV_CATEGORY_TO_WORDWIN_STEP_WAIT_CURSOR:
        if (PMSIVCategory_WaitCursorDecide(vwk->category)) {
            PMSIVCategory_VisibleCursor(vwk->category, FALSE);
            PMSIVMenu_StartButton(vwk->menu, PMSIV_MENU_ACTION_SEARCH_SUBMIT);
            cwk->seq++;
        }
        break;
    case PMSIV_CATEGORY_TO_WORDWIN_STEP_WAIT_SUBMIT:
        if (PMSIVMenu_WaitButton(vwk->menu, PMSIV_MENU_ACTION_SEARCH_SUBMIT)) {
            PMSIVCategory_StartFadeOut(vwk->category);
            PMSIVCategory_StartResultList(vwk->category, FALSE);
            cwk->seq++;
        }
        break;
    case PMSIV_CATEGORY_TO_WORDWIN_STEP_WAIT_FADEOUT:
        flag1 = PMSIVCategory_WaitResultList(vwk->category, FALSE);
        flag2 = PMSIVCategory_WaitFadeOut(vwk->category);
        if (flag1 && flag2) {
            PMSIVMenu_SetupWordWinButtons(vwk->menu);
            PMSIVWordWin_SetupWords(vwk->wordWin);
            PMSIVWordWin_StartFadeIn(vwk->wordWin);
            if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_GROUP) {
                PMSIView_PrintMessage(cwk, 3);
            } else {
                PMSIView_PrintMessage(cwk, 5);
            }
            cwk->seq++;
        }
        break;
    case PMSIV_CATEGORY_TO_WORDWIN_STEP_WAIT_FADEIN:
        if (PMSIVWordWin_WaitFadeIn(vwk->wordWin)) {
            PMSIVWordWin_MoveCursor(vwk->wordWin, PMSInput_GetWordWinCursorPos(vwk->mwk));
            PMSIVWordWin_SetScrollBar(vwk->wordWin, PMSInput_GetWordWinTopLine(vwk->mwk),
                                      PMSInput_GetWordWinScrollMax(vwk->mwk));
            PMSIVWordWin_VisibleCursor(vwk->wordWin, TRUE);
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    PMSIV_WORDWIN_TO_CATEGORY_STEP_START_RETURN = 0,
    PMSIV_WORDWIN_TO_CATEGORY_STEP_WAIT_RETURN = 1,
    PMSIV_WORDWIN_TO_CATEGORY_STEP_SETUP_BUTTONS = 2,
    PMSIV_WORDWIN_TO_CATEGORY_STEP_START_FADEOUT = 3,
    PMSIV_WORDWIN_TO_CATEGORY_STEP_WAIT_FADEOUT = 4,
    PMSIV_WORDWIN_TO_CATEGORY_STEP_START_FADEIN = 5,
    PMSIV_WORDWIN_TO_CATEGORY_STEP_WAIT_FADEIN = 6,
};

static void PMSIView_CmdWordWinToCategory(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;
    u32 searchCount = PMSInput_GetSearchResultCount(cwk->mwk);
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case PMSIV_WORDWIN_TO_CATEGORY_STEP_START_RETURN:
        PMSIVMenu_StartReturn(vwk->menu);
        cwk->seq++;
        break;
    case PMSIV_WORDWIN_TO_CATEGORY_STEP_WAIT_RETURN:
        if (PMSIVMenu_WaitReturn(vwk->menu)) {
            cwk->seq++;
        }
        break;
    case PMSIV_WORDWIN_TO_CATEGORY_STEP_SETUP_BUTTONS:
        PMSIVMenu_SetupCategoryButtons(vwk->menu);
        cwk->seq++;
        break;
    case PMSIV_WORDWIN_TO_CATEGORY_STEP_START_FADEOUT:
        PMSIVWordWin_VisibleCursor(vwk->wordWin, FALSE);
        PMSIVWordWin_StartFadeOut(vwk->wordWin);
        cwk->seq++;
        break;
    case PMSIV_WORDWIN_TO_CATEGORY_STEP_WAIT_FADEOUT:
        if (PMSIVWordWin_WaitFadeOut(vwk->wordWin)) {
            PMSIVCategory_ChangeModeBG(vwk->category);
            cwk->seq++;
        }
        break;
    case PMSIV_WORDWIN_TO_CATEGORY_STEP_START_FADEIN: {
        BOOL flag = FALSE;

        PMSIView_SetLowerScreen(cwk->vwk, FALSE);
        PMSIVCategory_StartFadeIn(vwk->category);
        if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_GROUP) {
            PMSIVCategory_StartResultList(vwk->category, flag);
        } else {
            if (searchCount) {
                flag = TRUE;
            }
            PMSIVCategory_StartResultList(vwk->category, flag);
        }
        if (PMSInput_GetCategoryMode(cwk->mwk) == PMSI_CATEGORY_MODE_GROUP) {
            PMSIView_PrintMessage(cwk, 2);
        } else {
            PMSIView_PrintMessage(cwk, 4);
        }
        cwk->seq++;
        break;
    }
    case PMSIV_WORDWIN_TO_CATEGORY_STEP_WAIT_FADEIN:
        flag1 = PMSIVCategory_WaitFadeIn(vwk->category);
        flag2 = PMSIVCategory_WaitResultList(vwk->category, searchCount ? TRUE : FALSE);
        if (flag1 && flag2) {
            PMSIVCategory_MoveCursor(vwk->category, PMSInput_GetCategoryCursorPos(vwk->mwk));
            PMSIVCategory_VisibleCursor(vwk->category, TRUE);
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    PMSIV_WORDWIN_TO_EDIT_STEP_START = 0,
    PMSIV_WORDWIN_TO_EDIT_STEP_WAIT_CURSOR = 1,
    PMSIV_WORDWIN_TO_EDIT_STEP_WAIT_TRANSITION = 2,
    PMSIV_WORDWIN_TO_EDIT_STEP_WAIT_FADEIN = 3,
    PMSIV_WORDWIN_TO_EDIT_STEP_WAIT_BRIGHT = 4,
};

static void PMSIView_CmdWordWinToEditArea(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case PMSIV_WORDWIN_TO_EDIT_STEP_START:
        cwk->seq++;
        break;
    case PMSIV_WORDWIN_TO_EDIT_STEP_WAIT_CURSOR:
        if (PMSIVWordWin_WaitCursorDecide(vwk->wordWin)) {
            PMSIVMenu_SetupEditButtons(vwk->menu);
            PMSIVWordWin_VisibleCursor(vwk->wordWin, FALSE);
            PMSIVWordWin_StartFadeOut(vwk->wordWin);
            PMSIVEdit_ScrollSet(vwk->edit, TRUE);
            cwk->seq++;
        }
        break;
    case PMSIV_WORDWIN_TO_EDIT_STEP_WAIT_TRANSITION:
        flag1 = PMSIVWordWin_WaitFadeOut(vwk->wordWin);
        flag2 = PMSIVEdit_ScrollWait(vwk->edit);
        if (flag1 && flag2) {
            PMSIVCategory_SetDisableBG(vwk->category);
            PMSIView_SetLowerScreen(cwk->vwk, FALSE);
            PMSIVCategory_StartFadeIn(vwk->category);
            if (PMSInput_HasStartSentence(cwk->mwk) || PMSInput_GetInputMode(cwk->mwk) != PMSI_MODE_SENTENCE) {
                PMSIView_PrintMessage(cwk, 1);
            } else {
                PMSIView_PrintMessage(cwk, 0);
            }
            cwk->seq++;
        }
        break;
    case PMSIV_WORDWIN_TO_EDIT_STEP_WAIT_FADEIN:
        if (PMSIVCategory_WaitFadeIn(vwk->category)) {
            PMSIVCategory_StartBrightDown(vwk->category);
            cwk->seq++;
        }
        break;
    case PMSIV_WORDWIN_TO_EDIT_STEP_WAIT_BRIGHT:
        if (PMSIVCategory_WaitBrightDown(vwk->category)) {
            PMSIVEdit_UpdateEditArea(vwk->edit);
            PMSIVEdit_VisibleCursor(vwk->edit, TRUE);
            PMSIVEdit_ActiveArrow(vwk->edit);
            PMSIVEdit_ActiveCursor(vwk->edit);
            vwk->status = PMSIV_FOCUS_EDIT;
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    PMSIV_WORDWIN_TO_BUTTON_STEP_START_FADEOUT = 0,
    PMSIV_WORDWIN_TO_BUTTON_STEP_WAIT_FADEOUT = 1,
    PMSIV_WORDWIN_TO_BUTTON_STEP_WAIT_FADEIN = 2,
    PMSIV_WORDWIN_TO_BUTTON_STEP_WAIT_BRIGHT = 3,
};

static void PMSIView_CmdWordWinToButton(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case PMSIV_WORDWIN_TO_BUTTON_STEP_START_FADEOUT:
        PMSIVWordWin_VisibleCursor(vwk->wordWin, FALSE);
        PMSIVWordWin_StartFadeOut(vwk->wordWin);
        cwk->seq++;
        break;
    case PMSIV_WORDWIN_TO_BUTTON_STEP_WAIT_FADEOUT:
        if (PMSIVWordWin_WaitFadeOut(vwk->wordWin)) {
            PMSIVCategory_SetDisableBG(vwk->category);
            PMSIView_SetLowerScreen(cwk->vwk, FALSE);
            PMSIVCategory_StartFadeIn(vwk->category);
            cwk->seq++;
        }
        break;
    case PMSIV_WORDWIN_TO_BUTTON_STEP_WAIT_FADEIN:
        if (PMSIVCategory_WaitFadeIn(vwk->category)) {
            PMSIVCategory_StartBrightDown(vwk->category);
            cwk->seq++;
        }
        break;
    case PMSIV_WORDWIN_TO_BUTTON_STEP_WAIT_BRIGHT:
        if (PMSIVCategory_WaitBrightDown(vwk->category)) {
            PMSIVEdit_UpdateEditArea(vwk->edit);
            PMSIVEdit_VisibleCursor(vwk->edit, FALSE);
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

static void PMSIView_CmdMoveEditAreaCursor(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    PMSIVEdit_MoveCursor(vwk->edit, PMSInput_GetEditAreaCursorPos(vwk->mwk));
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdMoveButtonCursor(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    PMSIVMenu_SetCursor(vwk->menu, PMSInput_GetButtonCursorPos(vwk->mwk), TRUE);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdMoveCategoryCursor(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    PMSIVCategory_MoveCursor(vwk->category, PMSInput_GetCategoryCursorPos(vwk->mwk));
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdMoveWordWinCursor(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    PMSIVWordWin_MoveCursor(vwk->wordWin, PMSInput_GetWordWinCursorPos(vwk->mwk));
    PMSIView_DeleteCommand(cwk);
}

enum {
    PMSIV_SCROLL_WORDWIN_STEP_START = 0,
    PMSIV_SCROLL_WORDWIN_STEP_WAIT = 1,
};

static void PMSIView_CmdScrollWordWin(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case PMSIV_SCROLL_WORDWIN_STEP_START:
        PMSIVWordWin_StartScroll(vwk->wordWin, PMSInput_GetWordWinScrollVector(vwk->mwk));
        cwk->seq++;
        break;
    case PMSIV_SCROLL_WORDWIN_STEP_WAIT:
        if (PMSIVWordWin_WaitScroll(vwk->wordWin)) {
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

static void PMSIView_CmdPushButton(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    PMSIVMenu_FlashButton(vwk->menu, PMSInput_GetButtonCursorPos(cwk->mwk), TRUE);
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdNop22(TCB *tcb, void *data) {
    PMSIView_DeleteCommand(data);
}

static void PMSIView_CmdUpdateEditAreaCursor(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    if (vwk->status != PMSIV_FOCUS_BUTTON) {
        PMSIVEdit_ActiveCursor(vwk->edit);
    }
    PMSIView_DeleteCommand(cwk);
}

static void PMSIView_CmdNop26(TCB *tcb, void *data) {
    PMSIView_DeleteCommand(data);
}

static void PMSIView_CmdNop27(TCB *tcb, void *data) {
    PMSIView_DeleteCommand(data);
}

static void PMSIView_CmdNop28(TCB *tcb, void *data) {
    PMSIView_DeleteCommand(data);
}

static void PMSIView_CmdNop29(TCB *tcb, void *data) {
    PMSIView_DeleteCommand(data);
}

enum {
    PMSIV_CHANGE_MODE_STEP_START_RESULTS = 0,
    PMSIV_CHANGE_MODE_STEP_WAIT_RESULTS = 1,
    PMSIV_CHANGE_MODE_STEP_END = 2,
};

static void PMSIView_CmdChangeCategoryMode(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;
    u32 searchCount = PMSInput_GetSearchResultCount(cwk->mwk);

    switch (cwk->seq) {
    case PMSIV_CHANGE_MODE_STEP_START_RESULTS:
        PMSIVMenu_UpdateSearchButtons(vwk->menu);
        PMSIVCategory_PrintSearchInput(vwk->category);
        PMSIVCategory_StartResultList(vwk->category, searchCount ? TRUE : FALSE);
        cwk->seq++;
        break;
    case PMSIV_CHANGE_MODE_STEP_WAIT_RESULTS:
        if (PMSIVCategory_WaitResultList(vwk->category, searchCount ? TRUE : FALSE)) {
            cwk->seq++;
        }
        break;
    case PMSIV_CHANGE_MODE_STEP_END:
        PMSIView_DeleteCommand(cwk);
        break;
    }
}

static void PMSIView_CmdRedrawWordWin(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    PMSIVWordWin_RedrawWords(vwk->wordWin, PMSInput_GetWordWinTopLine(vwk->mwk));
    PMSIView_DeleteCommand(cwk);
}

enum {
    PMSIV_FLASH_ERASE_STEP_START = 0,
    PMSIV_FLASH_ERASE_STEP_WAIT = 1,
};

static void PMSIView_CmdFlashSearchErase(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case PMSIV_FLASH_ERASE_STEP_START:
        PMSIVMenu_StartButton(vwk->menu, PMSIV_MENU_ACTION_SEARCH_ERASE);
        cwk->seq++;
        break;
    case PMSIV_FLASH_ERASE_STEP_WAIT:
        if (PMSIVMenu_WaitButton(vwk->menu, PMSIV_MENU_ACTION_SEARCH_ERASE)) {
            if (*vwk->keyMode == KEY_MODE_KEY &&
                PMSInput_GetCategoryCursorPos(vwk->mwk) == PMSIV_CATEGORY_POS_BUTTON_1 &&
                PMSInput_GetCategoryPosSaved(vwk->mwk) == PMSIV_CATEGORY_POS_BUTTON_1) {
                PMSIVMenu_SetCursor(vwk->menu, PMSIV_SEARCH_SLOT_ERASE, TRUE);
            } else {
                PMSIVMenu_SetCursor(vwk->menu, 0, FALSE);
            }
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    PMSIV_CATEGORY_DECIDE_STEP_START = 0,
    PMSIV_CATEGORY_DECIDE_STEP_WAIT = 1,
};

static void PMSIView_CmdMoveCategory(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case PMSIV_CATEGORY_DECIDE_STEP_START:
        PMSIVCategory_StartCursorDecide(vwk->category, PMSInput_GetCategoryCursorPos(vwk->mwk));
        cwk->seq++;
        break;
    case PMSIV_CATEGORY_DECIDE_STEP_WAIT:
        if (PMSIVCategory_WaitCursorDecide(vwk->category)) {
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    PMSIV_WORD_DECIDE_STEP_START = 0,
    PMSIV_WORD_DECIDE_STEP_WAIT = 1,
};

static void PMSIView_CmdMoveWordWin(TCB *tcb, void *data) {
    PMSIVCommandWork *cwk = data;
    PMSInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case PMSIV_WORD_DECIDE_STEP_START:
        PMSIVWordWin_StartCursorDecide(vwk->wordWin, PMSInput_GetWordWinCursorPos(vwk->mwk));
        cwk->seq++;
        break;
    case PMSIV_WORD_DECIDE_STEP_WAIT:
        if (PMSIVWordWin_WaitCursorDecide(vwk->wordWin)) {
            PMSIView_DeleteCommand(cwk);
        }
        break;
    }
}

u32 PMSIView_GetSentenceEditPosMax(PMSInputView *vwk) {
    return PMSIVEdit_GetWordCount(vwk->edit);
}

u16 PMSIView_GetSentenceWord(PMSInputView *vwk, u32 index) {
    return PMSIVEdit_GetWordIndex(vwk->edit, index);
}

void PMSIView_GetSentenceWordArea(PMSInputView *vwk, TouchRect *rect, u8 index) {
    PMSIVEdit_GetWordArea(vwk->edit, rect, index);
}

int PMSIView_GetButtonFlashResult(PMSInputView *vwk) {
    if (PMSIVMenu_IsFlashFinished(vwk->menu, PMSInput_GetButtonCursorPos(vwk->mwk))) {
        return PMSIV_BUTTON_FLASH_DONE;
    }
    return PMSIV_BUTTON_FLASH_PENDING;
}

void PMSIView_SetSentenceArrow(PMSInputView *vwk, u32 which) {
    PMSIVMenu_SetSentenceArrow(vwk->menu, which);
}

PMSIVMenu *PMSIView_GetMenu(PMSInputView *vwk) {
    return vwk->menu;
}

CellActorUnit *PMSIView_GetActUnit(PMSInputView *vwk) {
    return vwk->actUnit;
}

Font *PMSIView_GetFont(PMSInputView *vwk) {
    return vwk->font;
}

PrintQueue *PMSIView_GetPrintQueue(PMSInputView *vwk) {
    return vwk->printQueue;
}

void PMSIView_GetObjRes2(PMSInputView *vwk, PMSIVObjRes *res, u32 lcd) {
    *res = vwk->objRes2[lcd];
}

void PMSIView_GetObjRes(PMSInputView *vwk, PMSIVObjRes *res, u32 lcd, u32 bgPriority) {
    *res = vwk->objRes[lcd];
}

CellActor *PMSIView_AddActor(PMSInputView *vwk, const PMSIVObjRes *res, u32 x, u32 y, u32 priority, int drawArea) {
    ClActorSetup setup;
    CellActor *actor;
    u32 irq;
    u16 surface;

    setup.x = x;
    setup.y = y;
    setup.priority = priority;
    setup.bgPriority = 0;
    setup.sequence = 0;
    if (drawArea == NNS_G2D_VRAM_TYPE_2DSUB) {
        surface = CLACT_SURFACE_SUB;
    } else {
        surface = CLACT_SURFACE_MAIN;
    }
    irq = OS_DisableInterrupts();
    actor = ClActor_Create(vwk->actUnit, res->chars, res->palette, res->cellAnims, &setup, surface, HEAPID_PMS_INPUT);
    OS_RestoreInterrupts(irq);
    if (actor) {
        ClActor_SetAutoAnim(actor, TRUE);
        ClActor_SetAutoAnimSpeed(actor, FX32_ONE);
    }
    return actor;
}

int PMSIView_GetWordWinScrollDir(PMSInputView *vwk, u32 unused, u32 pos) {
    ClActorPos barPos;

    if (!PMSIVWordWin_GetScrollBarPos(vwk->wordWin, &barPos)) {
        return PMSIV_SCROLL_Y_UNAVAILABLE;
    }
    if (pos < barPos.y) {
        return PMSIV_SCROLL_Y_ABOVE;
    }
    if (pos > barPos.y) {
        return PMSIV_SCROLL_Y_BELOW;
    }
    if (pos == barPos.y) {
        return PMSIV_SCROLL_Y_EQUAL;
    }
    return PMSIV_SCROLL_Y_UNAVAILABLE;
}

void PMSIView_SetWordWinScrollBarY(PMSInputView *vwk, u32 y) {
    PMSIVWordWin_SetScrollBarY(vwk->wordWin, y);
}

u32 PMSIView_GetWordWinScrollBarPos(PMSInputView *vwk, u32 count) {
    return PMSIVWordWin_GetScrollBarLine(vwk->wordWin, count);
}

void PMSIView_SetLowerScreen(PMSInputView *vwk, BOOL categories) {
    u32 fileId, palOffset;

    if (categories) {
        fileId = 29;
        palOffset = 0x60;
    } else {
        fileId = 28;
        palOffset = 0;
    }
    GFL_G2DIOLoadNSCRAsync(vwk->arc, fileId, 3, 0, palOffset, 0, FALSE, HEAPID_PMS_INPUT);
    vwk->lowerScreenChanged = TRUE;
    vwk->lowerScreenCategories = categories;
}

static void PMSIView_PrintMessage(PMSIVCommandWork *cwk, u32 msg) {
    u32 msgIds[] = { 22, 23, 27, 24, 25, 26 };
    MsgData *msgData;
    StrBuf *str;

    GFL_BitmapFill(BmpWin_GetBitmap(cwk->vwk->msgWin), 7);
    msgData = GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, PMSIV_MSG_FILE, HEAPID_PMS_INPUT);
    str = GFL_MsgDataLoadStrbufNew(msgData, msgIds[msg]);
    PrintQueue_PrintColor(cwk->vwk->printQueue, BmpWin_GetBitmap(cwk->vwk->msgWin), 2, 4, str, cwk->vwk->font,
                          PRINT_COLOR(14, 15, 7));
    cwk->vwk->msgPrinting = TRUE;
    GFL_StrBufFree(str);
    GFL_MsgDataFree(msgData);
}

static void PMSIView_FlushMessage(PMSInputView *vwk) {
    if (vwk->msgPrinting) {
        if (!PrintQueue_IsBitmapPending(vwk->printQueue, BmpWin_GetBitmap(vwk->msgWin))) {
            BmpWin_Transfer(vwk->msgWin);
            vwk->msgPrinting = FALSE;
        }
    }
}

void PMSIView_ChangeKTEditArea(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk) {
    if (*vwk->keyMode == KEY_MODE_TOUCH) {
        PMSIVEdit_VisibleCursor(vwk->edit, FALSE);
        PMSIVMenu_SetCursor(vwk->menu, PMSInput_GetButtonCursorPos(vwk->mwk), FALSE);
    } else if (vwk->status == PMSIV_FOCUS_BUTTON) {
        PMSIVEdit_VisibleCursor(vwk->edit, FALSE);
        PMSIVMenu_SetCursor(vwk->menu, PMSInput_GetButtonCursorPos(vwk->mwk), TRUE);
    } else {
        PMSIVEdit_VisibleCursor(vwk->edit, TRUE);
        PMSIVMenu_SetCursor(vwk->menu, PMSInput_GetButtonCursorPos(vwk->mwk), FALSE);
    }
}

void PMSIView_ChangeKTCategory(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk) {
    PMSIVCategory_VisibleCursor(vwk->category, TRUE);
    if (*vwk->keyMode == KEY_MODE_TOUCH) {
        if (PMSInput_GetCategoryMode(mwk) == PMSI_CATEGORY_MODE_INITIAL) {
            PMSIVMenu_SetCursor(vwk->menu, 0, FALSE);
        }
    } else {
        PMSIVCategory_MoveCursor(vwk->category, PMSInput_GetCategoryCursorPos(vwk->mwk));
    }
}

void PMSIView_ChangeKTWordWin(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk) {
    PMSIVWordWin_VisibleCursor(vwk->wordWin, TRUE);
}
