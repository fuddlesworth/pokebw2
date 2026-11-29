#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "field/beacon/beacon_view_common.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/net/net_game_beacon.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_print_system.h"

// What the beacon view's touch screens share, named after the ROM's "beacon_view_common.c". The names are ours

// The buttons of a menu layout: how many, the x of the first in tiles (each is 8 wide), and their strings
typedef struct {
    u8 count;
    u8 x;
    u8 stringIds[BEACON_VIEW_MENU_BUTTON_MAX];
} BeaconViewMenuLayout;

typedef struct {
    u32 unused;
    BeaconViewWindow *win;
    int *pending;
} BeaconViewWindowTask;

typedef struct {
    u32 unused;
    BeaconViewOam *oam;
    int *pending;
} BeaconViewOamTask;

typedef struct {
    u8 back;
    u8 bg;
    u8 frames;
    u8 frame;
    s8 y;
    s8 step;
    int *pending;
} BeaconViewBGSlideTask;

static void BeaconViewWindow_StartFlushTask(BeaconViewWindow *win, int *pending);
static void BeaconViewWindow_FlushTask(TCBEx *task, void *data);
static void BeaconViewOam_PrintEx(BeaconViewOam *oam, const StringBuf *stringBuffer, u16 color, int *pending, BOOL now,
                                  BOOL clear);
static void BeaconViewOam_StartFlushTask(BeaconViewOam *oam, int *pending);
static void BeaconViewOam_FlushTask(TCBEx *task, void *data);
static void BeaconView_BGSlideTask(TCBEx *task, void *data);

static const BeaconViewMenuLayout sBeaconViewMenuLayouts[] = {
    { 3, 8, { 2, 0, 1 } },
    { 2, 16, { 0, 1 } },
    { 2, 16, { 2, 3 } },
};

void BeaconView_PlaySE(u32 se) {
    GFL_SoundSEPlay(se);
}

void BeaconView_SetActorPosition(CellActor *actor, s16 x, s16 y) {
    CellActorPosition pos;

    pos.x = x;
    pos.y = y;
    CellActor_SetSurfacePosition(actor, &pos, 0);
}

void BeaconView_SetActorAnim(CellActor *actor, u16 sequence) {
    CellActor_SetSequence(actor, sequence);
    CellActor_RestartAnim(actor);
}

void BeaconView_SetPrintTimeLimit(PrintQueue *queue, BOOL longer) {
    if (longer) {
        PrintQueue_SetTimeLimit(queue, 2000);
    } else {
        PrintQueue_SetTimeLimit(queue, 500);
    }
}

BeaconViewMenu *BeaconViewMenu_Create(u8 bg, u8 palette, Font *font, PrintQueue *queue, HeapID heapId) {
    int i;
    BeaconViewMenu *menu = GFL_HeapAllocate(heapId, sizeof(BeaconViewMenu), TRUE, "beacon_view_common.c", 150);

    menu->heapId = heapId;
    menu->res = AppTaskMenuResource_Create(bg, palette, font, queue, heapId);
    menu->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BEACON_VIEW_COMMON, heapId);
    for (i = 0; i < BEACON_VIEW_MENU_STRING_MAX; i++) {
        menu->strs[i] = GFL_MessageDataLoadStringBufferNew(menu->messageData, i);
    }
    for (i = 0; i < BEACON_VIEW_MENU_BUTTON_MAX; i++) {
        menu->buttons[i].item.str = NULL;
        menu->buttons[i].item.color = PRINT_COLOR(14, 15, 3);
        menu->buttons[i].item.type = 0;
        menu->buttons[i].win = NULL;
    }
    return menu;
}

void BeaconViewMenu_Free(BeaconViewMenu *menu) {
    int i;

    for (i = 0; i < BEACON_VIEW_MENU_BUTTON_MAX; i++) {
        if (menu->buttons[i].win != NULL) {
            AppTaskMenuWindow_Free(menu->buttons[i].win);
        }
    }
    for (i = 0; i < BEACON_VIEW_MENU_STRING_MAX; i++) {
        GFL_StringBufFree(menu->strs[i]);
    }
    GFL_MessageDataFree(menu->messageData);
    AppTaskMenuResource_Free(menu->res);
    GFL_HeapFree(menu);
}

