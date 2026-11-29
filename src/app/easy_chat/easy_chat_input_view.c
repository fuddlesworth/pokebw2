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
#define EASY_CHAT_INPUT_VIEW_COMMAND_MAX 4

// The message file of the phrase input's texts
#define EASY_CHAT_INPUT_VIEW_MESSAGE_FILE TEXT_BANK_PMS_INPUT

struct EasyChatInputView {
    TCB *mainTask;
    TCB *vintrTask;
    TCB *commandTask[EASY_CHAT_INPUT_VIEW_COMMAND_MAX];
    const EasyChatInputWork *mwk;
    const EasyChatInputData *dwk;
    CellActorUnit *actorUnit;
    // The OBJ graphics, for each screen
    EasyChatInputViewObjResource objResource[2];
    EasyChatInputViewObjResource objResource2[2];
    EasyChatInputViewEdit *edit;
    EasyChatInputViewCategory *category;
    EasyChatInputViewWordWindow *wordWindow;
    // Never read or written
    void *padding60;
    EasyChatInputViewMenu *menu;
    // The two colors of the edit area's text
    GXRgb colors[2];
    BmpWindow *messageWindow;
    BOOL messagePrinting;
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
    EasyChatInputView *vwk;
    const EasyChatInputWork *mwk;
    const EasyChatInputData *dwk;
    u32 cmd;
    int storePosition;
    int seq;
} EasyChatInputViewCommandWork;

static void EasyChatInputView_MainTask(TCB *tcb, void *data);
static void EasyChatInputView_VintrTask(TCB *tcb, void *data);
static void EasyChatInputView_DeleteCommand(EasyChatInputViewCommandWork *cwk);
static void EasyChatInputView_CommandInit(TCB *tcb, void *data);
static void EasyChatInputView_SetupObjGraphic(EasyChatInputViewCommandWork *cwk, ArcTool *arc);
static void EasyChatInputView_CommandQuit(TCB *tcb, void *data);
static void EasyChatInputView_SetupBG(EasyChatInputViewCommandWork *cwk);
static void EasyChatInputView_CommandFadeIn(TCB *tcb, void *data);
static void EasyChatInputView_CommandUpdateEditArea(TCB *tcb, void *data);
static void EasyChatInputView_CommandChangeKTEditArea(TCB *tcb, void *data);
static void EasyChatInputView_CommandChangeKTCategory(TCB *tcb, void *data);
static void EasyChatInputView_CommandChangeKTWordWindow(TCB *tcb, void *data);
static void EasyChatInputView_CommandEditAreaToButton(TCB *tcb, void *data);
static void EasyChatInputView_CommandButtonToEditArea(TCB *tcb, void *data);
static void EasyChatInputView_CommandButtonToEditAreaSelect(TCB *tcb, void *data);
static void EasyChatInputView_CommandEditAreaToCategory(TCB *tcb, void *data);
static void EasyChatInputView_CommandCategoryToEditArea(TCB *tcb, void *data);
static void EasyChatInputView_CommandCategoryToWordWindow(TCB *tcb, void *data);
static void EasyChatInputView_CommandWordWindowToCategory(TCB *tcb, void *data);
static void EasyChatInputView_CommandWordWindowToEditArea(TCB *tcb, void *data);
static void EasyChatInputView_CommandWordWindowToButton(TCB *tcb, void *data);
static void EasyChatInputView_CommandMoveEditAreaCursor(TCB *tcb, void *data);
static void EasyChatInputView_CommandMoveButtonCursor(TCB *tcb, void *data);
static void EasyChatInputView_CommandMoveCategoryCursor(TCB *tcb, void *data);
static void EasyChatInputView_CommandMoveWordWindowCursor(TCB *tcb, void *data);
static void EasyChatInputView_CommandScrollWordWindow(TCB *tcb, void *data);
static void EasyChatInputView_CommandPushButton(TCB *tcb, void *data);
static void EasyChatInputView_CommandNop22(TCB *tcb, void *data);
static void EasyChatInputView_CommandUpdateEditAreaCursor(TCB *tcb, void *data);
static void EasyChatInputView_CommandNop26(TCB *tcb, void *data);
static void EasyChatInputView_CommandNop27(TCB *tcb, void *data);
static void EasyChatInputView_CommandNop28(TCB *tcb, void *data);
static void EasyChatInputView_CommandNop29(TCB *tcb, void *data);
static void EasyChatInputView_CommandChangeCategoryMode(TCB *tcb, void *data);
static void EasyChatInputView_CommandRedrawWordWindow(TCB *tcb, void *data);
static void EasyChatInputView_CommandFlashSearchErase(TCB *tcb, void *data);
static void EasyChatInputView_CommandMoveCategory(TCB *tcb, void *data);
static void EasyChatInputView_CommandMoveWordWindow(TCB *tcb, void *data);
static void EasyChatInputView_CommandChangeCategoryModeDisable(TCB *tcb, void *data);
static void EasyChatInputView_CommandChangeCategoryModeEnable(TCB *tcb, void *data);
static void EasyChatInputView_PrintMessage(EasyChatInputViewCommandWork *cwk, u32 msg);
static void EasyChatInputView_FlushMessage(EasyChatInputView *vwk);

static const BGSystemVRAMConfig sEasyChatInputViewVRAMConfig = {
    GX_VRAM_BG_128_B, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_A,  GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_64K, GX_OBJVRAMMODE_CHAR_1D_64K,
};

enum {
    EASY_CHAT_INPUT_VIEW_FOCUS_EDIT = 0,
    EASY_CHAT_INPUT_VIEW_FOCUS_BUTTON = 1,
};

EasyChatInputView *EasyChatInputView_Create(const EasyChatInputWork *mwk, const EasyChatInputData *dwk) {
    EasyChatInputView *vwk;
    int i;

    vwk = GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT, sizeof(EasyChatInputView), FALSE, "pms_input_view.c", 223);
    if (vwk) {
        vwk->menu = NULL;
        vwk->printQueue = NULL;
        vwk->mwk = mwk;
        vwk->dwk = dwk;
        vwk->keyMode = EasyChatInput_GetKeyModePtr(mwk);
        CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sEasyChatInputViewVRAMConfig,
                               HEAPID_EASY_CHAT_INPUT);
        vwk->actorUnit = CellActorUnit_Create(128, 0, HEAPID_EASY_CHAT_INPUT);
        GFL_BGSystemCreate(HEAPID_EASY_CHAT_INPUT);
        BmpWindow_InitAllocator(HEAPID_EASY_CHAT_INPUT);
        GX_SetMasterBrightness(-16);
        GXS_SetMasterBrightness(-16);
        vwk->mainTask = GFL_TCBManagerAddTask(EasyChatInput_GetTCBManager(mwk), EasyChatInputView_MainTask, vwk, 2);
        vwk->vintrTask = EasyChatInputView_AddVTask(EasyChatInputView_VintrTask, vwk, 1);
        for (i = 0; i < EASY_CHAT_INPUT_VIEW_COMMAND_MAX; i++) {
            vwk->commandTask[i] = NULL;
        }
        vwk->messagePrinting = FALSE;
        vwk->status = EASY_CHAT_INPUT_VIEW_FOCUS_EDIT;
        vwk->lowerScreenChanged = FALSE;
        vwk->lowerScreenCategories = FALSE;
        vwk->arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, HEAPID_EASY_CHAT_INPUT);
    }
    return vwk;
}

