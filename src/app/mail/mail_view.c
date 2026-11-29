// The ROM names this file mailview.c.
#include "types.h"
#include "app/mail/mail_view.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "text/system/mail_view.h"

// The mail screen's graphics (overlay 215's mailview.c): its BGs, palettes, windows, buttons and the mail's text,
// loaded a step at a time by MailView_Load. The names are ours

// The screen of the buttons, with the write phase's frame
#define MAIL_FILE_WRITE_SCREEN 36

// The BGs of the screen: the mail's, the sentences, the text and the buttons' frame, and the sub screen's
#define MAIL_BG_COUNT 5

// The steps of the loading
enum {
    MAIL_LOAD_MESSAGES,
    MAIL_LOAD_GRAPHICS,
    MAIL_LOAD_WINDOWS,
    MAIL_LOAD_OBJECTS,
};

static void MailView_InitFade(MailSystemWork *work);
static void MailView_CreateEasyChatDraw(MailSystemWork *work);
static void MailView_DeleteEasyChatDraw(MailSystemWork *work);
static void MailView_SetVRAMBanks(MailSystemWork *work);
static void MailView_InitBGs(MailSystemWork *work);
static void MailView_ReleaseBGs(MailSystemWork *work);
static void MailView_LoadGraphics(MailSystemWork *work);
static void MailView_ExitFade(MailSystemWork *work);
static void MailView_CreateWindows(MailSystemWork *work);
static void MailView_CreateButtons(MailSystemWork *work);
static void MailView_DeleteWindows(MailSystemWork *work);
static void MailView_PrintMail(MailSystemWork *work);
static void MailView_CreateCellActor(MailSystemWork *work);
static void MailView_DeleteCellActor(MailSystemWork *work);

BOOL MailView_Load(MailSystemWork *work) {
    switch (work->subSeq) {
    case MAIL_LOAD_MESSAGES:
        work->msgData = GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MAIL_VIEW, work->heapId);
        work->msgBuf = GFL_StrBufCreate(128, work->heapId);
        MailView_InitBGs(work);
        break;
    case MAIL_LOAD_GRAPHICS:
        MailView_LoadGraphics(work);
        break;
    case MAIL_LOAD_WINDOWS:
        MailView_CreateWindows(work);
        break;
    case MAIL_LOAD_OBJECTS:
        MailView_CreateCellActor(work);
        work->menuRes = AppTaskMenuRes_Create(0, 8, work->font, work->printQueue, work->heapId);
        work->subSeq = 0;
        MailView_CreateEasyChatDraw(work);
        MailView_PrintMail(work);
        MailView_CreateButtons(work);
        MailView_InitFade(work);
        return TRUE;
    }
    work->subSeq++;
    return FALSE;
}

static void MailView_InitFade(MailSystemWork *work) {
    PaletteFade_BlendBuffer(work->palFade, 0, 0, 0x70, 16, 0);
    PaletteFade_SetTransferAll(work->palFade, TRUE);
    PaletteFade_Transfer(work->palFade);
    work->blinkLevel = 0;
    work->blinkFalling = 0;
    work->tcbBuffer = GFL_HeapAllocate(work->heapId, GFL_TCBMgrCalcAllocSize(3), FALSE, "mailview.c", 0x4fd);
    work->tcbMgr = GFL_TCBMgrCreate(3, work->tcbBuffer);
    work->blinkTask = GFL_TCBMgrAddTask(work->tcbMgr, MailSystem_UpdateBlink, work, 0);
}

BOOL MailView_Unload(MailSystemWork *work) {
    MailView_DeleteEasyChatDraw(work);
    MailView_DeleteCellActor(work);
    if (work->unk28) {
        GFL_MsgDataFree(work->msgData);
    }
    GFL_StrBufFree(work->msgBuf);
    AppTaskMenuRes_Free(work->menuRes);
    MailView_DeleteWindows(work);
    MailView_ExitFade(work);
    MailView_ReleaseBGs(work);
    return TRUE;
}

