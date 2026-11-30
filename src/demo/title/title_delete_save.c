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
    MessageData *messageData;
    u8 langId;
    StringBuf *stringBuffer;
    PrintStream *printStream;
    TCBExManager *tcbManager;
    BmpWindow *window;
    BmpMenu *dialog;
    KeyCursor *keyCursor;
    // Whether the message was already told to go on past its pause
    BOOL continued;
} DeleteSaveWork;

static BOOL DeleteSave_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DeleteSave_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL DeleteSave_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void DeleteSave_Start(DeleteSaveWork *work, u32 *state);
static void DeleteSave_WaitWipeIn(DeleteSaveWork *work, u32 *state);
static void DeleteSave_PrintQuestion(DeleteSaveWork *work, u32 *state);
static void DeleteSave_Ask(DeleteSaveWork *work, u32 *state);
static void DeleteSave_PrintWarning(DeleteSaveWork *work, u32 *state);
static void DeleteSave_AskAgain(DeleteSaveWork *work, u32 *state);
static void DeleteSave_Delete(DeleteSaveWork *work, u32 *state);
static void DeleteSave_WaitWipeOut(DeleteSaveWork *work, u32 *state);
static void DeleteSave_InitVRAM(void);
static void DeleteSave_InitBG(void);
static void DeleteSave_FreeBG(void);
static void DeleteSave_InitMessage(DeleteSaveWork *work);
static void DeleteSave_FreeMessage(DeleteSaveWork *work);
static void DeleteSave_InitWindow(DeleteSaveWork *work);
static void DeleteSave_FreeWindow(DeleteSaveWork *work);
static void DeleteSave_AddVBlankTask(DeleteSaveWork *work);
static void DeleteSave_RemoveVBlankTask(DeleteSaveWork *work);
static void DeleteSave_Print(DeleteSaveWork *work, u32 messageId);
static BOOL DeleteSave_UpdatePrint(DeleteSaveWork *work);
static void DeleteSave_OpenYesNumber(DeleteSaveWork *work);
static void DeleteSave_WipeIn(void);
static void DeleteSave_WipeOut(void);

const GameProcFunctions DELETE_SAVE_PROC_FUNCTIONS = { DeleteSave_Init, DeleteSave_Main, DeleteSave_Exit };

// Stepped at VBlank while the save is deleted, as the VBlank tasks do not run then
static WaitIcon *sWaitIcon;

static BOOL DeleteSave_Init(GameProc *proc, u32 *state, void *param, void *data) {
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_SAVE_DATA_DELETE, 0x30000);
    MI_CpuFill8(GFL_ProcInitSubsystem(proc, sizeof(DeleteSaveWork), HEAPID_SAVE_DATA_DELETE), 0,
                sizeof(DeleteSaveWork));
    return TRUE;
}

static BOOL DeleteSave_Main(GameProc *proc, u32 *state, void *param, void *data) {
    switch (*state) {
    case STATE_INIT:
        DeleteSave_Start(data, state);
        break;
    case STATE_WAIT_WIPE_IN:
        DeleteSave_WaitWipeIn(data, state);
        break;
    case STATE_PRINT_QUESTION:
        DeleteSave_PrintQuestion(data, state);
        break;
    case STATE_ASK:
        DeleteSave_Ask(data, state);
        break;
    case STATE_PRINT_WARNING:
        DeleteSave_PrintWarning(data, state);
        break;
    case STATE_ASK_AGAIN:
        DeleteSave_AskAgain(data, state);
        break;
    case STATE_DELETE:
        DeleteSave_Delete(data, state);
        break;
    case STATE_WAIT_WIPE_OUT:
        DeleteSave_WaitWipeOut(data, state);
        break;
    case STATE_END:
        return TRUE;
    }
    return FALSE;
}

// Goes back to the title screen
static BOOL DeleteSave_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_SAVE_DATA_DELETE);
    GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &TITLE_PROC_FUNCTIONS, NULL);
    return TRUE;
}