void EasyChatInputView_Delete(EasyChatInputView *vwk) {
    int i;

    if (vwk) {
        GFL_ArcToolFree(vwk->arc);
        for (i = 0; i < EASY_CHAT_INPUT_VIEW_COMMAND_MAX; i++) {
            if (vwk->commandTask[i]) {
                GFL_TCBRemove(vwk->commandTask[i]);
            }
        }
        GFL_TCBRemove(vwk->mainTask);
        GFL_TCBRemove(vwk->vintrTask);
        EasyChatInputViewMenu_Delete(vwk->menu);
        CellActorUnit_Delete(vwk->actorUnit);
        for (i = 0; i < 2; i++) {
            CellActorSystem_FreePltt(vwk->objResource[i].palette);
            CellActorSystem_FreeChars(vwk->objResource[i].chars);
            CellActorSystem_FreeCellAnims(vwk->objResource[i].cellAnims);
            CellActorSystem_FreePltt(vwk->objResource2[i].palette);
            CellActorSystem_FreeChars(vwk->objResource2[i].chars);
            CellActorSystem_FreeCellAnims(vwk->objResource2[i].cellAnims);
        }
        CellActorSystem_Delete();
        BmpWindow_FreeAllocator();
        GFL_BGSystemFree();
        GFL_HeapFree(vwk);
    }
}

TCB *EasyChatInputView_AddVTask(TCBFunction func, void *work, u32 priority) {
    return GFL_VBlankTCBAdd(func, work, priority);
}

static void EasyChatInputView_MainTask(TCB *tcb, void *data) {
    EasyChatInputView *vwk = data;

    CellActorSystem_Draw();
    if (vwk->menu != NULL) {
        EasyChatInputViewMenu_Main(vwk->menu);
    }
    if (vwk->printQueue != NULL) {
        PrintQueue_Main(vwk->printQueue);
        EasyChatInputView_FlushMessage(vwk);
    }
}

static void EasyChatInputView_VintrTask(TCB *tcb, void *data) {
    EasyChatInputView *vwk = data;

    if (vwk->lowerScreenChanged) {
        vwk->lowerScreenChanged = FALSE;
    }
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
}

void EasyChatInputView_SetCommand(EasyChatInputView *vwk, int cmd) {
    TCBFunction funcs[EASY_CHAT_INPUT_VIEW_COMMAND_COUNT] = {
        EasyChatInputView_CommandInit,
        EasyChatInputView_CommandQuit,
        EasyChatInputView_CommandFadeIn,
        EasyChatInputView_CommandUpdateEditArea,
        EasyChatInputView_CommandChangeKTEditArea,
        EasyChatInputView_CommandChangeKTCategory,
        EasyChatInputView_CommandChangeKTWordWindow,
        EasyChatInputView_CommandEditAreaToButton,
        EasyChatInputView_CommandButtonToEditArea,
        EasyChatInputView_CommandButtonToEditAreaSelect,
        EasyChatInputView_CommandEditAreaToCategory,
        EasyChatInputView_CommandCategoryToEditArea,
        EasyChatInputView_CommandCategoryToWordWindow,
        EasyChatInputView_CommandWordWindowToCategory,
        EasyChatInputView_CommandWordWindowToEditArea,
        EasyChatInputView_CommandWordWindowToButton,
        EasyChatInputView_CommandMoveEditAreaCursor,
        EasyChatInputView_CommandMoveButtonCursor,
        EasyChatInputView_CommandMoveCategoryCursor,
        EasyChatInputView_CommandMoveWordWindowCursor,
        EasyChatInputView_CommandScrollWordWindow,
        EasyChatInputView_CommandPushButton,
        EasyChatInputView_CommandNop22,
        EasyChatInputView_CommandUpdateEditAreaCursor,
        EasyChatInputView_CommandChangeCategoryModeDisable,
        EasyChatInputView_CommandChangeCategoryModeEnable,
        EasyChatInputView_CommandNop26,
        EasyChatInputView_CommandNop27,
        EasyChatInputView_CommandNop28,
        EasyChatInputView_CommandNop29,
        EasyChatInputView_CommandChangeCategoryMode,
        EasyChatInputView_CommandRedrawWordWindow,
        EasyChatInputView_CommandFlashSearchErase,
        EasyChatInputView_CommandMoveCategory,
        EasyChatInputView_CommandMoveWordWindow,
    };

    if (cmd < EASY_CHAT_INPUT_VIEW_COMMAND_COUNT) {
        EasyChatInputViewCommandWork *cwk = GFL_HeapAllocate(
            HEAPID_EASY_CHAT_INPUT, sizeof(EasyChatInputViewCommandWork), FALSE, "pms_input_view.c", 493);
        if (cwk) {
            int i;

            cwk->seq = 0;
            cwk->cmd = cmd;
            cwk->vwk = vwk;
            cwk->mwk = vwk->mwk;
            cwk->dwk = vwk->dwk;
            for (i = 0; i < EASY_CHAT_INPUT_VIEW_COMMAND_MAX; i++) {
                if (vwk->commandTask[i] == NULL) {
                    cwk->storePosition = i;
                    vwk->commandTask[i] =
                        GFL_TCBManagerAddTask(EasyChatInput_GetTCBManager(vwk->mwk), funcs[cmd], cwk, 1);
                    break;
                }
            }
        }
    }
}