static void MailView_CreateEasyChatDraw(MailSystemWork *work) {
    work->easyChatQueue = PrintQueue_CreateDefault(work->heapId);
    work->easyChatCellUnit = ClActUnit_Create(8, 1, work->heapId);
    work->pmsDraw = PMSDraw_Create(work->easyChatCellUnit, 0, work->easyChatQueue, work->font, 0, 4, work->heapId);
    PMSDraw_SetBackColor(work->pmsDraw, 0);
}

static void MailView_DeleteEasyChatDraw(MailSystemWork *work) {
    PMSDraw_Delete(work->pmsDraw);
    PrintQueue_Free(work->easyChatQueue);
    work->easyChatQueue = NULL;
    ClActUnit_Delete(work->easyChatCellUnit);
}

static void MailView_SetVRAMBanks(MailSystemWork *work) {
    GFL_BGSysSetVRAMBanks(&MailSystem_VRAMConfig);
}

static void MailView_InitBGs(MailSystemWork *work) {
    MailView_SetVRAMBanks(work);
    BGSysLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };
    GFL_BGSysSetLCDConfig(&lcdConfig);
    GFL_BGSysSetDisplayLayout(0);
    BGSetup bgSetups[MAIL_BG_COUNT] = {
        { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf800), GX_BG_CHARBASE(0x8000), 0x4000,
          GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
        { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf000), GX_BG_CHARBASE(0x10000), 0x8000,
          GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
        { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xe800), GX_BG_CHARBASE(0x0000), 0x4000,
          GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
        { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xe000), GX_BG_CHARBASE(0x0000), 0x4000,
          GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
        { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf800), GX_BG_CHARBASE(0x0000), 0x4000,
          GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
    };

    GFL_BGSysCreateBG(0, &bgSetups[0], BGMODE_TEXT);
    GFL_BGSysCreateBG(1, &bgSetups[1], BGMODE_TEXT);
    GFL_BGSysCreateBG(2, &bgSetups[2], BGMODE_TEXT);
    GFL_BGSysCreateBG(3, &bgSetups[3], BGMODE_TEXT);
    GFL_BGSysCreateBG(4, &bgSetups[4], BGMODE_TEXT);
    GFL_BGSysClearScr(0);
    GFL_BGSysClearScr(1);
    GFL_BGSysClearScr(2);
    GFL_BGSysClearScr(3);
    GFL_BGSysClearScr(4);
    GFL_BGSysClearCharCore(0, 0x20, 0, work->heapId);
    GFL_BGSysClearCharCore(1, 0x20, 0, work->heapId);
    GFL_BGSysClearCharCore(2, 0x20, 0, work->heapId);
    GFL_BGSysClearCharCore(3, 0x20, 0, work->heapId);
    GFL_BGSysClearCharCore(4, 0x20, 0, work->heapId);
}

static void MailView_ReleaseBGs(MailSystemWork *work) {
    GFL_BGSysReleaseBG(4);
    GFL_BGSysReleaseBG(3);
    GFL_BGSysReleaseBG(2);
    GFL_BGSysReleaseBG(1);
    GFL_BGSysReleaseBG(0);
    GFL_BGSysSetDisplayLayout(1);
}