static void DeleteSave_Start(DeleteSaveWork *work, u32 *state) {
    DeleteSave_InitVRAM();
    DeleteSave_InitBG();
    DeleteSave_InitMessage(work);
    DeleteSave_InitWindow(work);
    DeleteSave_AddVBlankTask(work);
    DeleteSave_WipeIn();
    *state = STATE_WAIT_WIPE_IN;
}

static void DeleteSave_WaitWipeIn(DeleteSaveWork *work, u32 *state) {
    if (GFL_WipeIsFinished() == TRUE) {
        DeleteSave_Print(work, MESSAGE_DELETE_ALL);
        *state = STATE_PRINT_QUESTION;
    }
}

static void DeleteSave_PrintQuestion(DeleteSaveWork *work, u32 *state) {
    if (DeleteSave_UpdatePrint(work) == FALSE) {
        DeleteSave_OpenYesNumber(work);
        *state = STATE_ASK;
    }
}

static void DeleteSave_Ask(DeleteSaveWork *work, u32 *state) {
    switch (ConfirmDialog_Update(work->dialog)) {
    case CONFIRM_DIALOG_RESULT_YES:
        DeleteSave_Print(work, MESSAGE_NO_WAY_TO_RECOVER);
        *state = STATE_PRINT_WARNING;
        break;
    case BMP_MENU_CANCEL:
        DeleteSave_WipeOut();
        *state = STATE_WAIT_WIPE_OUT;
        break;
    }
}

static void DeleteSave_PrintWarning(DeleteSaveWork *work, u32 *state) {
    if (DeleteSave_UpdatePrint(work) == FALSE) {
        DeleteSave_OpenYesNumber(work);
        *state = STATE_ASK_AGAIN;
    }
}

static void DeleteSave_AskAgain(DeleteSaveWork *work, u32 *state) {
    switch (ConfirmDialog_Update(work->dialog)) {
    case CONFIRM_DIALOG_RESULT_YES:
        DeleteSave_Print(work, MESSAGE_DELETING);
        *state = STATE_DELETE;
        break;
    case BMP_MENU_CANCEL:
        DeleteSave_WipeOut();
        *state = STATE_WAIT_WIPE_OUT;
        break;
    }
}

static void DeleteSave_VBlank(void *data) {
    WaitIcon_Main(sWaitIcon);
}

// Once the last message is shown, clears the save and restarts the game
static void DeleteSave_Delete(DeleteSaveWork *work, u32 *state) {
    SaveControl *save;
    u32 i;

    if (DeleteSave_UpdatePrint(work) == FALSE) {
        sWaitIcon = WaitIcon_Create(NULL, work->window, 15, 16, HEAPID_SAVE_DATA_DELETE);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->window));
        GFL_VBlankSetCallback(DeleteSave_VBlank, NULL);
        save = SaveControl_GetInstance();
        GFL_OvlLoad(OVERLAY_ID(331));
        SaveOutside_Erase(HEAPID_SAVE_DATA_DELETE);
        GFL_OvlUnload(OVERLAY_ID(331));
        DreamRadar_EraseSaveData(HEAPID_SAVE_DATA_DELETE);
        SaveControl_Erase(save);
        for (i = 0; i < SAVE_BLOCK_COUNT; i++) {
            if (SaveControl_OpenExtraBlock(save, i, HEAPID_SAVE_DATA_DELETE) == TRUE) {
                SaveControl_ClearExtraBlock(save, i, HEAPID_SAVE_DATA_DELETE);
            }
            freeIntermediateSaveExtraBlksAfterLoad(save, i);
        }
        GFL_VBlankResetCallback();
        OS_ResetSystem(0);
    }
}

