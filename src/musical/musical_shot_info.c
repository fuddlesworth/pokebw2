// The ROM names this file mus_shot_info.c.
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
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_event.h"
#include "musical/musical_shot_info.h"
#include "nitro/gx.h"
#include "system/save_data/save_data_musical.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_wipe.h"
#include "text/system/musical_photo.h"

// Overlay 209's mus_shot_info.c: the touch screen under a musical's photo. Right after a musical it asks whether to
// keep the photo, replacing the one in the save; otherwise it waits for the return button

enum {
    MUSICAL_SHOT_INFO_STATE_START,
    MUSICAL_SHOT_INFO_STATE_WAIT_WIPE,
    MUSICAL_SHOT_INFO_STATE_WAIT_MESSAGE,
    MUSICAL_SHOT_INFO_STATE_MENU,
    // Waiting for the other players before leaving
    MUSICAL_SHOT_INFO_STATE_SYNC,
    MUSICAL_SHOT_INFO_STATE_WAIT_RETURN,
    MUSICAL_SHOT_INFO_STATE_RETURN,
    MUSICAL_SHOT_INFO_STATE_END,
};

// The message of the musical's system messages that the communication waits with
#define MUSICAL_SHOT_INFO_SYNC_ID 71

struct MusicalShotInfo {
    HeapID heapId;
    u32 state;
    // Frames until the background scrolls again
    u8 scrollTimer;
    // Whether it asks to keep the photo, rather than showing the return button
    BOOL askSave;
    MusicalShot *shot;
    MusicalSave *save;
    TCBExManager *tcbManager;
    BmpWindow *messageWindow;
    Font *font;
    PrintStream *stream;
    MessageData *messageData;
    StringBuf *messageString;
    // Whether a message is in the print queue, to show the wait icon once it is printed
    BOOL printing;
    WaitIcon *waitIcon;
    PrintQueue *printQueue;
    AppTaskMenu *menu;
    AppTaskMenuResource *menuResource;
    // Overlay 211's communication work, or NULL
    MusicalCommFunctionWork *comm;
    CellActorUnit *cellActorUnit;
    u32 returnPalette;
    u32 returnChars;
    u32 returnCellAnims;
    CellActor *returnButton;
};

static void MusicalShotInfo_InitGraphics(MusicalShotInfo *info);
static void MusicalShotInfo_InitBG(const BGSetup *setup, u8 bg, u8 mode);
static void MusicalShotInfo_InitMessage(MusicalShotInfo *info);
static void MusicalShotInfo_ExitMessage(MusicalShotInfo *info);
static void MusicalShotInfo_PrintMessage(MusicalShotInfo *info, u32 messageId);
static void MusicalShotInfo_PrintMessageNow(MusicalShotInfo *info, u32 messageId);
static void MusicalShotInfo_CreateMenu(MusicalShotInfo *info);

static const TouchRect MUSICAL_SHOT_INFO_RETURN_RECT[] = {
    { 168, 192, 232, 255 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const BGSetup MUSICAL_SHOT_INFO_BG4_SETUP = {
    0,
    0,
    0x1000,
    0,
    BGRES_512x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6000),
    GX_BG_CHARBASE(0x04000),
    0x2000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup MUSICAL_SHOT_INFO_BG6_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7000),
    GX_BG_CHARBASE(0x00000),
    0x4000,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup MUSICAL_SHOT_INFO_BG7_SETUP = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7800),
    GX_BG_CHARBASE(0x00000),
    0,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