static void MailView_LoadGraphics(MailSystemWork *work) {
    u32 design = work->edit->design;
    ArcTool *arc = GFL_ArcSysCreateFileHandle(ARCID_MAILBOX, work->heapId);

    LoadSysMsgBox(0, 1, 4, 0, work->heapId);
    LoadSysMsgBox(0, 13, 6, 0, work->heapId);
    u32 charFile = design + MAIL_FILE_CHAR_BASE;
    GFL_BGSysLoadArcNCGRStatic(arc, charFile, 3, 0, 0, TRUE, work->heapId);
    GFL_BGSysLoadArcNCGRStatic(arc, charFile, 4, 0, 0, TRUE, work->heapId);
    u32 screenFile = design + MAIL_FILE_SCREEN_BASE;
    u32 screenSize = 0x800;
    loadBGScrToVramByFileNoReserveNegAlign(arc, screenFile, 3, 0, screenSize, TRUE, work->heapId);
    loadBGScrToVramByFileNoReserveNegAlign(arc, screenFile, 4, 0, screenSize, TRUE, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, design, PALTYPE_SUB_BG, 0, 0, work->heapId);
    GFL_BGSysLoadNCLRDefault(ARCID_FONT, 5, 0, 0xa0, 0x20, work->heapId);
    work->palFade = PaletteFade_Create(work->heapId);
    PaletteFade_AllocBuffer(work->palFade, 0, 0xe0, work->heapId);
    PaletteFade_LoadArcNCLR(work->palFade, arc, design, work->heapId, 0, 0x60, 0);
    PaletteFade_LoadNCLR(work->palFade, ARCID_FONT, 7, work->heapId, 0, 0x20, 0x30);
    PaletteFade_LoadNCLR(work->palFade, ARCID_FONT, 5, work->heapId, 0, 0x20, 0x50);
    PaletteFade_LoadNCLR(work->palFade, ARCID_WINFRAME, GetSysMsgBoxPaletteDatID(0), work->heapId, 0, 0x20, 0x40);
    PaletteFade_LoadNCLR(work->palFade, ARCID_WINFRAME, GetSysMsgBoxPaletteDatID(1), work->heapId, 0, 0x20, 0x60);
    GFL_TextRndResetColorIndexLUT();
    GFL_ArcToolFree(arc);
    GFL_BGSysFillScrArea(4, 0x2001, 0, 0, 32, 32, 0x11);
    GFL_BGSysQueueScrLoad(4);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG3, TRUE);
    if (work->phase != MAIL_PHASE_VIEW) {
        arc = GFL_ArcSysCreateFileHandle(ARCID_MAILBOX, work->heapId);
        loadBGScrToVramByFileNoReserveNegAlign(arc, MAIL_FILE_WRITE_SCREEN, 2, 0, screenSize, TRUE, work->heapId);
        GFL_ArcToolFree(arc);
        work->onKeyMode = MailSystem_OnKeyMode;
        work->onTouchMode = MailSystem_OnTouchMode;
        GFL_BGSysSetBGEnabledA(GX_PLANEMASK_BG2, TRUE);
    }
}

static void MailView_ExitFade(MailSystemWork *work) {
    PaletteFade_FreeBuffer(work->palFade, 0);
    PaletteFade_Free(work->palFade);
    work->palFade = NULL;
    GFL_TCBRemove(work->blinkTask);
    GFL_TCBMgrDelete(work->tcbMgr);
    GFL_HeapFree(work->tcbBuffer);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 0, 0, 31, 0);
}

static void MailView_CreateWindows(MailSystemWork *work) {
    int i;

    BmpWin_InitAllocator(work->heapId);
    work->windows[0] = BmpWin_CreateDynamic(1, 0, 0, 1, 1, 5, 0);
    work->windows[MAIL_SYSTEM_WINDOW_FIRST_SENTENCE] = BmpWin_CreateDynamic(1, 3, 3, 26, 4, 1, 0);
    work->windows[2] = BmpWin_CreateDynamic(1, 3, 8, 26, 4, 1, 0);
    work->windows[3] = BmpWin_CreateDynamic(1, 3, 13, 26, 4, 1, 0);
    work->windows[MAIL_SYSTEM_WINDOW_STAMP] = BmpWin_CreateDynamic(1, 8, 19, 11, 2, 1, 0);
    work->windows[MAIL_SYSTEM_WINDOW_AUTHOR] = BmpWin_CreateDynamic(1, 21, 19, 8, 2, 1, 0);
    work->windows[MAIL_SYSTEM_WINDOW_MESSAGE] = BmpWin_CreateDynamic(0, 2, 1, 28, 4, 5, 1);
    for (i = 0; i < 6; i++) {
        work->entries[i].win = work->windows[i];
        work->entries[i].drawn = FALSE;
    }
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    for (i = 0; i < 7; i++) {
        GFL_BitmapFill(BmpWin_GetBitmap(work->windows[i]), 0);
        if (i < 5) {
            BmpWin_TransferNow(work->windows[i]);
        }
    }
}

