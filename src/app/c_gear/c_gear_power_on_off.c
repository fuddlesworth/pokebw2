// The ROM names this file c_gear_power_onoff.c.
#include "types.h"
#include "app/c_gear/c_gear_power_on_off.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "field/menu/menu_subscreen.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "text/system/c_gear_power_warning.h"

// The touch screen that asks whether to turn the C-Gear on or off, named after the ROM's "c_gear_power_onoff.c". The
// mode picks the sequence: with the C-Gear off it offers to turn it on, with it on it offers to turn it off, and with
// wireless communication disabled in the system settings it only says so. Once the sequence ends, the field returns
// to subscreen 14. The names are ours

// The sequences, by the mode
enum {
    MODE_POWER_ON,
    MODE_POWER_OFF,
    MODE_NO_WIRELESS,
};

// The steps of the sequence that turns the C-Gear on
enum {
    SEQUENCE_ON_ASK,
    SEQUENCE_ON_WAIT_WIPE,
    SEQUENCE_ON_WAIT_ANSWER,
    SEQUENCE_ON_SHOW_NOTICE,
    SEQUENCE_ON_WAIT_KEY,
    SEQUENCE_ON_CHECK_BATTERY,
    SEQUENCE_ON_WAIT_COMM_EXIT,
};

// The steps of the sequence that turns it off
enum {
    SEQUENCE_OFF_ASK,
    SEQUENCE_OFF_WAIT_WIPE,
    SEQUENCE_OFF_WAIT_ANSWER,
    SEQUENCE_OFF_WAIT_COMM_EXIT,
    SEQUENCE_OFF_END,
};

// The steps of the sequence that says wireless communication is disabled
enum {
    SEQUENCE_NO_WIRELESS_SHOW,
    SEQUENCE_NO_WIRELESS_WAIT_WIPE,
    SEQUENCE_NO_WIRELESS_WAIT_TOUCH,
    SEQUENCE_NO_WIRELESS_END,
};

// The yes/no menu's items
#define YESNO_YES 0

// The color the windows are cleared to
#define WINDOW_BG_COLOR 15

struct CGearPowerOnOff {
    u16 heapId;
    GameSystem *gsys;
    GameCommSystem *comm;
    FieldSubscreen *subscreen;
    // The characters of BG 6 that the background takes, as GFL_BGSystemLoadArcNCGRDynamic returns them
    u32 bgChars;
    // The window frame's characters
    u32 frameChars;
    // The question, at the top
    BmpWindow *messageWindow;
    // The explanation below it
    BmpWindow *explanationWindow;
    TCBExManager *tcbExManager;
    // Never set, but freed with its string if it were
    PrintStream *printStream;
    StringBuf *printString;
    u32 unk_2c;
    KeyCursor *keyCursor;
    Font *font;
    MessageData *messageData;
    PrintQueue *printQueue;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *yesNoMenu;
    u16 mode;
    u16 seq;
    // Whether the C-Gear is being turned off, once the answer is in
    u16 powerOff;
    u16 finished;
};

typedef BOOL (*CGearPowerOnOffSequenceFunction)(CGearPowerOnOff *work);

static void CGearPowerOnOff_Init(CGearPowerOnOff *work, HeapID heapId);
static void CGearPowerOnOff_Exit(CGearPowerOnOff *work);
static void CGearPowerOnOff_InitBG(CGearPowerOnOff *work, HeapID heapId);
static void CGearPowerOnOff_ExitBG(CGearPowerOnOff *work);
static void CGearPowerOnOff_CreateMenuResource(CGearPowerOnOff *work, HeapID heapId);
static void CGearPowerOnOff_FreeMenuResource(CGearPowerOnOff *work);
static void CGearPowerOnOff_CreateWindows(CGearPowerOnOff *work, HeapID heapId);
static void CGearPowerOnOff_FreeWindows(CGearPowerOnOff *work);
static void CGearPowerOnOff_PrintMessage(CGearPowerOnOff *work, BmpWindow *window, u32 messageId);
static void CGearPowerOnOff_PrintMessageResized(CGearPowerOnOff *work, BmpWindow *window, u32 messageId, u32 height);
static void CGearPowerOnOff_CreateYesNumber(CGearPowerOnOff *work, HeapID heapId);
static void CGearPowerOnOff_FreeYesNumber(CGearPowerOnOff *work);
static void CGearPowerOnOff_UpdateYesNumber(CGearPowerOnOff *work);
static u8 CGearPowerOnOff_GetYesNoPosition(CGearPowerOnOff *work);
static BOOL CGearPowerOnOff_IsYesNoFinished(CGearPowerOnOff *work);
static BOOL CGearPowerOnOff_SequencePowerOn(CGearPowerOnOff *work);
static BOOL CGearPowerOnOff_SequencePowerOff(CGearPowerOnOff *work);
static BOOL CGearPowerOnOff_SequenceNoWireless(CGearPowerOnOff *work);

