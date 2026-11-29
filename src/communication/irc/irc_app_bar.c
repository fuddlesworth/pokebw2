// The ROM names this file irc_appbar.c.
#include "types.h"
#include "communication/irc/irc_app_bar.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/mi.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "text/system/ir_compat_menu.h"

// irc_appbar.c, a ROM name: the compatibility checker's CANCEL and BACK button. The names are descriptive guesses

#define ACTOR_COUNT 7

// The steps of the button
enum {
    STATE_WAIT_TOUCH,
    STATE_FLASH,
    STATE_PRESSED,
};

struct IrcAppBar {
    AppTaskMenuWindow *win;
    AppTaskMenuResource *res;
    CellActor *actors[ACTOR_COUNT];
    u8 unk24[0xc];
    u32 paletteResource;
    u32 charResource;
    u32 cellResource;
    u32 bg;
    u32 unk40;
    int result;
    int unk48;
    u8 unk4C[4];
    int state;
    int label;
    u16 heapId;
    int active;
};

static void IrcAppBar_LoadObjResource(IrcAppBar *bar, u32 vramType, u32 unused2, u32 unused3, u32 unused4,
                                      u8 objPalette, HeapID heapId);
static void IrcAppBar_FreeObjResource(IrcAppBar *bar);
static void IrcAppBar_CreateActor(IrcAppBar *bar, CellActorUnit *unit, u32 unused2, u32 surface, u8 priority,
                                  HeapID heapId);
static void IrcAppBar_FreeActors(IrcAppBar *bar);

IrcAppBar *IrcAppBar_Create(u32 unused0, CellActorUnit *unit, u8 bg, u8 palette, u8 objPalette, u32 unused5, Font *font,
                            PrintQueue *queue, HeapID heapId) {
    IrcAppBar *bar = GFL_HeapAllocate(heapId, sizeof(IrcAppBar), FALSE, "irc_appbar.c", 125);
    MessageData *messageData;
    AppTaskMenuItem item;
    BOOL isSub = FALSE;
    u32 vramType;
    u32 surface;

    MI_CpuFill8(bar, 0, sizeof(IrcAppBar));
    bar->bg = bg;
    bar->result = -1;
    bar->unk48 = -1;
    bar->label = 0;
    bar->heapId = heapId;
    bar->active = TRUE;
    if (bg >= 4) {
        isSub = TRUE;
        vramType = 1;
        surface = 4;
    } else {
        vramType = 0;
        surface = 0;
    }
    IrcAppBar_LoadObjResource(bar, vramType, surface, unused5, palette, objPalette, heapId);
    bar->res = AppTaskMenuResource_Create(bg, palette, font, queue, heapId);
    IrcAppBar_CreateActor(bar, unit, unused0, isSub, GFL_BGSystemGetBGPriority(bg), heapId);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_IR_COMPAT_MENU, heapId);
    MI_CpuFill8(&item, 0, sizeof(AppTaskMenuItem));
    item.color = 0x39e3;
    item.str = GFL_MessageDataLoadStringBufferNew(messageData, IrCompatMenu_Text_Cancel);
    item.type = APP_TASKMENU_ITEM_RETURN;
    bar->win = AppTaskMenuWindow_Create(bar->res, &item, 19, 21, 13, heapId);
    GFL_StringBufFree(item.str);
    GFL_MessageDataFree(messageData);
    return bar;
}

void IrcAppBar_Free(IrcAppBar *bar) {
    AppTaskMenuWindow_Free(bar->win);
    IrcAppBar_FreeActors(bar);
    AppTaskMenuResource_Free(bar->res);
    IrcAppBar_FreeObjResource(bar);
    GFL_HeapFree(bar);
}

