#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "demo/title/title.h"
#include "demo/title/title_delete_save.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "system/save_data/save_data_outside.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_bmp_menu.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_wipe.h"

// Deleting the save data, from the title screen with Up, Select and B: two questions, then every save block is
// cleared and the game restarts

enum {
    STATE_INIT,
    STATE_WAIT_WIPE_IN,
    STATE_PRINT_QUESTION,
    STATE_ASK,
    STATE_PRINT_WARNING,
    STATE_ASK_AGAIN,
    STATE_DELETE,
    STATE_WAIT_WIPE_OUT,
    STATE_END,
};

// The messages of system message file 4
enum {
    MESSAGE_DELETE_ALL,
    MESSAGE_NO_WAY_TO_RECOVER,
    MESSAGE_DELETING,
};

// The save blocks that deleting clears
#define SAVE_BLOCK_COUNT 21

typedef struct {
    TCB *vblankTask;
    Font *font;
    MsgData *msgData;
    u8 langId;
    StrBuf *stringBuffer;
    PrintStream *printStream;
    TCBExManager *tcbManager;
    BmpWin *window;
    BmpMenu *dialog;
    KeyCursor *keyCursor;
    // Whether the message was already told to go on past its pause
    BOOL continued;
} DeleteSaveWork;

static BOOL DeleteSave_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DeleteSave_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DeleteSave_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void DeleteSave_Start(DeleteSaveWork *wk, u32 *state);
static void DeleteSave_WaitWipeIn(DeleteSaveWork *wk, u32 *state);
static void DeleteSave_PrintQuestion(DeleteSaveWork *wk, u32 *state);
static void DeleteSave_Ask(DeleteSaveWork *wk, u32 *state);
static void DeleteSave_PrintWarning(DeleteSaveWork *wk, u32 *state);
static void DeleteSave_AskAgain(DeleteSaveWork *wk, u32 *state);
static void DeleteSave_Delete(DeleteSaveWork *wk, u32 *state);
static void DeleteSave_WaitWipeOut(DeleteSaveWork *wk, u32 *state);
static void DeleteSave_InitVRAM(void);
static void DeleteSave_InitBG(void);
static void DeleteSave_FreeBG(void);
static void DeleteSave_InitMessage(DeleteSaveWork *wk);
static void DeleteSave_FreeMessage(DeleteSaveWork *wk);
static void DeleteSave_InitWindow(DeleteSaveWork *wk);
static void DeleteSave_FreeWindow(DeleteSaveWork *wk);
static void DeleteSave_AddVBlankTask(DeleteSaveWork *wk);
static void DeleteSave_RemoveVBlankTask(DeleteSaveWork *wk);
static void DeleteSave_Print(DeleteSaveWork *wk, u32 messageId);
static BOOL DeleteSave_UpdatePrint(DeleteSaveWork *wk);
static void DeleteSave_OpenYesNumber(DeleteSaveWork *wk);
static void DeleteSave_WipeIn(void);
static void DeleteSave_WipeOut(void);

const GameProcFunctions DELETE_SAVE_PROC_FUNCTIONS = { DeleteSave_Init, DeleteSave_Main, DeleteSave_Exit };

// Stepped at VBlank while the save is deleted, as the VBlank tasks do not run then
static WaitIcon *sWaitIcon;

static BOOL DeleteSave_Init(GameProc *proc, u32 *state, void *param, void *work) {
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_SAVEDATA_DELETE, 0x30000);
    MI_CpuFill8(GFL_ProcInitSubsystem(proc, sizeof(DeleteSaveWork), HEAPID_SAVEDATA_DELETE), 0, sizeof(DeleteSaveWork));
    return TRUE;
}

static BOOL DeleteSave_Main(GameProc *proc, u32 *state, void *param, void *work) {
    switch (*state) {
    case STATE_INIT:
        DeleteSave_Start(work, state);
        break;
    case STATE_WAIT_WIPE_IN:
        DeleteSave_WaitWipeIn(work, state);
        break;
    case STATE_PRINT_QUESTION:
        DeleteSave_PrintQuestion(work, state);
        break;
    case STATE_ASK:
        DeleteSave_Ask(work, state);
        break;
    case STATE_PRINT_WARNING:
        DeleteSave_PrintWarning(work, state);
        break;
    case STATE_ASK_AGAIN:
        DeleteSave_AskAgain(work, state);
        break;
    case STATE_DELETE:
        DeleteSave_Delete(work, state);
        break;
    case STATE_WAIT_WIPE_OUT:
        DeleteSave_WaitWipeOut(work, state);
        break;
    case STATE_END:
        return TRUE;
    }
    return FALSE;
}