// The palette, by the player's gender
static const u32 sPaletteFileIds[2] = { 0, 1 };

static const BGSetup sBG5Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7000),
    GX_BG_CHARBASE(0x00000),
    0x6800,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sBG6Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7800),
    GX_BG_CHARBASE(0x00000),
    0x6800,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sBG4Setup = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6800),
    GX_BG_CHARBASE(0x00000),
    0x6800,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static CGearPowerOnOffSequenceFunction sSequenceFuncs[] = {
    [MODE_POWER_ON] = CGearPowerOnOff_SequencePowerOn,
    [MODE_POWER_OFF] = CGearPowerOnOff_SequencePowerOff,
    [MODE_NO_WIRELESS] = CGearPowerOnOff_SequenceNoWireless,
};

// The strings are loaded when the menu is created
static AppTaskMenuItem sYesNoItems[2] = {
    { NULL, 0x39e3, 0 },
    { NULL, 0x39e3, 0 },
};

// The heap is set when the menu is created
static AppTaskMenuInit sYesNoInit = {
    0, 2, sYesNoItems, APP_TASKMENU_POSITION_TOP_LEFT, 21, 6, 0, 0,
};

CGearPowerOnOff *CGearPowerOnOff_Create(FieldSubscreen *subscreen, GameSystem *gsys, HeapID heapId) {
    CGearPowerOnOff *work = GFL_HeapAllocate(heapId, sizeof(CGearPowerOnOff), TRUE, "c_gear_power_onoff.c", 301);

    work->gsys = gsys;
    work->comm = GSYS_GetGameCommSystem(gsys);
    work->subscreen = subscreen;
    work->heapId = heapId;
    CGearPowerOnOff_Init(work, heapId);

    if (!isWirelessEnabled()) {
        work->mode = MODE_NO_WIRELESS;
    } else if (GSYS_IsCGearOn(gsys) == TRUE) {
        work->mode = MODE_POWER_OFF;
    } else {
        work->mode = MODE_POWER_ON;
    }
    CGearPowerOnOff_Update(work, TRUE);
    return work;
}

void CGearPowerOnOff_Free(CGearPowerOnOff *work) {
    CGearPowerOnOff_Exit(work);
    GFL_HeapFree(work);
}

void CGearPowerOnOff_Update(CGearPowerOnOff *work, BOOL active) {
    if (!work->finished && sSequenceFuncs[work->mode](work)) {
        FieldSubscreen_SaveReturnSubscreen(work->subscreen, CGEAR_POWER_ONOFF_DONE);
        work->finished = TRUE;
    }
    PrintQueue_Main(work->printQueue);
}

static void CGearPowerOnOff_Init(CGearPowerOnOff *work, HeapID heapId) {
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    GFL_TextRndResetColorIndexLUT();
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_C_GEAR_POWER_WARNING, heapId);
    work->printQueue = PrintQueue_CreateDefault(heapId);
    CGearPowerOnOff_InitBG(work, heapId);
    CGearPowerOnOff_CreateMenuResource(work, heapId);
    CGearPowerOnOff_CreateWindows(work, heapId);
    GFL_NetSetIconScreen(FALSE, heapId);
    FieldSubscreen_LoadBackdrop(work->subscreen, heapId);
}

static void CGearPowerOnOff_Exit(CGearPowerOnOff *work) {
    FieldSubscreen_ResumeField(work->subscreen, work->heapId);
    CGearPowerOnOff_FreeWindows(work);
    CGearPowerOnOff_FreeMenuResource(work);
    CGearPowerOnOff_ExitBG(work);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
}