static void MailView_CreateButtons(MailSystemWork *work) {
    if (work->phase == MAIL_PHASE_WRITE) {
        work->buttonItems[0].str = GFL_MsgDataLoadStrbufNew(work->msgData, MailView_Text_Confirm);
        work->buttonItems[0].color = PRINT_COLOR(14, 15, 3);
        work->buttonItems[0].type = 0;
        work->buttonItems[1].str = GFL_MsgDataLoadStrbufNew(work->msgData, MailView_Text_Cancel);
        work->buttonItems[1].color = PRINT_COLOR(14, 15, 3);
        work->buttonItems[1].type = APP_TASKMENU_ITEM_RETURN;
        work->confirmButton = AppTaskMenuWin_Create(work->menuRes, &work->buttonItems[0], 21, 18, 10, work->heapId);
        work->cancelButton = AppTaskMenuWin_Create(work->menuRes, &work->buttonItems[1], 21, 21, 10, work->heapId);
    }
}

static void MailView_DeleteWindows(MailSystemWork *work) {
    int i;

    if (work->phase == MAIL_PHASE_WRITE) {
        AppTaskMenuWin_Free(work->confirmButton);
        AppTaskMenuWin_Free(work->cancelButton);
        GFL_StrBufFree(work->buttonItems[0].str);
        GFL_StrBufFree(work->buttonItems[1].str);
    }
    PrintQueue_Free(work->printQueue);
    work->printQueue = NULL;
    for (i = 0; i < 7; i++) {
        BmpWin_ClearScreenNow(work->windows[i]);
        BmpWin_Free(work->windows[i]);
    }
    BmpWin_FreeAllocator();
}

static void MailView_PrintMail(MailSystemWork *work) {
    int i;

    for (i = 0; i < MAIL_WORD_COUNT; i++) {
        if (PMSData_IsNotEmpty(&work->edit->words[i])) {
            PMSDraw_Print(work->pmsDraw, work->windows[i + MAIL_SYSTEM_WINDOW_FIRST_SENTENCE], &work->edit->words[i],
                          i);
        }
    }
    if (work->edit->word != PMS_WORD_NULL) {
        work->easyChatWord.type = PMS_SENTENCE_TYPE_WORD_FORMAT;
        work->easyChatWord.id = 0;
        work->easyChatWord.words[0] = work->edit->word;
        PMSDraw_Print(work->pmsDraw, work->windows[MAIL_SYSTEM_WINDOW_STAMP], &work->easyChatWord, 3);
    }
    if (work->phase == MAIL_PHASE_VIEW) {
        PrintQueue *queue = work->printQueue;

        PrintQueue_PrintColor(queue, BmpWin_GetBitmap(work->entries[MAIL_SYSTEM_WINDOW_AUTHOR].win), 0, 2,
                              work->edit->name, work->font, PRINT_COLOR(1, 2, 0));
        work->entries[MAIL_SYSTEM_WINDOW_AUTHOR].drawn = TRUE;
        BmpWin_TransferNow(work->windows[MAIL_SYSTEM_WINDOW_AUTHOR]);
    }
}

static void MailView_CreateCellActor(MailSystemWork *work) {
    ClActSys_Create(&gClActSysSetupSplitScreens, &MailSystem_VRAMConfig, work->heapId);
    work->clUnit = ClActUnit_Create(4, 0, work->heapId);
    ClActUnit_UseSystemRenderer(work->clUnit);
    GFL_BGSysSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSysSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_NetSetIconScreen(FALSE, work->heapId);
}

// The counterpart of MailView_CreateCellActor, which the ROM places after it (0x021a8d58). Whether it belongs to this
// file or starts mb_seq.c is a guess: it frees what MailView_CreateCellActor made
static void MailView_DeleteCellActor(MailSystemWork *work) {
    ClActUnit_Delete(work->clUnit);
    ClActSys_Delete();
}
