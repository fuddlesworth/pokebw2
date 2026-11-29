#include "types.h"
#include "app/mail/mail_mailbox_local.h"
#include "app/mail/mail_system.h"
#include "app/mail/mail_tool.h"
#include "app/party_list/party_list.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "pml/pml_item.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/game/game_data.h"
#include "system/player/player_mail.h"
#include "system/save_data/save_data_bag.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bg_window_frame.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/mailbox.h"

// The mailbox screen's set-up: the display, the BGs and their graphics, the frames, the text, the menus, the mails of
// the list and the palette changes. The ROM doesn't name this file; the name is a guess, after box2_main.c

typedef struct {
    u32 messageId;
    u32 type;
} MailBoxMenuItem;

// clang-format off
const BGSystemVRAMConfig MailBox_VRAMConfig = {
    GX_VRAM_BG_128_B,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_A, GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// clang-format on

void MailBox_VBlank(TCB *tcb, void *data) {
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
}

void MailBox_SetVRAMBanks(void) {
    GFL_BGSystemSetVRAMBanks(&MailBox_VRAMConfig);
}

void MailBox_InitBGs(MailBoxWork *work) {
    GFL_BGSystemCreate(HEAPID_MAILBOX_VIEW);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    {
        BGSetup bg = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xf800),
                       GX_BG_CHARBASE(0x18000),
                       0x4000,
                       GX_BG_EXTPLTT_01,
                       0,
                       GX_BG_AREAOVER_XLU,
                       0 };

        GFL_BGSystemCreateBG(4, &bg, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
        GFL_BGSystemClearCharCore(4, BGSYS_TILE_SIZE_16, 0, HEAPID_MAILBOX_VIEW);
    }
    {
        BGSetup bg = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xf000),
                       GX_BG_CHARBASE(0x10000),
                       0x4000,
                       GX_BG_EXTPLTT_01,
                       1,
                       GX_BG_AREAOVER_XLU,
                       0 };

        GFL_BGSystemCreateBG(5, &bg, BGMODE_TEXT);
        GFL_BGSystemClearScript(5);
        GFL_BGSystemClearCharCore(5, BGSYS_TILE_SIZE_16, 0, HEAPID_MAILBOX_VIEW);
    }
    {
        BGSetup bg = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xe800),
                       GX_BG_CHARBASE(0x0),
                       0x4000,
                       GX_BG_EXTPLTT_01,
                       2,
                       GX_BG_AREAOVER_XLU,
                       0 };

        GFL_BGSystemCreateBG(6, &bg, BGMODE_TEXT);
        GFL_BGSystemClearScript(6);
        GFL_BGSystemClearCharCore(6, BGSYS_TILE_SIZE_16, 0, HEAPID_MAILBOX_VIEW);
    }
    {
        BGSetup bg = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xe000),
                       GX_BG_CHARBASE(0x8000),
                       0x4000,
                       GX_BG_EXTPLTT_01,
                       2,
                       GX_BG_AREAOVER_XLU,
                       0 };

        GFL_BGSystemCreateBG(7, &bg, BGMODE_TEXT);
    }
    {
        BGSetup bg = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xf800),
                       GX_BG_CHARBASE(0x18000),
                       0x4000,
                       GX_BG_EXTPLTT_01,
                       0,
                       GX_BG_AREAOVER_XLU,
                       0 };

        GFL_BGSystemCreateBG(0, &bg, BGMODE_TEXT);
        GFL_BGSystemClearScript(0);
        GFL_BGSystemClearCharCore(0, BGSYS_TILE_SIZE_16, 0, HEAPID_MAILBOX_VIEW);
    }
    {
        BGSetup bg = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xf000),
                       GX_BG_CHARBASE(0x10000),
                       0x4000,
                       GX_BG_EXTPLTT_01,
                       1,
                       GX_BG_AREAOVER_XLU,
                       0 };

        GFL_BGSystemCreateBG(1, &bg, BGMODE_TEXT);
        GFL_BGSystemClearScript(1);
        GFL_BGSystemClearCharCore(1, BGSYS_TILE_SIZE_16, 0, HEAPID_MAILBOX_VIEW);
    }
    {
        BGSetup bg = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xe800),
                       GX_BG_CHARBASE(0x0),
                       0x4000,
                       GX_BG_EXTPLTT_01,
                       2,
                       GX_BG_AREAOVER_XLU,
                       0 };

        GFL_BGSystemCreateBG(2, &bg, BGMODE_TEXT);
        GFL_BGSystemClearScript(2);
    }
    {
        BGSetup bg = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xe000),
                       GX_BG_CHARBASE(0x0),
                       0x4000,
                       GX_BG_EXTPLTT_01,
                       3,
                       GX_BG_AREAOVER_XLU,
                       0 };

        GFL_BGSystemCreateBG(3, &bg, BGMODE_TEXT);
    }
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG2, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