static void CGearPowerOnOff_InitBG(CGearPowerOnOff *work, HeapID heapId) {
    int bg;
    ArcTool *arc;
    u32 gender;

    for (bg = 4; bg <= 7; bg++) {
        GFL_BGSystemSetBGEnabled(bg, FALSE);
    }

    GFL_BGSystemCreateBG(6, &sBG6Setup, BGMODE_TEXT);
    GFL_BGSystemClearScript(6);
    GFL_BGSystemLoadScript(6);
    GFL_BGSystemSetBGEnabled(6, TRUE);

    GFL_BGSystemCreateBG(5, &sBG5Setup, BGMODE_TEXT);
    GFL_BGSystemClearScript(5);
    GFL_BGSystemLoadScript(5);
    GFL_BGSystemSetBGEnabled(5, TRUE);

    GFL_BGSystemCreateBG(4, &sBG4Setup, BGMODE_TEXT);
    GFL_BGSystemClearScript(4);
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemSetBGEnabled(4, TRUE);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_C_GEAR, heapId);
    // The gender is masked to one bit
    gender = getTrainerGender(GetGameDataPlayerInfo(GSYS_GetGameData(work->gsys))) & 1;
    GFL_G2DIOLoadArcNCLRDefault(arc, sPaletteFileIds[gender], PALTYPE_SUB_BG, 0, 0x20, heapId);
    work->bgChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 2, 6, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 3, 6, 0, (u16)work->bgChars, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
}

static void CGearPowerOnOff_ExitBG(CGearPowerOnOff *work) {
    GFL_BGSystemFreeCharMemory(6, (u16)work->bgChars, (u16)(work->bgChars >> 16));
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemSetBGEnabled(6, FALSE);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemSetBGEnabled(4, FALSE);
}

static void CGearPowerOnOff_CreateMenuResource(CGearPowerOnOff *work, HeapID heapId) {
    work->menuResource = AppTaskMenuResource_Create(4, 3, work->font, work->printQueue, heapId);
}

static void CGearPowerOnOff_FreeMenuResource(CGearPowerOnOff *work) {
    AppTaskMenuResource_Free(work->menuResource);
}

static void CGearPowerOnOff_CreateWindows(CGearPowerOnOff *work, HeapID heapId) {
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x20, 0x20, heapId);
    work->frameChars = LoadCursorImageEndOfHeap(5, 2, 0, heapId);
    work->messageWindow = BmpWindow_CreateDynamic(5, 1, 1, 30, 6, 1, TRUE);
    work->explanationWindow = BmpWindow_CreateDynamic(5, 1, 13, 30, 10, 1, TRUE);

    BmpWindow_SetHeight2(work->messageWindow, 4);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->messageWindow), WINDOW_BG_COLOR);
    BmpWindow_FlushChar(work->messageWindow);
    BmpWindow_FlushMap(work->messageWindow);

    GFL_BitmapFill(BmpWindow_GetBitmap(work->explanationWindow), WINDOW_BG_COLOR);
    BmpWindow_FlushChar(work->explanationWindow);
    BmpWindow_FlushMap(work->explanationWindow);

    work->tcbExManager = GFL_TCBExManagerCreate(heapId, heapId, 1, 4);
    work->keyCursor = KeyCursor_Create(WINDOW_BG_COLOR, TRUE, TRUE, heapId);
}

static void CGearPowerOnOff_FreeWindows(CGearPowerOnOff *work) {
    if (work->printStream != NULL) {
        PrintStream_Delete(work->printStream);
        work->printStream = NULL;
        GFL_StringBufFree(work->printString);
        work->printString = NULL;
    }
    KeyCursor_Free(work->keyCursor);
    GFL_TCBExManagerFree(work->tcbExManager);
    BmpWindow_Free(work->explanationWindow);
    BmpWindow_Free(work->messageWindow);
    FreeCursorImageEndOfHeap(5, work->frameChars);
}