BOOL EasyChatInputView_WaitCommandAll(EasyChatInputView *vwk) {
    int i;

    for (i = 0; i < EASY_CHAT_INPUT_VIEW_COMMAND_MAX; i++) {
        if (vwk->commandTask[i] != NULL) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL EasyChatInputView_WaitCommand(EasyChatInputView *vwk, int cmd) {
    int i;

    for (i = 0; i < EASY_CHAT_INPUT_VIEW_COMMAND_MAX; i++) {
        if (vwk->commandTask[i] != NULL) {
            EasyChatInputViewCommandWork *cwk = GFL_TCBGetData(vwk->commandTask[i]);
            if (cwk->cmd == cmd) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static void EasyChatInputView_DeleteCommand(EasyChatInputViewCommandWork *cwk) {
    GFL_TCBRemove(cwk->vwk->commandTask[cwk->storePosition]);
    cwk->vwk->commandTask[cwk->storePosition] = NULL;
    GFL_HeapFree(cwk);
}

static void EasyChatInputView_CommandInit(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    ArcTool *arc;

    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, HEAPID_EASY_CHAT_INPUT);
    EasyChatInputView_SetupBG(cwk);
    EasyChatInputView_SetupObjGraphic(cwk, arc);

    cwk->vwk->edit = EasyChatInputViewEdit_Create(cwk->vwk, cwk->mwk, cwk->dwk);
    EasyChatInputViewEdit_SetupGraphicDatas(cwk->vwk->edit, arc);
    cwk->vwk->category = EasyChatInputViewCategory_Create(cwk->vwk, cwk->mwk, cwk->dwk);
    EasyChatInputViewCategory_SetupGraphicDatas(cwk->vwk->category, arc);
    cwk->vwk->wordWindow = EasyChatInputViewWordWindow_Create(cwk->vwk, cwk->mwk, cwk->dwk);
    EasyChatInputViewWordWindow_SetupGraphicDatas(cwk->vwk->wordWindow);

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 30, 5, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 18, 5, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 31, 6, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 18, 6, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    GFL_BGSystemSetBGEnabled(6, FALSE);
    GFL_G2DIOLoadArcNCLR(arc, 4, 4, 0x80, 0xa0, 0x20, HEAPID_EASY_CHAT_INPUT);

    cwk->vwk->colors[0] = GX_RGB(11, 10, 10);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0xbc, &cwk->vwk->colors[0], sizeof(GXRgb));
    cwk->vwk->colors[1] = GX_RGB(20, 20, 21);
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0xbe, &cwk->vwk->colors[1], sizeof(GXRgb));

    GFL_BGSystemLoadArcNCGRStatic(arc, 18, 7, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 24, 7, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    GFL_BGSystemSetScriptPaletteNumber(7, 0, 0, 32, 32, 5);
    cwk->vwk->messageWindow = BmpWindow_CreateDynamic(7, 3, 5, 26, 7, 5, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(cwk->vwk->messageWindow), 7);
    cwk->vwk->messagePrinting = FALSE;
    if (EasyChatInput_HasStartSentence(cwk->mwk) ||
        EasyChatInput_GetInputMode(cwk->mwk) != EASY_CHAT_INPUT_MODE_SENTENCE) {
        EasyChatInputView_PrintMessage(cwk, 1);
    } else {
        EasyChatInputView_PrintMessage(cwk, 0);
    }
    EasyChatInputView_SetLowerScreen(cwk->vwk, FALSE);

    cwk->vwk->menu = EasyChatInputViewMenu_Create(cwk->vwk, cwk->mwk, cwk->dwk);
    EasyChatInputViewMenu_SetupEditButtons(cwk->vwk->menu);

    GFL_BGSystemSetBGEnabled(0, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GX_DispOn();
    GFL_BGSystemLoadArcNCGRStatic(arc, 16, 3, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    GFL_BGSystemLoadArcNCGRStatic(arc, 17, 3, 0x60, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    GFL_ArcToolFree(arc);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_SetupObjGraphic(EasyChatInputViewCommandWork *cwk, ArcTool *arc) {
    EasyChatInputView *vwk = cwk->vwk;
    int i;

    for (i = 0; i < 2; i++) {
        vwk->objResource[i].palette = CellActorSystem_LoadPltt(arc, 7, i, 0, HEAPID_EASY_CHAT_INPUT);
        vwk->objResource[i].chars = CellActorSystem_LoadChars(arc, 19, FALSE, i, HEAPID_EASY_CHAT_INPUT);
        vwk->objResource[i].cellAnims = CellActorSystem_LoadCellAnims(arc, 36, 42, HEAPID_EASY_CHAT_INPUT);
        vwk->objResource2[i].palette = CellActorSystem_LoadPltt(arc, 1, i, 0xe0, HEAPID_EASY_CHAT_INPUT);
        vwk->objResource2[i].chars = CellActorSystem_LoadChars(arc, 46, FALSE, i, HEAPID_EASY_CHAT_INPUT);
        vwk->objResource2[i].cellAnims = CellActorSystem_LoadCellAnims(arc, 34, 40, HEAPID_EASY_CHAT_INPUT);
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_QUIT_STEP_START_FADE = 0,
    EASY_CHAT_INPUT_VIEW_QUIT_STEP_WAIT_FADE = 1,
};

static void EasyChatInputView_CommandQuit(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_QUIT_STEP_START_FADE:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 5, 1, HEAPID_EASY_CHAT_INPUT);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_QUIT_STEP_WAIT_FADE:
        if (GFL_WipeIsFinished()) {
            BmpWindow_Free(cwk->vwk->messageWindow);
            EasyChatInputViewEdit_Delete(cwk->vwk->edit);
            EasyChatInputViewCategory_Delete(cwk->vwk->category);
            EasyChatInputViewWordWindow_Delete(cwk->vwk->wordWindow);
            GFL_FontFree(vwk->font);
            PrintQueue_Clear(vwk->printQueue);
            PrintQueue_Free(vwk->printQueue);
            vwk->printQueue = NULL;
            GFL_BGSystemReleaseBG(0);
            GFL_BGSystemReleaseBG(1);
            GFL_BGSystemReleaseBG(2);
            GFL_BGSystemReleaseBG(3);
            GFL_BGSystemReleaseBG(4);
            GFL_BGSystemReleaseBG(5);
            GFL_BGSystemReleaseBG(6);
            GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

static const BGSystemLCDConfig sEasyChatInputViewLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                               GX_BG0_AS_2D };

static const BGSetup sEasyChatInputViewBG0Setup = {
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
static const BGSetup sEasyChatInputViewBG1Setup = {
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
static const BGSetup sEasyChatInputViewBG2Setup = {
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
static const BGSetup sEasyChatInputViewBG3Setup = {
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
static const BGSetup sEasyChatInputViewBG4Setup = {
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
static const BGSetup sEasyChatInputViewBG5Setup = {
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
static const BGSetup sEasyChatInputViewBG6Setup = {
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
static const BGSetup sEasyChatInputViewBG7Setup = {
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

static void EasyChatInputView_SetupBG(EasyChatInputViewCommandWork *cwk) {
    EasyChatInputView *vwk = cwk->vwk;
    int i;

    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GFL_BGSystemSetVRAMBanks(&sEasyChatInputViewVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sEasyChatInputViewLCDConfig);
    GFL_BGSystemCreateBG(0, &sEasyChatInputViewBG0Setup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(1, &sEasyChatInputViewBG1Setup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(2, &sEasyChatInputViewBG2Setup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(3, &sEasyChatInputViewBG3Setup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(4, &sEasyChatInputViewBG4Setup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(5, &sEasyChatInputViewBG5Setup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(6, &sEasyChatInputViewBG6Setup, BGMODE_TEXT);
    GFL_BGSystemCreateBG(7, &sEasyChatInputViewBG7Setup, BGMODE_TEXT);
    for (i = 0; i <= 7; i++) {
        GFL_BGSystemClearScript(i);
        GFL_BGSystemSetBGEnabled(i, TRUE);
    }
    vwk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    vwk->printQueue = PrintQueue_Create(0x500, HEAPID_EASY_CHAT_INPUT);
}

enum {
    EASY_CHAT_INPUT_VIEW_FADEIN_STEP_START_FADE = 0,
    EASY_CHAT_INPUT_VIEW_FADEIN_STEP_WAIT_FADE = 1,
};

static void EasyChatInputView_CommandFadeIn(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_FADEIN_STEP_START_FADE:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 5, 1, HEAPID_EASY_CHAT_INPUT);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_FADEIN_STEP_WAIT_FADE:
        if (GFL_WipeIsFinished()) {
            cwk->seq++;
        }
        break;
    default:
        EasyChatInputView_DeleteCommand(cwk);
        break;
    }
}

static void EasyChatInputView_CommandUpdateEditArea(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    vwk->status = EASY_CHAT_INPUT_VIEW_FOCUS_EDIT;
    EasyChatInputViewEdit_UpdateEditArea(vwk->edit);
    EasyChatInputViewEdit_MoveCursor(vwk->edit, EasyChatInput_GetEditAreaCursorPosition(cwk->mwk));
    EasyChatInputViewMenu_UpdateSentenceType(vwk->menu);
    EasyChatInputViewMenu_UpdateEditButtons(vwk->menu);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandChangeKTEditArea(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;

    EasyChatInputView_ChangeKTEditArea(cwk->vwk, cwk->mwk, cwk->dwk);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandChangeKTCategory(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;

    EasyChatInputView_ChangeKTCategory(cwk->vwk, cwk->mwk, cwk->dwk);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandChangeKTWordWindow(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;

    EasyChatInputView_ChangeKTWordWindow(cwk->vwk, cwk->mwk, cwk->dwk);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandEditAreaToButton(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    vwk->status = EASY_CHAT_INPUT_VIEW_FOCUS_BUTTON;
    EasyChatInputViewEdit_VisibleCursor(vwk->edit, FALSE);
    EasyChatInputViewEdit_StopArrow(vwk->edit);
    EasyChatInputViewMenu_SetCursor(vwk->menu, EasyChatInput_GetButtonCursorPosition(vwk->mwk), TRUE);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandButtonToEditArea(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    vwk->status = EASY_CHAT_INPUT_VIEW_FOCUS_BUTTON;
    EasyChatInputViewEdit_VisibleCursor(vwk->edit, FALSE);
    EasyChatInputViewEdit_StopArrow(vwk->edit);
    EasyChatInputViewMenu_SetCursor(vwk->menu, EasyChatInput_GetButtonCursorPosition(vwk->mwk), FALSE);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandButtonToEditAreaSelect(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    vwk->status = EASY_CHAT_INPUT_VIEW_FOCUS_EDIT;
    EasyChatInputViewMenu_SetCursor(vwk->menu, EasyChatInput_GetButtonCursorPosition(vwk->mwk), FALSE);
    EasyChatInputViewEdit_ActiveArrow(vwk->edit);
    EasyChatInputViewEdit_VisibleCursor(vwk->edit, TRUE);
    EasyChatInputViewEdit_MoveCursor(vwk->edit, EasyChatInput_GetEditAreaCursorPosition(cwk->mwk));
    EasyChatInputView_DeleteCommand(cwk);
}

enum {
    EASY_CHAT_INPUT_VIEW_EDIT_TO_CATEGORY_STEP_SHOW_EDIT_CURSOR = 0,
    EASY_CHAT_INPUT_VIEW_EDIT_TO_CATEGORY_STEP_START_TRANSITION = 1,
    EASY_CHAT_INPUT_VIEW_EDIT_TO_CATEGORY_STEP_WAIT_TRANSITION = 2,
};

static void EasyChatInputView_CommandEditAreaToCategory(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_EDIT_TO_CATEGORY_STEP_SHOW_EDIT_CURSOR:
        EasyChatInputViewEdit_VisibleCursor(vwk->edit, TRUE);
        EasyChatInputViewEdit_MoveCursor(vwk->edit, EasyChatInput_GetEditAreaCursorPosition(cwk->mwk));
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_EDIT_TO_CATEGORY_STEP_START_TRANSITION:
        EasyChatInput_ResetSearch(cwk->mwk);
        EasyChatInputViewMenu_SetupCategoryButtons(vwk->menu);
        EasyChatInputViewEdit_StopCursor(vwk->edit);
        EasyChatInputViewEdit_StopArrow(vwk->edit);
        EasyChatInputViewCategory_StartEnableBG(vwk->category);
        EasyChatInputViewEdit_ScrollSet(vwk->edit, FALSE);
        if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
            EasyChatInputViewCategory_PrintSearchInput(vwk->category);
        }
        if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
            EasyChatInputView_PrintMessage(cwk, 2);
        } else {
            EasyChatInputView_PrintMessage(cwk, 4);
        }
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_EDIT_TO_CATEGORY_STEP_WAIT_TRANSITION:
        flag1 = EasyChatInputViewCategory_WaitEnableBG(vwk->category);
        flag2 = EasyChatInputViewEdit_ScrollWait(vwk->edit);
        if (flag1 && flag2) {
            EasyChatInputViewCategory_MoveCursor(vwk->category, EasyChatInput_GetCategoryCursorPosition(vwk->mwk));
            EasyChatInputViewCategory_VisibleCursor(vwk->category, TRUE);
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_MODE_DISABLE_STEP_START = 0,
    EASY_CHAT_INPUT_VIEW_MODE_DISABLE_STEP_CHANGE_SCREEN = 1,
    EASY_CHAT_INPUT_VIEW_MODE_DISABLE_STEP_WAIT_SCREEN = 2,
};

static void EasyChatInputView_CommandChangeCategoryModeDisable(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_MODE_DISABLE_STEP_START:
        cwk->seq++;
        // fallthrough
    case EASY_CHAT_INPUT_VIEW_MODE_DISABLE_STEP_CHANGE_SCREEN:
        EasyChatInputViewMenu_SetupCategoryButtons(vwk->menu);
        EasyChatInputViewCategory_ChangeModeScreen(vwk->category);
        EasyChatInputViewCategory_ChangeModeBG(vwk->category);
        if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
            EasyChatInputViewCategory_PrintSearchInput(vwk->category);
        }
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_MODE_DISABLE_STEP_WAIT_SCREEN:
        if (EasyChatInputViewCategory_WaitModeChange(vwk->category)) {
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_MODE_ENABLE_STEP_START_FLASH = 0,
    EASY_CHAT_INPUT_VIEW_MODE_ENABLE_STEP_WAIT_FLASH = 1,
    EASY_CHAT_INPUT_VIEW_MODE_ENABLE_STEP_WAIT_SCREEN = 2,
    EASY_CHAT_INPUT_VIEW_MODE_ENABLE_STEP_SHOW_CURSOR = 3,
};

static void EasyChatInputView_CommandChangeCategoryModeEnable(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_MODE_ENABLE_STEP_START_FLASH:
        EasyChatInputViewMenu_StartButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE);
        EasyChatInputViewCategory_StartResultList(vwk->category, FALSE);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_MODE_ENABLE_STEP_WAIT_FLASH:
        flag1 = EasyChatInputViewCategory_WaitResultList(vwk->category, FALSE);
        flag2 = EasyChatInputViewMenu_WaitButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE);
        if (flag1 && flag2) {
            EasyChatInputViewMenu_EndButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE);
            EasyChatInput_ResetSearch(cwk->mwk);
            EasyChatInputViewMenu_SetupCategoryButtons(vwk->menu);
            EasyChatInputViewCategory_VisibleCursor(vwk->category, FALSE);
            EasyChatInputViewCategory_ChangeModeScreen(vwk->category);
            EasyChatInputViewCategory_ChangeModeBG(vwk->category);
            if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
                EasyChatInputViewCategory_PrintSearchInput(vwk->category);
            }
            if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
                EasyChatInputView_PrintMessage(cwk, 2);
            } else {
                EasyChatInputView_PrintMessage(cwk, 4);
            }
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_MODE_ENABLE_STEP_WAIT_SCREEN:
        if (EasyChatInputViewCategory_WaitModeChange(vwk->category)) {
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_MODE_ENABLE_STEP_SHOW_CURSOR:
        EasyChatInputViewCategory_MoveCursor(vwk->category, EasyChatInput_GetCategoryCursorPosition(vwk->mwk));
        EasyChatInputViewCategory_VisibleCursor(vwk->category, TRUE);
        EasyChatInputView_DeleteCommand(cwk);
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_EDIT_STEP_START_BACK = 0,
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_EDIT_STEP_WAIT_BACK = 1,
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_EDIT_STEP_START_TRANSITION = 2,
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_EDIT_STEP_WAIT_TRANSITION = 3,
};

static void EasyChatInputView_CommandCategoryToEditArea(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_EDIT_STEP_START_BACK:
        if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
            EasyChatInputViewMenu_StartButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_BACK);
            EasyChatInputViewCategory_StartResultList(vwk->category, FALSE);
        } else {
            EasyChatInputViewMenu_StartReturn(vwk->menu);
        }
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_EDIT_STEP_WAIT_BACK:
        if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
            flag1 = EasyChatInputViewCategory_WaitResultList(vwk->category, FALSE);
            flag2 = EasyChatInputViewMenu_WaitButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_BACK);
        } else {
            flag1 = EasyChatInputViewMenu_WaitReturn(vwk->menu);
            flag2 = TRUE;
        }
        if (flag1 && flag2) {
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_EDIT_STEP_START_TRANSITION:
        EasyChatInputViewMenu_SetupEditButtons(vwk->menu);
        EasyChatInputViewCategory_VisibleCursor(vwk->category, FALSE);
        EasyChatInputViewCategory_StartDisableBG(vwk->category);
        EasyChatInputViewEdit_ScrollSet(vwk->edit, TRUE);
        if (EasyChatInput_HasStartSentence(cwk->mwk) ||
            EasyChatInput_GetInputMode(cwk->mwk) != EASY_CHAT_INPUT_MODE_SENTENCE) {
            EasyChatInputView_PrintMessage(cwk, 1);
        } else {
            EasyChatInputView_PrintMessage(cwk, 0);
        }
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_EDIT_STEP_WAIT_TRANSITION:
        flag1 = EasyChatInputViewCategory_WaitDisableBG(vwk->category);
        flag2 = EasyChatInputViewEdit_ScrollWait(vwk->edit);
        if (flag1 && flag2) {
            EasyChatInputViewEdit_ActiveArrow(vwk->edit);
            EasyChatInputViewEdit_ActiveCursor(vwk->edit);
            vwk->status = EASY_CHAT_INPUT_VIEW_FOCUS_EDIT;
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_START = 0,
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_WAIT_CURSOR = 1,
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_WAIT_SUBMIT = 2,
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_WAIT_FADEOUT = 3,
    EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_WAIT_FADEIN = 4,
};

static void EasyChatInputView_CommandCategoryToWordWindow(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_START:
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_WAIT_CURSOR:
        if (EasyChatInputViewCategory_WaitCursorDecide(vwk->category)) {
            EasyChatInputViewCategory_VisibleCursor(vwk->category, FALSE);
            EasyChatInputViewMenu_StartButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_SUBMIT);
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_WAIT_SUBMIT:
        if (EasyChatInputViewMenu_WaitButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_SUBMIT)) {
            EasyChatInputViewCategory_StartFadeOut(vwk->category);
            EasyChatInputViewCategory_StartResultList(vwk->category, FALSE);
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_WAIT_FADEOUT:
        flag1 = EasyChatInputViewCategory_WaitResultList(vwk->category, FALSE);
        flag2 = EasyChatInputViewCategory_WaitFadeOut(vwk->category);
        if (flag1 && flag2) {
            EasyChatInputViewMenu_SetupWordWindowButtons(vwk->menu);
            EasyChatInputViewWordWindow_SetupWords(vwk->wordWindow);
            EasyChatInputViewWordWindow_StartFadeIn(vwk->wordWindow);
            if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
                EasyChatInputView_PrintMessage(cwk, 3);
            } else {
                EasyChatInputView_PrintMessage(cwk, 5);
            }
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_CATEGORY_TO_WORD_WINDOW_STEP_WAIT_FADEIN:
        if (EasyChatInputViewWordWindow_WaitFadeIn(vwk->wordWindow)) {
            EasyChatInputViewWordWindow_MoveCursor(vwk->wordWindow,
                                                   EasyChatInput_GetWordWindowCursorPosition(vwk->mwk));
            EasyChatInputViewWordWindow_SetScrollBar(vwk->wordWindow, EasyChatInput_GetWordWindowTopLine(vwk->mwk),
                                                     EasyChatInput_GetWordWinScrollMax(vwk->mwk));
            EasyChatInputViewWordWindow_VisibleCursor(vwk->wordWindow, TRUE);
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_START_RETURN = 0,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_WAIT_RETURN = 1,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_SETUP_BUTTONS = 2,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_START_FADEOUT = 3,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_WAIT_FADEOUT = 4,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_START_FADEIN = 5,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_WAIT_FADEIN = 6,
};

static void EasyChatInputView_CommandWordWindowToCategory(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;
    u32 searchCount = EasyChatInput_GetSearchResultCount(cwk->mwk);
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_START_RETURN:
        EasyChatInputViewMenu_StartReturn(vwk->menu);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_WAIT_RETURN:
        if (EasyChatInputViewMenu_WaitReturn(vwk->menu)) {
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_SETUP_BUTTONS:
        EasyChatInputViewMenu_SetupCategoryButtons(vwk->menu);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_START_FADEOUT:
        EasyChatInputViewWordWindow_VisibleCursor(vwk->wordWindow, FALSE);
        EasyChatInputViewWordWindow_StartFadeOut(vwk->wordWindow);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_WAIT_FADEOUT:
        if (EasyChatInputViewWordWindow_WaitFadeOut(vwk->wordWindow)) {
            EasyChatInputViewCategory_ChangeModeBG(vwk->category);
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_START_FADEIN: {
        BOOL flag = FALSE;

        EasyChatInputView_SetLowerScreen(cwk->vwk, FALSE);
        EasyChatInputViewCategory_StartFadeIn(vwk->category);
        if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
            EasyChatInputViewCategory_StartResultList(vwk->category, flag);
        } else {
            if (searchCount) {
                flag = TRUE;
            }
            EasyChatInputViewCategory_StartResultList(vwk->category, flag);
        }
        if (EasyChatInput_GetCategoryMode(cwk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
            EasyChatInputView_PrintMessage(cwk, 2);
        } else {
            EasyChatInputView_PrintMessage(cwk, 4);
        }
        cwk->seq++;
        break;
    }
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_CATEGORY_STEP_WAIT_FADEIN:
        flag1 = EasyChatInputViewCategory_WaitFadeIn(vwk->category);
        flag2 = EasyChatInputViewCategory_WaitResultList(vwk->category, searchCount ? TRUE : FALSE);
        if (flag1 && flag2) {
            EasyChatInputViewCategory_MoveCursor(vwk->category, EasyChatInput_GetCategoryCursorPosition(vwk->mwk));
            EasyChatInputViewCategory_VisibleCursor(vwk->category, TRUE);
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_START = 0,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_WAIT_CURSOR = 1,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_WAIT_TRANSITION = 2,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_WAIT_FADEIN = 3,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_WAIT_BRIGHT = 4,
};

static void EasyChatInputView_CommandWordWindowToEditArea(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;
    BOOL flag1, flag2;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_START:
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_WAIT_CURSOR:
        if (EasyChatInputViewWordWindow_WaitCursorDecide(vwk->wordWindow)) {
            EasyChatInputViewMenu_SetupEditButtons(vwk->menu);
            EasyChatInputViewWordWindow_VisibleCursor(vwk->wordWindow, FALSE);
            EasyChatInputViewWordWindow_StartFadeOut(vwk->wordWindow);
            EasyChatInputViewEdit_ScrollSet(vwk->edit, TRUE);
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_WAIT_TRANSITION:
        flag1 = EasyChatInputViewWordWindow_WaitFadeOut(vwk->wordWindow);
        flag2 = EasyChatInputViewEdit_ScrollWait(vwk->edit);
        if (flag1 && flag2) {
            EasyChatInputViewCategory_SetDisableBG(vwk->category);
            EasyChatInputView_SetLowerScreen(cwk->vwk, FALSE);
            EasyChatInputViewCategory_StartFadeIn(vwk->category);
            if (EasyChatInput_HasStartSentence(cwk->mwk) ||
                EasyChatInput_GetInputMode(cwk->mwk) != EASY_CHAT_INPUT_MODE_SENTENCE) {
                EasyChatInputView_PrintMessage(cwk, 1);
            } else {
                EasyChatInputView_PrintMessage(cwk, 0);
            }
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_WAIT_FADEIN:
        if (EasyChatInputViewCategory_WaitFadeIn(vwk->category)) {
            EasyChatInputViewCategory_StartBrightDown(vwk->category);
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_EDIT_STEP_WAIT_BRIGHT:
        if (EasyChatInputViewCategory_WaitBrightDown(vwk->category)) {
            EasyChatInputViewEdit_UpdateEditArea(vwk->edit);
            EasyChatInputViewEdit_VisibleCursor(vwk->edit, TRUE);
            EasyChatInputViewEdit_ActiveArrow(vwk->edit);
            EasyChatInputViewEdit_ActiveCursor(vwk->edit);
            vwk->status = EASY_CHAT_INPUT_VIEW_FOCUS_EDIT;
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_BUTTON_STEP_START_FADEOUT = 0,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_BUTTON_STEP_WAIT_FADEOUT = 1,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_BUTTON_STEP_WAIT_FADEIN = 2,
    EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_BUTTON_STEP_WAIT_BRIGHT = 3,
};

static void EasyChatInputView_CommandWordWindowToButton(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_BUTTON_STEP_START_FADEOUT:
        EasyChatInputViewWordWindow_VisibleCursor(vwk->wordWindow, FALSE);
        EasyChatInputViewWordWindow_StartFadeOut(vwk->wordWindow);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_BUTTON_STEP_WAIT_FADEOUT:
        if (EasyChatInputViewWordWindow_WaitFadeOut(vwk->wordWindow)) {
            EasyChatInputViewCategory_SetDisableBG(vwk->category);
            EasyChatInputView_SetLowerScreen(cwk->vwk, FALSE);
            EasyChatInputViewCategory_StartFadeIn(vwk->category);
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_BUTTON_STEP_WAIT_FADEIN:
        if (EasyChatInputViewCategory_WaitFadeIn(vwk->category)) {
            EasyChatInputViewCategory_StartBrightDown(vwk->category);
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_WINDOW_TO_BUTTON_STEP_WAIT_BRIGHT:
        if (EasyChatInputViewCategory_WaitBrightDown(vwk->category)) {
            EasyChatInputViewEdit_UpdateEditArea(vwk->edit);
            EasyChatInputViewEdit_VisibleCursor(vwk->edit, FALSE);
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

static void EasyChatInputView_CommandMoveEditAreaCursor(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    EasyChatInputViewEdit_MoveCursor(vwk->edit, EasyChatInput_GetEditAreaCursorPosition(vwk->mwk));
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandMoveButtonCursor(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    EasyChatInputViewMenu_SetCursor(vwk->menu, EasyChatInput_GetButtonCursorPosition(vwk->mwk), TRUE);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandMoveCategoryCursor(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    EasyChatInputViewCategory_MoveCursor(vwk->category, EasyChatInput_GetCategoryCursorPosition(vwk->mwk));
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandMoveWordWindowCursor(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    EasyChatInputViewWordWindow_MoveCursor(vwk->wordWindow, EasyChatInput_GetWordWindowCursorPosition(vwk->mwk));
    EasyChatInputView_DeleteCommand(cwk);
}

enum {
    EASY_CHAT_INPUT_VIEW_SCROLL_WORD_WINDOW_STEP_START = 0,
    EASY_CHAT_INPUT_VIEW_SCROLL_WORD_WINDOW_STEP_WAIT = 1,
};

static void EasyChatInputView_CommandScrollWordWindow(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_SCROLL_WORD_WINDOW_STEP_START:
        EasyChatInputViewWordWindow_StartScroll(vwk->wordWindow, EasyChatInput_GetWordWindowScrollVector(vwk->mwk));
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_SCROLL_WORD_WINDOW_STEP_WAIT:
        if (EasyChatInputViewWordWindow_WaitScroll(vwk->wordWindow)) {
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

static void EasyChatInputView_CommandPushButton(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    EasyChatInputViewMenu_FlashButton(vwk->menu, EasyChatInput_GetButtonCursorPosition(cwk->mwk), TRUE);
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandNop22(TCB *tcb, void *data) {
    EasyChatInputView_DeleteCommand(data);
}

static void EasyChatInputView_CommandUpdateEditAreaCursor(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    if (vwk->status != EASY_CHAT_INPUT_VIEW_FOCUS_BUTTON) {
        EasyChatInputViewEdit_ActiveCursor(vwk->edit);
    }
    EasyChatInputView_DeleteCommand(cwk);
}

static void EasyChatInputView_CommandNop26(TCB *tcb, void *data) {
    EasyChatInputView_DeleteCommand(data);
}

static void EasyChatInputView_CommandNop27(TCB *tcb, void *data) {
    EasyChatInputView_DeleteCommand(data);
}

static void EasyChatInputView_CommandNop28(TCB *tcb, void *data) {
    EasyChatInputView_DeleteCommand(data);
}

static void EasyChatInputView_CommandNop29(TCB *tcb, void *data) {
    EasyChatInputView_DeleteCommand(data);
}

enum {
    EASY_CHAT_INPUT_VIEW_CHANGE_MODE_STEP_START_RESULTS = 0,
    EASY_CHAT_INPUT_VIEW_CHANGE_MODE_STEP_WAIT_RESULTS = 1,
    EASY_CHAT_INPUT_VIEW_CHANGE_MODE_STEP_END = 2,
};

static void EasyChatInputView_CommandChangeCategoryMode(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;
    u32 searchCount = EasyChatInput_GetSearchResultCount(cwk->mwk);

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_CHANGE_MODE_STEP_START_RESULTS:
        EasyChatInputViewMenu_UpdateSearchButtons(vwk->menu);
        EasyChatInputViewCategory_PrintSearchInput(vwk->category);
        EasyChatInputViewCategory_StartResultList(vwk->category, searchCount ? TRUE : FALSE);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_CHANGE_MODE_STEP_WAIT_RESULTS:
        if (EasyChatInputViewCategory_WaitResultList(vwk->category, searchCount ? TRUE : FALSE)) {
            cwk->seq++;
        }
        break;
    case EASY_CHAT_INPUT_VIEW_CHANGE_MODE_STEP_END:
        EasyChatInputView_DeleteCommand(cwk);
        break;
    }
}

static void EasyChatInputView_CommandRedrawWordWindow(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    EasyChatInputViewWordWindow_RedrawWords(vwk->wordWindow, EasyChatInput_GetWordWindowTopLine(vwk->mwk));
    EasyChatInputView_DeleteCommand(cwk);
}

enum {
    EASY_CHAT_INPUT_VIEW_FLASH_ERASE_STEP_START = 0,
    EASY_CHAT_INPUT_VIEW_FLASH_ERASE_STEP_WAIT = 1,
};

static void EasyChatInputView_CommandFlashSearchErase(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_FLASH_ERASE_STEP_START:
        EasyChatInputViewMenu_StartButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_ERASE);
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_FLASH_ERASE_STEP_WAIT:
        if (EasyChatInputViewMenu_WaitButton(vwk->menu, EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_ERASE)) {
            if (*vwk->keyMode == KEY_MODE_KEY &&
                EasyChatInput_GetCategoryCursorPosition(vwk->mwk) == EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_1 &&
                EasyChatInput_GetCategoryPositionSaved(vwk->mwk) == EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_1) {
                EasyChatInputViewMenu_SetCursor(vwk->menu, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE, TRUE);
            } else {
                EasyChatInputViewMenu_SetCursor(vwk->menu, 0, FALSE);
            }
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_CATEGORY_DECIDE_STEP_START = 0,
    EASY_CHAT_INPUT_VIEW_CATEGORY_DECIDE_STEP_WAIT = 1,
};

static void EasyChatInputView_CommandMoveCategory(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_CATEGORY_DECIDE_STEP_START:
        EasyChatInputViewCategory_StartCursorDecide(vwk->category, EasyChatInput_GetCategoryCursorPosition(vwk->mwk));
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_CATEGORY_DECIDE_STEP_WAIT:
        if (EasyChatInputViewCategory_WaitCursorDecide(vwk->category)) {
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

enum {
    EASY_CHAT_INPUT_VIEW_WORD_DECIDE_STEP_START = 0,
    EASY_CHAT_INPUT_VIEW_WORD_DECIDE_STEP_WAIT = 1,
};

static void EasyChatInputView_CommandMoveWordWindow(TCB *tcb, void *data) {
    EasyChatInputViewCommandWork *cwk = data;
    EasyChatInputView *vwk = cwk->vwk;

    switch (cwk->seq) {
    case EASY_CHAT_INPUT_VIEW_WORD_DECIDE_STEP_START:
        EasyChatInputViewWordWindow_StartCursorDecide(vwk->wordWindow,
                                                      EasyChatInput_GetWordWindowCursorPosition(vwk->mwk));
        cwk->seq++;
        break;
    case EASY_CHAT_INPUT_VIEW_WORD_DECIDE_STEP_WAIT:
        if (EasyChatInputViewWordWindow_WaitCursorDecide(vwk->wordWindow)) {
            EasyChatInputView_DeleteCommand(cwk);
        }
        break;
    }
}

u32 EasyChatInputView_GetSentenceEditPositionMax(EasyChatInputView *vwk) {
    return EasyChatInputViewEdit_GetWordCount(vwk->edit);
}

u16 EasyChatInputView_GetSentenceWord(EasyChatInputView *vwk, u32 index) {
    return EasyChatInputViewEdit_GetWordIndex(vwk->edit, index);
}

void EasyChatInputView_GetSentenceWordArea(EasyChatInputView *vwk, TouchRect *rect, u8 index) {
    EasyChatInputViewEdit_GetWordArea(vwk->edit, rect, index);
}

int EasyChatInputView_GetButtonFlashResult(EasyChatInputView *vwk) {
    if (EasyChatInputViewMenu_IsFlashFinished(vwk->menu, EasyChatInput_GetButtonCursorPosition(vwk->mwk))) {
        return EASY_CHAT_INPUT_VIEW_BUTTON_FLASH_DONE;
    }
    return EASY_CHAT_INPUT_VIEW_BUTTON_FLASH_PENDING;
}

void EasyChatInputView_SetSentenceArrow(EasyChatInputView *vwk, u32 which) {
    EasyChatInputViewMenu_SetSentenceArrow(vwk->menu, which);
}

EasyChatInputViewMenu *EasyChatInputView_GetMenu(EasyChatInputView *vwk) {
    return vwk->menu;
}

CellActorUnit *EasyChatInputView_GetActorUnit(EasyChatInputView *vwk) {
    return vwk->actorUnit;
}

Font *EasyChatInputView_GetFont(EasyChatInputView *vwk) {
    return vwk->font;
}

PrintQueue *EasyChatInputView_GetPrintQueue(EasyChatInputView *vwk) {
    return vwk->printQueue;
}

void EasyChatInputView_GetObjResource2(EasyChatInputView *vwk, EasyChatInputViewObjResource *res, u32 lcd) {
    *res = vwk->objResource2[lcd];
}

void EasyChatInputView_GetObjResource(EasyChatInputView *vwk, EasyChatInputViewObjResource *res, u32 lcd,
                                      u32 bgPriority) {
    *res = vwk->objResource[lcd];
}

CellActor *EasyChatInputView_AddActor(EasyChatInputView *vwk, const EasyChatInputViewObjResource *res, u32 x, u32 y,
                                      u32 priority, int drawArea) {
    CellActorSetup setup;
    CellActor *actor;
    u32 irq;
    u16 surface;

    setup.x = x;
    setup.y = y;
    setup.priority = priority;
    setup.bgPriority = 0;
    setup.sequence = 0;
    if (drawArea == NNS_G2D_VRAM_TYPE_2DSUB) {
        surface = CELL_ACTOR_SURFACE_SUB;
    } else {
        surface = CELL_ACTOR_SURFACE_MAIN;
    }
    irq = OS_DisableInterrupts();
    actor = CellActor_Create(vwk->actorUnit, res->chars, res->palette, res->cellAnims, &setup, surface,
                             HEAPID_EASY_CHAT_INPUT);
    OS_RestoreInterrupts(irq);
    if (actor) {
        CellActor_SetAutoAnim(actor, TRUE);
        CellActor_SetAutoAnimSpeed(actor, FX32_ONE);
    }
    return actor;
}

int EasyChatInputView_GetWordWindowScrollDirection(EasyChatInputView *vwk, u32 unused, u32 pos) {
    CellActorPosition barPosition;

    if (!EasyChatInputViewWordWindow_GetScrollBarPosition(vwk->wordWindow, &barPosition)) {
        return EASY_CHAT_INPUT_VIEW_SCROLL_Y_UNAVAILABLE;
    }
    if (pos < barPosition.y) {
        return EASY_CHAT_INPUT_VIEW_SCROLL_Y_ABOVE;
    }
    if (pos > barPosition.y) {
        return EASY_CHAT_INPUT_VIEW_SCROLL_Y_BELOW;
    }
    if (pos == barPosition.y) {
        return EASY_CHAT_INPUT_VIEW_SCROLL_Y_EQUAL;
    }
    return EASY_CHAT_INPUT_VIEW_SCROLL_Y_UNAVAILABLE;
}

void EasyChatInputView_SetWordWindowScrollBarY(EasyChatInputView *vwk, u32 y) {
    EasyChatInputViewWordWindow_SetScrollBarY(vwk->wordWindow, y);
}

u32 EasyChatInputView_GetWordWindowScrollBarPosition(EasyChatInputView *vwk, u32 count) {
    return EasyChatInputViewWordWindow_GetScrollBarLine(vwk->wordWindow, count);
}

void EasyChatInputView_SetLowerScreen(EasyChatInputView *vwk, BOOL categories) {
    u32 fileId, paletteOffset;

    if (categories) {
        fileId = 29;
        paletteOffset = 0x60;
    } else {
        fileId = 28;
        paletteOffset = 0;
    }
    GFL_G2DIOLoadNSCRAsync(vwk->arc, fileId, 3, 0, paletteOffset, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    vwk->lowerScreenChanged = TRUE;
    vwk->lowerScreenCategories = categories;
}

static void EasyChatInputView_PrintMessage(EasyChatInputViewCommandWork *cwk, u32 msg) {
    u32 messageIds[] = { 22, 23, 27, 24, 25, 26 };
    MessageData *messageData;
    StringBuf *str;

    GFL_BitmapFill(BmpWindow_GetBitmap(cwk->vwk->messageWindow), 7);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, EASY_CHAT_INPUT_VIEW_MESSAGE_FILE,
                                            HEAPID_EASY_CHAT_INPUT);
    str = GFL_MessageDataLoadStringBufferNew(messageData, messageIds[msg]);
    PrintQueue_PrintColor(cwk->vwk->printQueue, BmpWindow_GetBitmap(cwk->vwk->messageWindow), 2, 4, str, cwk->vwk->font,
                          PRINT_COLOR(14, 15, 7));
    cwk->vwk->messagePrinting = TRUE;
    GFL_StringBufFree(str);
    GFL_MessageDataFree(messageData);
}

static void EasyChatInputView_FlushMessage(EasyChatInputView *vwk) {
    if (vwk->messagePrinting) {
        if (!PrintQueue_IsBitmapPending(vwk->printQueue, BmpWindow_GetBitmap(vwk->messageWindow))) {
            BmpWindow_Transfer(vwk->messageWindow);
            vwk->messagePrinting = FALSE;
        }
    }
}

void EasyChatInputView_ChangeKTEditArea(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                        const EasyChatInputData *dwk) {
    if (*vwk->keyMode == KEY_MODE_TOUCH) {
        EasyChatInputViewEdit_VisibleCursor(vwk->edit, FALSE);
        EasyChatInputViewMenu_SetCursor(vwk->menu, EasyChatInput_GetButtonCursorPosition(vwk->mwk), FALSE);
    } else if (vwk->status == EASY_CHAT_INPUT_VIEW_FOCUS_BUTTON) {
        EasyChatInputViewEdit_VisibleCursor(vwk->edit, FALSE);
        EasyChatInputViewMenu_SetCursor(vwk->menu, EasyChatInput_GetButtonCursorPosition(vwk->mwk), TRUE);
    } else {
        EasyChatInputViewEdit_VisibleCursor(vwk->edit, TRUE);
        EasyChatInputViewMenu_SetCursor(vwk->menu, EasyChatInput_GetButtonCursorPosition(vwk->mwk), FALSE);
    }
}

void EasyChatInputView_ChangeKTCategory(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                        const EasyChatInputData *dwk) {
    EasyChatInputViewCategory_VisibleCursor(vwk->category, TRUE);
    if (*vwk->keyMode == KEY_MODE_TOUCH) {
        if (EasyChatInput_GetCategoryMode(mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
            EasyChatInputViewMenu_SetCursor(vwk->menu, 0, FALSE);
        }
    } else {
        EasyChatInputViewCategory_MoveCursor(vwk->category, EasyChatInput_GetCategoryCursorPosition(vwk->mwk));
    }
}

void EasyChatInputView_ChangeKTWordWindow(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                          const EasyChatInputData *dwk) {
    EasyChatInputViewWordWindow_VisibleCursor(vwk->wordWindow, TRUE);
}