static void DeleteSave_WaitWipeOut(DeleteSaveWork *work, u32 *state) {
    if (GFL_WipeIsFinished() == TRUE) {
        DeleteSave_RemoveVBlankTask(work);
        DeleteSave_FreeWindow(work);
        DeleteSave_FreeMessage(work);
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
    GFL_BGSystemCreate(HEAPID_SAVE_DATA_DELETE);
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
static void DeleteSave_InitMessage(DeleteSaveWork *work) {
    work->langId = GFL_MessageDataGetDefaultLangID();
    GFL_MessageDataSetDefaultLangID(0);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_DELETE_SAVE, HEAPID_SAVE_DATA_DELETE);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, HEAPID_SAVE_DATA_DELETE);
    work->stringBuffer = GFL_StringBufCreate(1024, HEAPID_SAVE_DATA_DELETE);
    work->tcbManager = GFL_TCBExManagerCreate(HEAPID_SAVE_DATA_DELETE, HEAPID_SAVE_DATA_DELETE, 1, 4);
    work->keyCursor = KeyCursor_Create(15, TRUE, FALSE, HEAPID_SAVE_DATA_DELETE);
}

static void DeleteSave_FreeMessage(DeleteSaveWork *work) {
    KeyCursor_Free(work->keyCursor);
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_StringBufFree(work->stringBuffer);
    GFL_FontFree(work->font);
    GFL_MessageDataFree(work->messageData);
    GFL_MessageDataSetDefaultLangID(work->langId);
}

static void DeleteSave_InitWindow(DeleteSaveWork *work) {
    BmpWindow_InitAllocator(HEAPID_SAVE_DATA_DELETE);
    work->window = BmpWindow_CreateDynamic(0, 1, 19, 30, 4, 15, 1);
    LoadSystemMessageBox(0, 1, 14, 0, HEAPID_SAVE_DATA_DELETE);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 15 * 0x20, 0x20, HEAPID_SAVE_DATA_DELETE);
}

static void DeleteSave_FreeWindow(DeleteSaveWork *work) {
    BmpWindow_Free(work->window);
    BmpWindow_FreeAllocator();
}

static void DeleteSave_VBlankTask(TCB *tcb, void *data) {
    GFL_BGSystemUpdate();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

static void DeleteSave_AddVBlankTask(DeleteSaveWork *work) {
    work->vblankTask = GFL_VBlankTCBAdd(DeleteSave_VBlankTask, work, 0);
}

static void DeleteSave_RemoveVBlankTask(DeleteSaveWork *work) {
    GFL_TCBRemove(work->vblankTask);
}

static void DeleteSave_Print(DeleteSaveWork *work, u32 messageId) {
    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->stringBuffer);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), 15);
    BmpWindow_DrawFrame(work->window, WINDOW_FRAME_TRANSFER_NONE, 1, 14);
    work->printStream = PrintStream_Create(work->window, 0, 0, work->stringBuffer, work->font, TextSpeed_GetWait(0),
                                           work->tcbManager, 10, HEAPID_SAVE_DATA_DELETE, 15);
    work->continued = FALSE;
    BmpWindow_Transfer(work->window);
}

// Returns FALSE once the message has ended
static BOOL DeleteSave_UpdatePrint(DeleteSaveWork *work) {
    GFL_TCBExManagerUpdate(work->tcbManager);
    KeyCursor_Update(work->keyCursor, work->printStream, work->window);
    switch (PrintStream_GetState(work->printStream)) {
    case PRINT_STREAM_RUNNING:
        work->continued = FALSE;
        break;
    case PRINT_STREAM_PAUSED:
        if (work->continued == FALSE && (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            PrintStream_Continue(work->printStream);
            work->continued = TRUE;
        }
        break;
    case PRINT_STREAM_DONE:
        PrintStream_Delete(work->printStream);
        work->continued = FALSE;
        return FALSE;
    }
    return TRUE;
}

// No is chosen at first
static void DeleteSave_OpenYesNumber(DeleteSaveWork *work) {
    ConfirmDialogSetup setup;

    setup.bg = 0;
    setup.x = 24;
    setup.y = 13;
    setup.palette = 15;
    setup.frameChar = 0;
    work->dialog = ShopUI_CreateConfirmDialog(&setup, 1, 14, 1, HEAPID_SAVE_DATA_DELETE);
}

static void DeleteSave_WipeIn(void) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_SAVE_DATA_DELETE);
}

static void DeleteSave_WipeOut(void) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1,
                HEAPID_SAVE_DATA_DELETE);
}