static void CGearPowerOnOff_PrintMessage(CGearPowerOnOff *work, BmpWindow *window, u32 messageId) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, str, work->font);
    BmpWindow_DrawFrameEndOfHeap(window, FALSE, work->frameChars, 2);
    BmpWindow_FlushChar(window);
    GFL_StringBufFree(str);
}

// Prints the message in the window at a new height, clearing its old frame first
static void CGearPowerOnOff_PrintMessageResized(CGearPowerOnOff *work, BmpWindow *window, u32 messageId, u32 height) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    BmpWindow_SetHeight2(window, height);
    GFL_BitmapFill(BmpWindow_GetBitmap(window), WINDOW_BG_COLOR);
    BmpWindow_ClearFrame(window, 2);
    BmpWindow_FlushMap(window);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, str, work->font);
    BmpWindow_DrawFrameEndOfHeap(window, FALSE, work->frameChars, 2);
    BmpWindow_FlushChar(window);
    GFL_StringBufFree(str);
}

static void CGearPowerOnOff_CreateYesNumber(CGearPowerOnOff *work, HeapID heapId) {
    sYesNoInit.heapId = heapId;
    sYesNoItems[0].str = GFL_MessageDataLoadStringBufferNew(work->messageData, CGearPowerWarning_Text_Yes);
    sYesNoItems[1].str = GFL_MessageDataLoadStringBufferNew(work->messageData, CGearPowerWarning_Text_No);
    work->yesNoMenu = AppTaskMenu_CreateFastFlash(&sYesNoInit, work->menuResource);
    AppTaskMenu_SetLocked(work->yesNoMenu, TRUE);
    GFL_StringBufFree(sYesNoItems[0].str);
    GFL_StringBufFree(sYesNoItems[1].str);
}

static void CGearPowerOnOff_FreeYesNumber(CGearPowerOnOff *work) {
    if (work->yesNoMenu != NULL) {
        AppTaskMenu_Free(work->yesNoMenu);
        work->yesNoMenu = NULL;
    }
}

static void CGearPowerOnOff_UpdateYesNumber(CGearPowerOnOff *work) {
    if (work->yesNoMenu != NULL) {
        AppTaskMenu_Update(work->yesNoMenu);
    }
}

static u8 CGearPowerOnOff_GetYesNoPosition(CGearPowerOnOff *work) {
    return AppTaskMenu_GetCursorPosition(work->yesNoMenu);
}

static BOOL CGearPowerOnOff_IsYesNoFinished(CGearPowerOnOff *work) {
    return AppTaskMenu_IsFlashFinished(work->yesNoMenu);
}

static BOOL CGearPowerOnOff_SequencePowerOn(CGearPowerOnOff *work) {
    switch (work->seq) {
    case SEQUENCE_ON_ASK:
        CGearPowerOnOff_PrintMessage(work, work->messageWindow, CGearPowerWarning_Text_TurnCGearEstablish);
        CGearPowerOnOff_PrintMessage(work, work->explanationWindow, CGearPowerWarning_Text_WarningPleaseTurnC);
        CGearPowerOnOff_CreateYesNumber(work, work->heapId);
        GameData_SetCGearPowerRequest(GSYS_GetGameData(work->gsys), 0);
        work->seq++;
        break;
    case SEQUENCE_ON_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            work->seq++;
        }
        break;
    case SEQUENCE_ON_WAIT_ANSWER:
        if (CGearPowerOnOff_IsYesNoFinished(work)) {
            if (CGearPowerOnOff_GetYesNoPosition(work) == YESNO_YES) {
                GSYS_SetCGearOn(work->gsys, 1);
                GSYS_TryBootGameComm(work->gsys);
                work->seq = SEQUENCE_ON_SHOW_NOTICE;
            } else {
                work->seq = SEQUENCE_ON_CHECK_BATTERY;
            }
            CGearPowerOnOff_FreeYesNumber(work);
        }
        break;
    case SEQUENCE_ON_SHOW_NOTICE:
        CGearPowerOnOff_PrintMessageResized(work, work->messageWindow,
                                            CGearPowerWarning_Text_WhenCommunicationsClosingSystem, 6);
        KeyCursor_Draw(work->keyCursor, BmpWindow_GetBitmap(work->messageWindow), WINDOW_BG_COLOR);
        work->seq++;
        break;
    case SEQUENCE_ON_WAIT_KEY:
        if (KeyCursor_UpdateWait(work->keyCursor, work->messageWindow) || GSYS_IsLowBatteryCGearOff(work->gsys)) {
            KeyCursor_Erase(work->keyCursor, BmpWindow_GetBitmap(work->messageWindow), WINDOW_BG_COLOR);
            work->seq++;
        }
        break;
    case SEQUENCE_ON_CHECK_BATTERY:
        if (GSYS_IsLowBatteryCGearOff(work->gsys)) {
            if (GameCommSystem_BootCheck(work->comm)) {
                GameCommSystem_ExitRequest(work->comm);
            }
            work->seq = SEQUENCE_ON_WAIT_COMM_EXIT;
        } else {
            return TRUE;
        }
        break;
    case SEQUENCE_ON_WAIT_COMM_EXIT:
        if (!GameCommSystem_BootCheck(work->comm)) {
            return TRUE;
        }
        break;
    }
    CGearPowerOnOff_UpdateYesNumber(work);
    return FALSE;
}