MusicalShotInfo *MusicalShotInfo_Create(MusicalShot *shot, MusicalSave *save, BOOL askSave,
                                        MusicalCommFunctionWork *comm, HeapID heapId) {
    MusicalShotInfo *info = GFL_HeapAllocate(heapId, sizeof(MusicalShotInfo), TRUE, "mus_shot_info.c", 141);

    info->heapId = heapId;
    info->askSave = askSave;
    info->shot = shot;
    info->save = save;
    info->comm = comm;
    info->messageString = NULL;
    info->scrollTimer = 0;
    if (askSave == TRUE) {
        info->state = MUSICAL_SHOT_INFO_STATE_START;
    } else {
        info->state = MUSICAL_SHOT_INFO_STATE_WAIT_WIPE;
    }
    MusicalShotInfo_InitGraphics(info);
    MusicalShotInfo_InitMessage(info);
    info->menuResource = AppTaskMenuResource_Create(4, 12, info->font, info->printQueue, info->heapId);
    GFL_NetSetIconScreen(FALSE, heapId);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    return info;
}

void MusicalShotInfo_Delete(MusicalShotInfo *info) {
    AppTaskMenuResource_Free(info->menuResource);
    if (info->askSave == FALSE) {
        CellActorSystem_FreePltt(info->returnPalette);
        CellActorSystem_FreeChars(info->returnChars);
        CellActorSystem_FreeCellAnims(info->returnCellAnims);
        CellActor_Delete(info->returnButton);
    }
    CellActorUnit_Delete(info->cellActorUnit);
    MusicalShotInfo_ExitMessage(info);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(7);
    GFL_HeapFree(info);
}

void MusicalShotInfo_Main(MusicalShotInfo *info) {
    u8 pos;

    switch (info->state) {
    case MUSICAL_SHOT_INFO_STATE_START:
        info->state = MUSICAL_SHOT_INFO_STATE_WAIT_WIPE;
        GFL_SoundSEPlay(SEQ_SE_MSCL_14);
        // fallthrough
    case MUSICAL_SHOT_INFO_STATE_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            if (info->askSave == TRUE) {
                MusicalShotInfo_PrintMessage(info, 3);
                info->state = MUSICAL_SHOT_INFO_STATE_WAIT_MESSAGE;
            } else {
                info->state = MUSICAL_SHOT_INFO_STATE_WAIT_RETURN;
            }
        }
        break;
    case MUSICAL_SHOT_INFO_STATE_WAIT_MESSAGE:
        if (info->stream == NULL) {
            MusicalShotInfo_CreateMenu(info);
            info->state = MUSICAL_SHOT_INFO_STATE_MENU;
        }
        break;
    case MUSICAL_SHOT_INFO_STATE_MENU:
        AppTaskMenu_Update(info->menu);
        if (AppTaskMenu_IsFlashFinished(info->menu) == TRUE) {
            pos = AppTaskMenu_GetCursorPosition(info->menu);
            AppTaskMenu_Free(info->menu);
            if (pos == 0) {
                MI_CpuCopy8(info->shot, MusicalSave_GetShot(info->save), sizeof(MusicalShot));
            }
            if (info->comm != NULL) {
                info->state = MUSICAL_SHOT_INFO_STATE_SYNC;
                MusicalComm_SendTiming(info->comm, MUSICAL_SHOT_INFO_SYNC_ID);
                MusicalShotInfo_PrintMessageNow(info, 6);
            } else {
                info->state = MUSICAL_SHOT_INFO_STATE_END;
            }
        } else if (GFL_NetErrorCheck()) {
            AppTaskMenu_Free(info->menu);
            info->state = MUSICAL_SHOT_INFO_STATE_END;
        }
        break;
    case MUSICAL_SHOT_INFO_STATE_SYNC:
        if (MusicalComm_IsTimingReached(info->comm, MUSICAL_SHOT_INFO_SYNC_ID) == TRUE) {
            info->state = MUSICAL_SHOT_INFO_STATE_END;
        } else if (GFL_NetErrorCheck()) {
            info->state = MUSICAL_SHOT_INFO_STATE_END;
        }
        break;
    case MUSICAL_SHOT_INFO_STATE_WAIT_RETURN:
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) ||
            GFL_HIDGetTouchPressedRect(MUSICAL_SHOT_INFO_RETURN_RECT) == 0) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            info->state = MUSICAL_SHOT_INFO_STATE_RETURN;
            CellActor_SetSequence(info->returnButton, 9);
            CellActor_SetAutoAnim(info->returnButton, TRUE);
        }
        break;
    case MUSICAL_SHOT_INFO_STATE_RETURN:
        if (CellActor_IsAnimActive(info->returnButton) == FALSE) {
            info->state = MUSICAL_SHOT_INFO_STATE_END;
        }
        break;
    case MUSICAL_SHOT_INFO_STATE_END:
        break;
    }

    if (info->stream != NULL && PrintStream_GetState(info->stream) == PRINT_STREAM_DONE) {
        PrintStream_Delete(info->stream);
        info->stream = NULL;
    }
    PrintQueue_Main(info->printQueue);
    if (info->printing == TRUE && PrintQueue_IsEmpty(info->printQueue) == TRUE) {
        info->printing = FALSE;
        info->waitIcon = WaitIcon_CreateTCBEx(info->tcbManager, info->messageWindow, 15, 16, info->heapId);
        BmpWindow_FlushChar(info->messageWindow);
    }
    GFL_TCBExManagerUpdate(info->tcbManager);
    info->scrollTimer++;
    if (info->scrollTimer > 1) {
        info->scrollTimer = 0;
        GFL_BGSystemMoveBGRequest(7, BG_MOVE_RIGHT, 1);
        GFL_BGSystemMoveBGRequest(7, BG_MOVE_UP, 1);
    }
}