void BeaconViewMenu_Open(BeaconViewMenu *menu, u8 type) {
    int i;

    menu->type = type;
    menu->buttonCount = sBeaconViewMenuLayouts[menu->type].count;
    for (i = 0; i < menu->buttonCount; i++) {
        menu->buttons[i].item.str = menu->strs[sBeaconViewMenuLayouts[menu->type].stringIds[i]];
        menu->buttons[i].win =
            AppTaskMenuWindow_CreateEx(menu->res, &menu->buttons[i].item, sBeaconViewMenuLayouts[menu->type].x + i * 8,
                                       21, 8, 3, TRUE, FALSE, menu->heapId);
    }
}

AppTaskMenuWindow *BeaconViewMenu_GetButton(BeaconViewMenu *menu, int index) {
    return menu->buttons[index].win;
}

int BeaconViewMenu_Update(BeaconViewMenu *menu) {
    int i;
    int touched = -1;

    for (i = 0; i < menu->buttonCount; i++) {
        if (AppTaskMenuWindow_IsUpdatingText(menu->buttons[i].win) == TRUE) {
            AppTaskMenuWindow_Update(menu->buttons[i].win);
            return -1;
        }
    }
    for (i = 0; i < menu->buttonCount; i++) {
        if (AppTaskMenuWindow_IsTouched(menu->buttons[i].win)) {
            if (i < menu->buttonCount - 1) {
                BeaconView_PlaySE(SEQ_SE_DECIDE1);
            } else {
                AppTaskMenuWindow_SetFlashing(menu->buttons[i].win, TRUE);
                BeaconView_PlaySE(SEQ_SE_DECIDE1);
            }
            touched = i;
        }
        AppTaskMenuWindow_Update(menu->buttons[i].win);
    }
    return touched;
}

BOOL BeaconViewMenu_WaitFlash(BeaconViewMenu *menu, int index) {
    int i;

    AppTaskMenuWindow_Update(menu->buttons[index].win);
    if (AppTaskMenuWindow_IsFlashFinished(menu->buttons[index].win)) {
        for (i = 0; i < menu->buttonCount; i++) {
            AppTaskMenuWindow_Free(menu->buttons[i].win);
            menu->buttons[i].win = NULL;
        }
        return TRUE;
    }
    return FALSE;
}

void BeaconViewMenu_Close(BeaconViewMenu *menu) {
    int i;

    for (i = 0; i < menu->buttonCount; i++) {
        AppTaskMenuWindow_ClearScreen(menu->buttons[i].win);
        AppTaskMenuWindow_Free(menu->buttons[i].win);
        menu->buttons[i].win = NULL;
        menu->buttons[i].item.str = NULL;
    }
    menu->type = 0;
    menu->buttonCount = 0;
}

BOOL BeaconView_WaitTimerOrTouch(u8 *timer, u8 bg) {
    u32 x;
    u32 y;
    // Any color but 0
    u16 colors = 0xfffe;

    if ((*timer)-- == 0) {
        *timer = 0;
        return TRUE;
    }
    if (GFL_HIDGetTouchPressedPoint(&x, &y) && GFL_BGSystemIsPixelOfColor(bg, x, y + 64, &colors)) {
        *timer = 0;
        return TRUE;
    }
    return FALSE;
}

u32 BeaconView_GetTypeMessageId(const GameBeacon *beacon) {
    int type = GameBeacon_GetType(beacon);

    if (type == 0 || type >= 60) {
        return 22;
    }
    return type + 21;
}

void BeaconViewOam_Init(BeaconViewOam *oam, BmpOamActorSetup *setup, BmpOamSystem *sys, PrintQueue *queue, Font *font,
                        TCBExManager *tcbManager) {
    oam->bitmap = setup->bitmap;
    oam->font = font;
    oam->queue = queue;
    oam->tcbManager = tcbManager;
    oam->actor = BmpOam_ActorAdd(sys, setup);
}

void BeaconViewOam_Free(BeaconViewOam *oam) {
    BmpOam_ActorSetDrawEnable(oam->actor, FALSE);
    BmpOam_ActorDel(oam->actor);
    GFL_BitmapFree(oam->bitmap);
    MI_CpuFill8(oam, 0, sizeof(BeaconViewOam));
}

void BeaconViewWindow_PrintEx(BeaconViewWindow *win, const StringBuf *stringBuffer, s16 x, s16 y, u8 fill, u16 color,
                              int *pending, BOOL now, BOOL clear) {
    if (clear) {
        GFL_BitmapFill(win->bitmap, fill);
    }
    if (now) {
        GFL_TextRendererDrawToBitmapEx(win->bitmap, x, y, stringBuffer, win->font, color);
        BmpWindow_TransferNow(win->window);
    } else {
        PrintWindow_Print(&win->printWindow, win->queue, x, y, stringBuffer, win->font, color);
        BeaconViewWindow_StartFlushTask(win, pending);
    }
}