void MailBox_FreeBGs(MailBoxWork *work) {
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(2);
    GFL_BGSystemReleaseBG(1);
    GFL_BGSystemReleaseBG(0);
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemFree();
}

void MailBox_LoadBGGraphics(MailBoxWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_MAILBOX, HEAPID_MAILBOX_VIEW);
    NNSG2dCharacterData *character;
    void *file;
    u8 *chars;

    GFL_BGSystemLoadArcNCGRStatic(arc, 42, 7, 0, 0, TRUE, HEAPID_MAILBOX_VIEW);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 41, 7, 0, 0, TRUE, HEAPID_MAILBOX_VIEW);
    GFL_G2DIOLoadArcNCLRDefault(arc, 43, PALTYPE_SUB_BG, 0, 0, HEAPID_MAILBOX_VIEW);
    GFL_BGSystemLoadArcNCGRStatic(arc, 38, 3, 0, 0, TRUE, HEAPID_MAILBOX_VIEW);
    GFL_BGSystemLoadArcNCGRStatic(arc, 38, 1, 0, 0, TRUE, HEAPID_MAILBOX_VIEW);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 37, 3, 0, 0, TRUE, HEAPID_MAILBOX_VIEW);
    GFL_G2DIOLoadArcNCLRDefault(arc, 39, PALTYPE_MAIN_BG, 0, 0, HEAPID_MAILBOX_VIEW);
    file = GFL_G2DIOReadBGNCGRArc(arc, 38, TRUE, &character, HEAPID_MAILBOX_VIEW);
    chars = character->pRawData;
    MIi_CpuCopyFast(chars + 0x100, work->view->tileA, 0x20);
    MIi_CpuCopyFast(chars + 0x100, work->view->tileB, 0x20);
    GFL_HeapFree(file);
    GFL_ArcToolFree(arc);
}

void MailBox_LoadSystemPalettes(MailBoxWork *work) {
    LoadSystemMessageBox(0, 0x3e2, 13, 0, HEAPID_MAILBOX_VIEW);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 7 * 0x40, 0x20, HEAPID_MAILBOX_VIEW);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 7 * 0x40 + 0x20, 0x20, HEAPID_MAILBOX_VIEW);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 7 * 0x40 + 0x20, 0x20, HEAPID_MAILBOX_VIEW);
}

void MailBox_CreateFrames(MailBoxWork *work) {
    u32 i;
    u16 *screen;

    work->view->frames = BGWindowFrame_Create(2, 11, HEAPID_MAILBOX_VIEW);
    for (i = 0; i < MAILBOX_PAGE_SIZE; i++) {
        BGWindowFrame_InitFrame(work->view->frames, i, 2, 14, 4);
    }
    BGWindowFrame_InitFrame(work->view->frames, MAILBOX_FRAME_SELECTED, 1, 14, 4);
    BGWindowFrame_LoadScreen(work->view->frames, 0, ARCID_MAILBOX, 40, TRUE);
    screen = BGWindowFrame_GetScreen(work->view->frames, 0);
    for (i = 1; i <= MAILBOX_FRAME_SELECTED; i++) {
        MI_CpuCopy8(screen, BGWindowFrame_GetScreen(work->view->frames, i), 14 * 4 * sizeof(u16));
    }
    for (i = 0; i < MAILBOX_PAGE_SIZE; i++) {
        BGWindowFrame_Put(work->view->frames, i, (i % 2) * 16 + 1, (i / 2) * 4);
    }
}

void MailBox_FreeFrames(MailBoxWork *work) {
    BGWindowFrame_Delete(work->view->frames);
}