void IrcAppBar_Update(IrcAppBar *bar) {
    if (bar->active) {
        switch (bar->state) {
        case STATE_WAIT_TOUCH:
            bar->result = -1;
            if (AppTaskMenuWindow_IsTouched(bar->win)) {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                AppTaskMenuWindow_SetFlashing(bar->win, TRUE);
                bar->state = STATE_FLASH;
            }
            break;
        case STATE_FLASH:
            if (AppTaskMenuWindow_IsFlashFinished(bar->win)) {
                AppTaskMenuWindow_ResetFlash(bar->win);
                AppTaskMenuWindow_SetActive(bar->win, FALSE);
                bar->state = STATE_PRESSED;
            }
            break;
        case STATE_PRESSED:
            bar->result = 1;
            break;
        }
        AppTaskMenuWindow_Update(bar->win);
    }
}

int IrcAppBar_GetResult(IrcAppBar *bar) {
    return bar->result;
}

BOOL IrcAppBar_IsPressed(IrcAppBar *bar) {
    if (bar->state > 0) {
        return TRUE;
    }
    return FALSE;
}

void IrcAppBar_Reset(IrcAppBar *bar) {
    AppTaskMenuWindow_ResetFlash(bar->win);
    AppTaskMenuWindow_SetActive(bar->win, FALSE);
    bar->state = STATE_WAIT_TOUCH;
}

BOOL IrcAppBar_IsPressedOrDone(IrcAppBar *bar) {
    if (bar->state != 0) {
        return TRUE;
    }
    return FALSE;
}

void IrcAppBar_SetVisible(IrcAppBar *bar, BOOL visible) {
    bar->active = visible;
    GFL_BGSystemSetBGEnabled(bar->bg, visible);
}

void IrcAppBar_SetActive(IrcAppBar *bar, BOOL active) {
    bar->active = active;
    bar->state = STATE_WAIT_TOUCH;
}

void IrcAppBar_SetLabel(IrcAppBar *bar, int label) {
    if (label != bar->label) {
        MessageData *messageData;
        AppTaskMenuItem item;

        AppTaskMenuWindow_Free(bar->win);
        messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_IR_COMPAT_MENU, bar->heapId);
        MI_CpuFill8(&item, 0, sizeof(AppTaskMenuItem));
        item.color = 0x39e3;
        item.str = GFL_MessageDataLoadStringBufferNew(messageData, IrCompatMenu_Text_Cancel + label);
        item.type = APP_TASKMENU_ITEM_RETURN;
        bar->win = AppTaskMenuWindow_Create(bar->res, &item, 19, 21, 13, bar->heapId);
        GFL_StringBufFree(item.str);
        GFL_MessageDataFree(messageData);
        bar->label = label;
        bar->state = STATE_WAIT_TOUCH;
        bar->result = -1;
    }
}

static void IrcAppBar_LoadObjResource(IrcAppBar *bar, u32 vramType, u32 unused2, u32 unused3, u32 unused4,
                                      u8 objPalette, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(93, heapId);

    bar->paletteResource = CellActorSystem_LoadPlttRange(arc, 41, vramType, (u16)(objPalette << 5), 0, 1, heapId);
    bar->charResource = CellActorSystem_LoadChars(arc, 40, FALSE, vramType, heapId);
    bar->cellResource = CellActorSystem_LoadCellAnims(arc, 39, 38, heapId);
    GFL_ArcToolFree(arc);
}

static void IrcAppBar_FreeObjResource(IrcAppBar *bar) {
    CellActorSystem_FreeCellAnims(bar->cellResource);
    CellActorSystem_FreeChars(bar->charResource);
    CellActorSystem_FreePltt(bar->paletteResource);
}

static void IrcAppBar_CreateActor(IrcAppBar *bar, CellActorUnit *unit, u32 unused2, u32 surface, u8 priority,
                                  HeapID heapId) {
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = 128;
    setup.y = 96;
    setup.sequence = 0;
    setup.bgPriority = priority + 1;
    bar->actors[0] =
        CellActor_Create(unit, bar->charResource, bar->paletteResource, bar->cellResource, &setup, surface, heapId);
}

static void IrcAppBar_FreeActors(IrcAppBar *bar) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        if (bar->actors[i] != NULL) {
            CellActor_Delete(bar->actors[i]);
        }
    }
}