// Goes back to the title screen
static BOOL DeleteSave_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_SAVEDATA_DELETE);
    GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &TITLE_PROC_FUNCTIONS, NULL);
    return TRUE;
}

static void DeleteSave_Start(DeleteSaveWork *wk, u32 *state) {
    DeleteSave_InitVRAM();
    DeleteSave_InitBG();
    DeleteSave_InitMessage(wk);
    DeleteSave_InitWindow(wk);
    DeleteSave_AddVBlankTask(wk);
    DeleteSave_WipeIn();
    *state = STATE_WAIT_WIPE_IN;
}

static void DeleteSave_WaitWipeIn(DeleteSaveWork *wk, u32 *state) {
    if (GFL_WipeIsFinished() == TRUE) {
        DeleteSave_Print(wk, MESSAGE_DELETE_ALL);
        *state = STATE_PRINT_QUESTION;
    }
}

static void DeleteSave_PrintQuestion(DeleteSaveWork *wk, u32 *state) {
    if (DeleteSave_UpdatePrint(wk) == FALSE) {
        DeleteSave_OpenYesNumber(wk);
        *state = STATE_ASK;
    }
}

static void DeleteSave_Ask(DeleteSaveWork *wk, u32 *state) {
    switch (ConfirmDialog_Update(wk->dialog)) {
    case CONFIRM_DIALOG_RESULT_YES:
        DeleteSave_Print(wk, MESSAGE_NO_WAY_TO_RECOVER);
        *state = STATE_PRINT_WARNING;
        break;
    case BMPMENU_CANCEL:
        DeleteSave_WipeOut();
        *state = STATE_WAIT_WIPE_OUT;
        break;
    }
}

static void DeleteSave_PrintWarning(DeleteSaveWork *wk, u32 *state) {
    if (DeleteSave_UpdatePrint(wk) == FALSE) {
        DeleteSave_OpenYesNumber(wk);
        *state = STATE_ASK_AGAIN;
    }
}

static void DeleteSave_AskAgain(DeleteSaveWork *wk, u32 *state) {
    switch (ConfirmDialog_Update(wk->dialog)) {
    case CONFIRM_DIALOG_RESULT_YES:
        DeleteSave_Print(wk, MESSAGE_DELETING);
        *state = STATE_DELETE;
        break;
    case BMPMENU_CANCEL:
        DeleteSave_WipeOut();
        *state = STATE_WAIT_WIPE_OUT;
        break;
    }
}

static void DeleteSave_VBlank(void *data) {
    WaitIcon_Main(sWaitIcon);
}

// Once the last message is shown, clears the save and restarts the game
static void DeleteSave_Delete(DeleteSaveWork *wk, u32 *state) {
    SaveControl *save;
    u32 i;

    if (DeleteSave_UpdatePrint(wk) == FALSE) {
        sWaitIcon = WaitIcon_Create(NULL, wk->window, 15, 16, HEAPID_SAVEDATA_DELETE);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(wk->window));
        GFL_VBlankSetCallback(DeleteSave_VBlank, NULL);
        save = SaveControl_GetInstance();
        GFL_OvlLoad(OVERLAY_ID(331));
        SaveOutside_Erase(HEAPID_SAVEDATA_DELETE);
        GFL_OvlUnload(OVERLAY_ID(331));
        DreamRadar_EraseSaveData(HEAPID_SAVEDATA_DELETE);
        SaveControl_Erase(save);
        for (i = 0; i < SAVE_BLOCK_COUNT; i++) {
            if (SaveControl_OpenExtraBlock(save, i, HEAPID_SAVEDATA_DELETE) == TRUE) {
                SaveControl_ClearExtraBlock(save, i, HEAPID_SAVEDATA_DELETE);
            }
            freeIntermediateSaveExtraBlksAfterLoad(save, i);
        }
        GFL_VBlankResetCallback();
        OS_ResetSystem(0);
    }
}

static void DeleteSave_WaitWipeOut(DeleteSaveWork *wk, u32 *state) {
    if (GFL_WipeIsFinished() == TRUE) {
        DeleteSave_RemoveVBlankTask(wk);
        DeleteSave_FreeWindow(wk);
        DeleteSave_FreeMessage(wk);
        DeleteSave_FreeBG();
        *state = STATE_END;
    }
}

static void DeleteSave_InitVRAM(void) {
    BGSystemVRAMConfig vramConfig = {
        GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
        GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
        GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
    };

    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&vramConfig);
}