BOOL MusicalShotInfo_IsFinished(MusicalShotInfo *info) {
    if (info->state == MUSICAL_SHOT_INFO_STATE_END) {
        return TRUE;
    }
    return FALSE;
}

static void MusicalShotInfo_InitGraphics(MusicalShotInfo *info) {
    ArcTool *arc;

    MusicalShotInfo_InitBG(&MUSICAL_SHOT_INFO_BG4_SETUP, 4, 0);
    MusicalShotInfo_InitBG(&MUSICAL_SHOT_INFO_BG6_SETUP, 6, 0);
    MusicalShotInfo_InitBG(&MUSICAL_SHOT_INFO_BG7_SETUP, 7, 0);
    info->cellActorUnit = CellActorUnit_Create(8, 0, info->heapId);
    CellActorUnit_UseSystemRenderer(info->cellActorUnit);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);

    arc = GFL_ArcSystemCreateFileHandle(ARCID_MUSICAL_SHOT, info->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 4, 4, 0, 0, info->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 7, 7, 0, 0, FALSE, info->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 12, 7, 0, 0, FALSE, info->heapId);
    GFL_ArcToolFree(arc);

    if (info->askSave == FALSE) {
        CellActorSetup setup;

        arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), info->heapId);
        GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), 4, 0x120, 0x20, info->heapId);
        GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), 6, 0, 0, FALSE, info->heapId);
        loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), 6, 0, 0, FALSE, info->heapId);
        GFL_BGSystemSetScriptPaletteNumber(6, 0, 21, 32, 3, 9);
        GFL_BGSystemLoadScript(6);
        info->returnPalette = CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(),
                                                            CELL_ACTOR_VRAM_SUB, 0, 0, 3, info->heapId);
        info->returnChars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE,
                                                      CELL_ACTOR_VRAM_SUB, info->heapId);
        info->returnCellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(0),
                                                              AppMenuCommon_GetTouchBarAnimFile(0), info->heapId);
        GFL_ArcToolFree(arc);

        setup.x = 232;
        setup.y = 168;
        setup.sequence = 1;
        setup.bgPriority = 0;
        setup.priority = 0;
        info->returnButton = CellActor_Create(info->cellActorUnit, info->returnChars, info->returnPalette,
                                              info->returnCellAnims, &setup, CELL_ACTOR_SURFACE_SUB, info->heapId);
    }
}