static BOOL CGearPowerOnOff_SequencePowerOff(CGearPowerOnOff *work) {
    switch (work->seq) {
    case SEQUENCE_OFF_ASK:
        CGearPowerOnOff_PrintMessage(work, work->messageWindow, CGearPowerWarning_Text_WillTurnCGear);
        CGearPowerOnOff_PrintMessage(work, work->explanationWindow, CGearPowerWarning_Text_WarningPleaseTurnC);
        CGearPowerOnOff_CreateYesNumber(work, work->heapId);
        GameData_SetCGearPowerRequest(GSYS_GetGameData(work->gsys), 0);
        work->seq++;
        break;
    case SEQUENCE_OFF_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            work->seq++;
        }
        break;
    case SEQUENCE_OFF_WAIT_ANSWER:
        if (CGearPowerOnOff_IsYesNoFinished(work) || GSYS_IsLowBatteryCGearOff(work->gsys) == TRUE) {
            if (CGearPowerOnOff_GetYesNoPosition(work) == YESNO_YES || GSYS_IsLowBatteryCGearOff(work->gsys) == TRUE) {
                if (GameCommSystem_BootCheck(work->comm)) {
                    GameCommSystem_ExitRequest(work->comm);
                }
                work->powerOff = TRUE;
            } else {
                work->powerOff = FALSE;
            }
            work->seq = SEQUENCE_OFF_WAIT_COMM_EXIT;
            CGearPowerOnOff_FreeYesNumber(work);
        }
        break;
    case SEQUENCE_OFF_WAIT_COMM_EXIT:
        if (work->powerOff) {
            if (GameCommSystem_BootCheck(work->comm)) {
                break;
            }
            GSYS_SetCGearOn(work->gsys, 0);
        }
        work->seq++;
        break;
    case SEQUENCE_OFF_END:
        return TRUE;
    }
    CGearPowerOnOff_UpdateYesNumber(work);
    return FALSE;
}

static BOOL CGearPowerOnOff_SequenceNoWireless(CGearPowerOnOff *work) {
    switch (work->seq) {
    case SEQUENCE_NO_WIRELESS_SHOW:
        BmpWindow_ClearScreen(work->messageWindow);
        BmpWindow_ClearScreen(work->explanationWindow);
        BmpWindow_SetPositionY(work->explanationWindow, 6);
        BmpWindow_FlushChar(work->explanationWindow);
        BmpWindow_FlushMap(work->explanationWindow);
        CGearPowerOnOff_PrintMessage(work, work->explanationWindow, CGearPowerWarning_Text_CGearCannotTurned);
        GameData_SetCGearPowerRequest(GSYS_GetGameData(work->gsys), 0);
        work->seq++;
        break;
    case SEQUENCE_NO_WIRELESS_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            work->seq++;
        }
        break;
    case SEQUENCE_NO_WIRELESS_WAIT_TOUCH:
        if (GFL_HIDIsTouchPressed()) {
            work->seq++;
        }
        break;
    case SEQUENCE_NO_WIRELESS_END:
        return TRUE;
    }
    return FALSE;
}