void MailBox_LoadMessages(MailBoxView *view) {
    view->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, MAILBOX_MESSAGE_FILE, HEAPID_MAILBOX_VIEW);
    view->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_MAILBOX_VIEW);
    view->stringBuffer = GFL_StringBufCreate(0x400, HEAPID_MAILBOX_VIEW);
}

void MailBox_FreeMessages(MailBoxView *view) {
    GFL_StringBufFree(view->stringBuffer);
    GFL_WordSetSystemFree(view->wordSet);
    GFL_MessageDataFree(view->messageData);
}

void MailBox_CreateYesNoMenu(MailBoxWork *work) {
    AppTaskMenuInit init;

    init.heapId = HEAPID_MAILBOX_VIEW;
    init.itemCount = 2;
    init.items = work->view->yesNoItems;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = 21;
    init.y = 8;
    init.width = 10;
    init.height = 3;
    work->view->menu = AppTaskMenu_Create(&init, work->view->menuResource);
}

void MailBox_CreateMenuResources(MailBoxWork *work) {
    static const MailBoxMenuItem sMailBoxMainMenuItems[4] = {
        { Mailbox_Text_Read, 0 },
        { Mailbox_Text_Erase, 0 },
        { Mailbox_Text_Give, 0 },
        { Mailbox_Text_Cancel_2, APP_TASKMENU_ITEM_RETURN },
    };
    static const MailBoxMenuItem sMailBoxYesNoItems[2] = {
        { Mailbox_Text_Yes, 0 },
        { Mailbox_Text_No, 0 },
    };
    u16 i;

    work->view->menuResource =
        AppTaskMenuResource_Create(0, 5, work->font, work->view->printQueue, HEAPID_MAILBOX_VIEW);
    for (i = 0; i < 4; i++) {
        work->view->menuItems[i].str =
            GFL_MessageDataLoadStringBufferNew(work->view->messageData, sMailBoxMainMenuItems[i].messageId);
        work->view->menuItems[i].color = PRINT_COLOR(14, 15, 3);
        work->view->menuItems[i].type = sMailBoxMainMenuItems[i].type;
    }
    for (i = 0; i < 2; i++) {
        work->view->yesNoItems[i].str =
            GFL_MessageDataLoadStringBufferNew(work->view->messageData, sMailBoxYesNoItems[i].messageId);
        work->view->yesNoItems[i].color = PRINT_COLOR(14, 15, 3);
        work->view->yesNoItems[i].type = sMailBoxYesNoItems[i].type;
    }
}

void MailBox_FreeMenuResources(MailBoxWork *work) {
    int i;

    for (i = 0; i < 4; i++) {
        GFL_StringBufFree(work->view->menuItems[i].str);
    }
    GFL_StringBufFree(work->view->yesNoItems[MAIL_ANSWER_YES].str);
    GFL_StringBufFree(work->view->yesNoItems[MAIL_ANSWER_NUMBER].str);
    AppTaskMenuResource_Free(work->view->menuResource);
}

void MailBox_CreateMainMenu(MailBoxWork *work) {
    AppTaskMenuInit init;

    init.heapId = HEAPID_MAILBOX_VIEW;
    init.itemCount = 4;
    init.items = work->view->menuItems;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = 20;
    init.y = 12;
    init.width = 12;
    init.height = 3;
    work->view->menu = AppTaskMenu_Create(&init, work->view->menuResource);
}

void MailBox_FreeMenu(MailBoxWork *work) {
    AppTaskMenu_Free(work->view->menu);
}

void MailBox_LoadMails(MailBoxWork *work) {
    u32 i;

    work->view->mailCount = 0;
    for (i = 0; i < MAIL_COUNT; i++) {
        work->view->pageMails[i] = MAILBOX_NO_MAIL;
        work->view->mails[i] = MailBox_CopyMail(work->mails, 0, i, HEAPID_MAILBOX_VIEW);
        if (MailData_IsValid(work->view->mails[i]) == TRUE) {
            work->view->pageMails[work->view->mailCount] = i;
            work->view->mailCount++;
        }
    }
    if (work->view->mailCount == 0) {
        work->view->maxPage = 0;
    } else {
        work->view->maxPage = (work->view->mailCount - 1) / MAILBOX_PAGE_SIZE;
    }
}

void MailBox_FreeMails(MailBoxWork *work) {
    u32 i;

    for (i = 0; i < MAIL_COUNT; i++) {
        GFL_HeapFree(work->view->mails[i]);
    }
}