void BeaconViewWindow_Print(BeaconViewWindow *win, const StringBuf *stringBuffer, s16 x, s16 y, u8 fill, u16 color,
                            int *pending, BOOL now) {
    BeaconViewWindow_PrintEx(win, stringBuffer, x, y, fill, color, pending, now, TRUE);
}

static void BeaconViewWindow_StartFlushTask(BeaconViewWindow *win, int *pending) {
    BeaconViewWindowTask *data = GFL_TCBExGetData(
        GFL_TCBExManagerAddTask(win->tcbManager, BeaconViewWindow_FlushTask, sizeof(BeaconViewWindowTask), 0));

    MI_CpuFill8(data, 0, sizeof(BeaconViewWindowTask));
    data->win = win;
    if (pending != NULL) {
        data->pending = pending;
        (*pending)++;
    }
}

static void BeaconViewWindow_FlushTask(TCBEx *task, void *data) {
    BeaconViewWindowTask *flush = data;
    BeaconViewWindow *win = flush->win;
    PrintQueue *queue = win->queue;
    PrintWindow *printWindow = &win->printWindow;

    PrintWindow_Flush(printWindow, queue);
    if (PrintWindow_IsPrinted(printWindow)) {
        BmpWindow_FlushMap(flush->win->window);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(flush->win->window));
        if (flush->pending != NULL) {
            (*flush->pending)--;
        }
        GFL_TCBExRequestEnd(task);
    }
}

static void BeaconViewOam_PrintEx(BeaconViewOam *oam, const StringBuf *stringBuffer, u16 color, int *pending, BOOL now,
                                  BOOL clear) {
    if (clear) {
        GFL_BitmapFill(oam->bitmap, 0);
    }
    if (now) {
        GFL_TextRendererDrawToBitmapEx(oam->bitmap, 0, 0, stringBuffer, oam->font, color);
        BmpOam_ActorBmpTrans(oam->actor);
    } else {
        PrintQueue_PrintColor(oam->queue, oam->bitmap, 0, 0, stringBuffer, oam->font, color);
        BeaconViewOam_StartFlushTask(oam, pending);
    }
}

void BeaconViewOam_Print(BeaconViewOam *oam, const StringBuf *stringBuffer, u16 color, int *pending, BOOL now) {
    BeaconViewOam_PrintEx(oam, stringBuffer, color, pending, now, TRUE);
}

static void BeaconViewOam_StartFlushTask(BeaconViewOam *oam, int *pending) {
    BeaconViewOamTask *data = GFL_TCBExGetData(
        GFL_TCBExManagerAddTask(oam->tcbManager, BeaconViewOam_FlushTask, sizeof(BeaconViewOamTask), 0));

    MI_CpuFill8(data, 0, sizeof(BeaconViewOamTask));
    data->oam = oam;
    if (pending != NULL) {
        data->pending = pending;
        (*pending)++;
    }
}

static void BeaconViewOam_FlushTask(TCBEx *task, void *data) {
    BeaconViewOamTask *flush = data;

    if (!PrintQueue_IsBitmapPending(flush->oam->queue, flush->oam->bitmap)) {
        BmpOam_ActorBmpTrans(flush->oam->actor);
        if (flush->pending != NULL) {
            (*flush->pending)--;
        }
        GFL_TCBExRequestEnd(task);
    }
}

void BeaconView_StartBGSlide(TCBExManager *tcbManager, u8 bg, u8 back, int *pending) {
    BeaconViewBGSlideTask *data =
        GFL_TCBExGetData(GFL_TCBExManagerAddTask(tcbManager, BeaconView_BGSlideTask, sizeof(BeaconViewBGSlideTask), 0));

    MI_CpuFill8(data, 0, sizeof(BeaconViewBGSlideTask));
    data->bg = bg;
    data->back = back;
    if (data->back == FALSE) {
        data->y = 0;
        data->step = 16;
    } else {
        data->y = 64;
        data->step = -16;
    }
    data->frames = 4;
    data->pending = pending;
    (*pending)++;
}

static void BeaconView_BGSlideTask(TCBEx *task, void *data) {
    BeaconViewBGSlideTask *slide = data;

    if (slide->frame++ < slide->frames) {
        slide->y += slide->step;
        GFL_BGSystemMoveBG(slide->bg, BG_MOVE_SET_Y, slide->y);
    } else {
        (*slide->pending)--;
        GFL_TCBExRequestEnd(task);
    }
}