static void MusicalShotInfo_InitBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void MusicalShotInfo_InitMessage(MusicalShotInfo *info) {
    info->messageWindow = BmpWindow_CreateDynamic(4, 1, 1, 30, 4, 10, TRUE);
    BmpWindow_FlushChar(info->messageWindow);
    BmpWindow_FlushMap(info->messageWindow);
    GFL_BGSystemLoadScript(4);
    info->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, info->heapId);
    info->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MUSICAL_PHOTO, info->heapId);
    LoadSystemMessageBox(4, 1, 11, 0, info->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x140, 0x20, info->heapId);
    GFL_TextRndResetColorIndexLUT();
    info->tcbManager = GFL_TCBExManagerCreate(info->heapId, info->heapId, 3, 0x100);
    info->stream = NULL;
    info->messageString = NULL;
    info->printing = FALSE;
    info->waitIcon = NULL;
    info->printQueue = PrintQueue_CreateDefault(info->heapId);
}

static void MusicalShotInfo_ExitMessage(MusicalShotInfo *info) {
    PrintQueue_Clear(info->printQueue);
    PrintQueue_Free(info->printQueue);
    if (info->waitIcon != NULL) {
        WaitIcon_Free(info->waitIcon);
        info->waitIcon = NULL;
    }
    if (info->stream != NULL) {
        PrintStream_Delete(info->stream);
    }
    if (info->messageString != NULL) {
        GFL_StringBufFree(info->messageString);
    }
    GFL_MessageDataFree(info->messageData);
    BmpWindow_Free(info->messageWindow);
    GFL_FontFree(info->font);
    GFL_TCBExManagerFree(info->tcbManager);
}

static void MusicalShotInfo_PrintMessage(MusicalShotInfo *info, u32 messageId) {
    if (info->stream != NULL) {
        PrintStream_Delete(info->stream);
        info->stream = NULL;
    }
    if (info->messageString != NULL) {
        GFL_StringBufFree(info->messageString);
        info->messageString = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(info->messageWindow), 15);
    info->messageString = GFL_MessageDataLoadStringBufferNew(info->messageData, messageId);
    info->stream = PrintStream_Create(info->messageWindow, 0, 0, info->messageString, info->font,
                                      TextSpeed_GetCurrentWait(), info->tcbManager, 2, info->heapId, 0);
    BmpWindow_DrawFrame(info->messageWindow, TRUE, 1, 11);
}

static void MusicalShotInfo_PrintMessageNow(MusicalShotInfo *info, u32 messageId) {
    if (info->messageString != NULL) {
        GFL_StringBufFree(info->messageString);
        info->messageString = NULL;
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(info->messageWindow), 15);
    info->messageString = GFL_MessageDataLoadStringBufferNew(info->messageData, messageId);
    PrintQueue_Print(info->printQueue, BmpWindow_GetBitmap(info->messageWindow), 0, 0, info->messageString, info->font);
    info->printing = TRUE;
    BmpWindow_DrawFrame(info->messageWindow, TRUE, 1, 11);
}

static void MusicalShotInfo_CreateMenu(MusicalShotInfo *info) {
    AppTaskMenuItem items[2];
    AppTaskMenuInit init;

    items[0].str = GFL_MessageDataLoadStringBufferNew(info->messageData, MusicalPhoto_Text_Yes);
    items[1].str = GFL_MessageDataLoadStringBufferNew(info->messageData, MusicalPhoto_Text_No);
    items[0].color = PRINT_COLOR(14, 15, 0);
    items[1].color = PRINT_COLOR(14, 15, 0);
    items[0].type = 0;
    items[1].type = 0;
    init.heapId = info->heapId;
    init.itemCount = 2;
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = 24;
    init.y = 6;
    init.width = 8;
    init.height = 3;
    info->menu = AppTaskMenu_Create(&init, info->menuResource);
    GFL_StringBufFree(items[0].str);
    GFL_StringBufFree(items[1].str);
}