void MailBox_UpdateMailList(MailBoxWork *work) {
    u16 first = MAILBOX_PAGE_SIZE * work->page;
    u8 *mails = &work->view->pageMails[first];
    u16 window = first + MAILBOX_WINDOW_FIRST_MAIL;
    u16 frame = 0;
    u16 i;

    for (i = 0; i < MAILBOX_PAGE_SIZE; i++) {
        if (mails[i] == MAILBOX_NO_MAIL) {
            BGWindowFrame_Hide(work->view->frames, frame);
        } else {
            MailBox_DrawMailFrame(work, frame, window, mails[i]);
            BGWindowFrame_Show(work->view->frames, frame);
        }
        window++;
        frame++;
    }
}

void MailBox_ShowSelectedFrame(MailBoxWork *work) {
    MailBox_DrawMailFrame(work, MAILBOX_FRAME_SELECTED, MAILBOX_WINDOW_SELECTED_MAIL, work->mailIndex);
    BGWindowFrame_Put(work->view->frames, MAILBOX_FRAME_SELECTED, 4, 7);
}

BOOL MailBox_UpdatePaletteFx(MailBoxWork *work) {
    MailBoxPaletteFx *fx = &work->view->paletteFx;

    switch (fx->phase) {
    case MAILBOX_PALETTE_FX_APPLY_FIRST:
        if (!fx->onScreen) {
            CellActor_SetPalette(work->view->actors[fx->target], fx->firstPalette, TRUE);
        } else {
            GFL_BGSystemSetScriptPaletteNumber(fx->target, fx->x, fx->y, fx->width, fx->height, fx->firstPalette);
            GFL_BGSystemQueueScriptLoad(fx->target);
        }
        fx->phase++;
        break;
    case MAILBOX_PALETTE_FX_WAIT_FIRST:
        fx->timer++;
        if (fx->timer == 4) {
            if (!fx->onScreen) {
                CellActor_SetPalette(work->view->actors[fx->target], fx->secondPalette, TRUE);
            } else {
                GFL_BGSystemSetScriptPaletteNumber(fx->target, fx->x, fx->y, fx->width, fx->height, fx->secondPalette);
                GFL_BGSystemQueueScriptLoad(fx->target);
            }
            fx->timer = 0;
            fx->phase++;
        }
        break;
    case MAILBOX_PALETTE_FX_WAIT_SECOND:
        fx->timer++;
        if (fx->timer == 2) {
            return FALSE;
        }
        break;
    }
    return TRUE;
}

void MailBox_LoadMailGraphics(MailBoxWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_MAILBOX, HEAPID_MAILBOX_VIEW);
    u8 design = MailData_GetDesign(work->view->mails[work->mailIndex]);

    GFL_BGSystemLoadArcNCGRStatic(arc, design + MAIL_FILE_CHAR_BASE, 5, 0, 0, TRUE, HEAPID_MAILBOX_VIEW);
    GFL_G2DIOLoadArcNCLRDefault(arc, design, PALTYPE_SUB_BG, 0, 0x40, HEAPID_MAILBOX_VIEW);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, design + MAIL_FILE_SCREEN_BASE, 5, 0, 0, TRUE, HEAPID_MAILBOX_VIEW);
    GFL_ArcToolFree(arc);
}

void MailBox_CreateEasyChatDraw(MailBoxWork *work) {
    work->view->easyChatPrintQueue = PrintQueue_CreateDefault(HEAPID_MAILBOX_VIEW);
    work->view->easyChatCellActorUnit = CellActorUnit_Create(8, 2, HEAPID_MAILBOX_VIEW);
    work->view->easyChatDraw =
        EasyChatDraw_Create(work->view->easyChatCellActorUnit, CELL_ACTOR_VRAM_SUB, work->view->easyChatPrintQueue,
                            work->font, 4, 4, HEAPID_MAILBOX_VIEW);
    EasyChatDraw_SetBackColor(work->view->easyChatDraw, 0);
}

void MailBox_FreeEasyChatDraw(MailBoxWork *work) {
    EasyChatDraw_Delete(work->view->easyChatDraw);
    PrintQueue_Free(work->view->easyChatPrintQueue);
    CellActorUnit_Delete(work->view->easyChatCellActorUnit);
}