// The message window on BG 0 over a blue backdrop
static void DeleteSave_InitBG(void) {
    GFL_BGSystemCreate(HEAPID_SAVEDATA_DELETE);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x00000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };

        GFL_BGSystemCreateBG(0, &setup, BGMODE_TEXT);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    }
    GFL_BGSystemResetStdPalette(0, GX_RGB(12, 12, 31));
    GFL_BGSystemResetStdPalette(4, GX_RGB(12, 12, 31));
}

static void DeleteSave_FreeBG(void) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, FALSE);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemFree();
}

// The messages are read in language 0 while the screen is up
static void DeleteSave_InitMessage(DeleteSaveWork *wk) {
    wk->langId = GFL_MessageDataGetDefaultLangID();
    GFL_MessageDataSetDefaultLangID(0);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_DELETE_SAVE, HEAPID_SAVEDATA_DELETE);
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, HEAPID_SAVEDATA_DELETE);
    wk->stringBuffer = GFL_StringBufCreate(1024, HEAPID_SAVEDATA_DELETE);
    wk->tcbManager = GFL_TCBExManagerCreate(HEAPID_SAVEDATA_DELETE, HEAPID_SAVEDATA_DELETE, 1, 4);
    wk->keyCursor = KeyCursor_Create(15, TRUE, FALSE, HEAPID_SAVEDATA_DELETE);
}

static void DeleteSave_FreeMessage(DeleteSaveWork *wk) {
    KeyCursor_Free(wk->keyCursor);
    GFL_TCBExManagerFree(wk->tcbManager);
    GFL_StringBufFree(wk->stringBuffer);
    GFL_FontFree(wk->font);
    GFL_MessageDataFree(wk->msgData);
    GFL_MessageDataSetDefaultLangID(wk->langId);
}

static void DeleteSave_InitWindow(DeleteSaveWork *wk) {
    BmpWindow_InitAllocator(HEAPID_SAVEDATA_DELETE);
    wk->window = BmpWindow_CreateDynamic(0, 1, 19, 30, 4, 15, 1);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_SAVEDATA_DELETE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 15 * 0x20, 0x20, HEAPID_SAVEDATA_DELETE);
}

static void DeleteSave_FreeWindow(DeleteSaveWork *wk) {
    BmpWindow_Free(wk->window);
    BmpWindow_FreeAllocator();
}

static void DeleteSave_VBlankTask(TCB *tcb, void *data) {
    GFL_BGSystemUpdate();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

static void DeleteSave_AddVBlankTask(DeleteSaveWork *wk) {
    wk->vblankTask = GFL_VBlankTCBAdd(DeleteSave_VBlankTask, wk, 0);
}

static void DeleteSave_RemoveVBlankTask(DeleteSaveWork *wk) {
    GFL_TCBRemove(wk->vblankTask);
}

static void DeleteSave_Print(DeleteSaveWork *wk, u32 messageId) {
    GFL_MessageDataLoadStringBuffer(wk->msgData, messageId, wk->stringBuffer);
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->window), 15);
    BmpWindow_DrawFrame(wk->window, WINFRAME_TRANSFER_NONE, 1, 14);
    wk->printStream = PrintStream_Create(wk->window, 0, 0, wk->stringBuffer, wk->font, TextSpeed_GetWait(0),
                                         wk->tcbManager, 10, HEAPID_SAVEDATA_DELETE, 15);
    wk->continued = FALSE;
    BmpWindow_Transfer(wk->window);
}

// Returns FALSE once the message has ended
static BOOL DeleteSave_UpdatePrint(DeleteSaveWork *wk) {
    GFL_TCBExManagerUpdate(wk->tcbManager);
    KeyCursor_Update(wk->keyCursor, wk->printStream, wk->window);
    switch (PrintStream_GetState(wk->printStream)) {
    case PRINT_STREAM_RUNNING:
        wk->continued = FALSE;
        break;
    case PRINT_STREAM_PAUSED:
        if (wk->continued == FALSE && (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            PrintStream_Continue(wk->printStream);
            wk->continued = TRUE;
        }
        break;
    case PRINT_STREAM_DONE:
        PrintStream_Delete(wk->printStream);
        wk->continued = FALSE;
        return FALSE;
    }
    return TRUE;
}

// No is chosen at first
static void DeleteSave_OpenYesNumber(DeleteSaveWork *wk) {
    ConfirmDialogSetup setup;

    setup.bg = 0;
    setup.x = 24;
    setup.y = 13;
    setup.palette = 15;
    setup.frameChar = 0;
    wk->dialog = ShopUI_CreateConfirmDialog(&setup, 1, 14, 1, HEAPID_SAVEDATA_DELETE);
}

static void DeleteSave_WipeIn(void) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_SAVEDATA_DELETE);
}

static void DeleteSave_WipeOut(void) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_SAVEDATA_DELETE);
}
