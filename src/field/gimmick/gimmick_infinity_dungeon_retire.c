// The Black Tower and White Treehollow's retire menu: the touch screen asks whether to leave the dungeon, with a yes
// and a no button. Named after the ROM's "inf_dungeon_retire.c"
#include "field/gimmick/gimmick_infinity_dungeon_retire.h"
#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "field/event/event_proc_link.h"
#include "field/map/map.h"
#include "field/menu/menu_subscreen.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"

// The event waits for the retire menu and then its requested subscreen.
enum {
    RETIRE_EVENT_OPEN_MENU = 0,
    RETIRE_EVENT_WAIT_ANSWER = 1,
    RETIRE_EVENT_WAIT_SUBSCREEN = 2,
};

// The menu waits for the wipe and selection flash before returning.
enum {
    RETIRE_MENU_SETUP = 0,
    RETIRE_MENU_WAIT_WIPE = 1,
    RETIRE_MENU_WAIT_SELECTION = 2,
    RETIRE_MENU_RETURN = 3,
};

// The subscreen replies: resume the field to run the retire script, or cancel to the menu.
enum {
    RETIRE_SUBSCREEN_RETURN = 15,
    RETIRE_SUBSCREEN_CANCEL = 16,
};

// The two menu entries, in displayed order.
enum {
    RETIRE_CHOICE_YES = 0,
    RETIRE_CHOICE_NUMBER = 1,
};

struct InfDungeonRetire {
    HeapID heapId; // never set, so 0
    GameSystem *gsys;
    GameCommSystem *comm;
    FieldSubscreen *subscreen;
    u32 charOffset;
    u32 cursorImage;
    BmpWindow *window;
    Font *font;
    MessageData *messageData;
    PrintQueue *printQueue;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    u16 state;
};

// The event's work
typedef struct {
    Field *field;
    u32 *result;
    u32 screenId;
} RetireEvent;

#define RETIRE_SUBSCREEN_MENU 0xc

static GameEventReturnCode InfDungeonRetire_EventMain(GameEvent *event, u32 *state, void *data);
static void InfDungeonRetire_Init(InfDungeonRetire *work, HeapID heapId);
static void InfDungeonRetire_InitBGs(InfDungeonRetire *work, HeapID heapId);
static void InfDungeonRetire_InitWindow(InfDungeonRetire *work, HeapID heapId);
static void InfDungeonRetire_InitMenuResource(InfDungeonRetire *work, HeapID heapId);
static void InfDungeonRetire_PrintMessage(InfDungeonRetire *work, BmpWindow *window, u32 messageId);
static void InfDungeonRetire_CreateMenu(InfDungeonRetire *work, u32 heapId);
static void InfDungeonRetire_UpdateMenu(InfDungeonRetire *work);
static u32 InfDungeonRetire_GetCursorPosition(InfDungeonRetire *work);
static BOOL InfDungeonRetire_IsFlashFinished(InfDungeonRetire *work);
static void InfDungeonRetire_Exit(InfDungeonRetire *work);
static void InfDungeonRetire_FreeWindow(InfDungeonRetire *work);
static void InfDungeonRetire_FreeMenu(InfDungeonRetire *work);
static void InfDungeonRetire_FreeMenuResource(InfDungeonRetire *work);
static void InfDungeonRetire_FreeBGs(InfDungeonRetire *work);

static AppTaskMenuItem sMenuItems[2] = {
    { NULL, 0x39e3, 0 },
    { NULL, 0x39e3, 0 },
};

static AppTaskMenuInit sMenuInit = { 0, 2, sMenuItems, APP_TASKMENU_POSITION_TOP_LEFT, 23, 9, 0, 0 };

GameEvent *InfDungeonRetire_CreateEvent(GameSystem *gsys, Field *field, u32 screenId, u32 *result) {
    GameEvent *event = GameEvent_Create(gsys, NULL, InfDungeonRetire_EventMain, sizeof(RetireEvent));
    RetireEvent *retire = GameEvent_GetData(event);

    MI_CpuFill8(retire, 0, sizeof(RetireEvent));
    retire->field = field;
    retire->screenId = screenId;
    retire->result = result;
    return event;
}

static GameEventReturnCode InfDungeonRetire_EventMain(GameEvent *event, u32 *state, void *data) {
    RetireEvent *retire = data;
    u32 returnScreen;
    u32 result;

    switch (*state) {
    case RETIRE_EVENT_OPEN_MENU:
        FieldSubscreen_RequestChange(Field_GetSubscreen(retire->field), RETIRE_SUBSCREEN_MENU);
        (*state)++;
        break;
    case RETIRE_EVENT_WAIT_ANSWER:
        returnScreen = FieldSubscreen_GetReturnSubscreen(Field_GetSubscreen(retire->field));
        if (returnScreen != FIELD_SUBSCREEN_ID_DEFAULT) {
            FieldSubscreen_ResetReturnSubscreen(Field_GetSubscreen(retire->field));
            if (returnScreen == RETIRE_SUBSCREEN_RETURN) {
                if (retire->screenId == FIELD_SUBSCREEN_ID_FUNFEST ||
                    retire->screenId == FIELD_SUBSCREEN_ID_ENTRALINK) {
                    FieldSubscreen *subscreen = Field_GetSubscreen(retire->field);
                    FieldSubscreen_RequestChange(subscreen, retire->screenId);
                } else {
                    FieldSubscreen_RequestChange(Field_GetSubscreen(retire->field), FIELD_SUBSCREEN_ID_DEFAULT);
                }
                result = FIELD_APP_RESULT_SCRIPT;
            } else {
                FieldSubscreen_RequestChange(Field_GetSubscreen(retire->field), FIELD_SUBSCREEN_ID_FIELD_MENU);
                result = FIELD_APP_RESULT_RETURN;
            }
            *retire->result = result;
            (*state)++;
        }
        break;
    case RETIRE_EVENT_WAIT_SUBSCREEN:
        if (FieldSubscreen_IsReady(Field_GetSubscreen(retire->field)) == TRUE) {
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

InfDungeonRetire *InfDungeonRetire_Create(FieldSubscreen *subscreen, GameSystem *gsys, HeapID heapId) {
    InfDungeonRetire *work = GFL_HeapAllocate(heapId, sizeof(InfDungeonRetire), TRUE, "inf_dungeon_retire.c", 202);

    work->gsys = gsys;
    work->comm = GSYS_GetGameCommSystem(gsys);
    work->subscreen = subscreen;
    InfDungeonRetire_Init(work, heapId);
    InfDungeonRetire_Update(work);
    return work;
}

void InfDungeonRetire_Update(InfDungeonRetire *work) {
    switch (work->state) {
    case RETIRE_MENU_SETUP:
        InfDungeonRetire_PrintMessage(work, work->window, 0);
        InfDungeonRetire_CreateMenu(work, work->heapId);
        work->state++;
        break;
    case RETIRE_MENU_WAIT_WIPE:
        if (GFL_WipeIsFinished() == TRUE) {
            work->state++;
        }
        break;
    case RETIRE_MENU_WAIT_SELECTION:
        if (InfDungeonRetire_IsFlashFinished(work)) {
            work->state++;
        }
        break;
    case RETIRE_MENU_RETURN:
        if (InfDungeonRetire_GetCursorPosition(work) == RETIRE_CHOICE_YES) {
            FieldSubscreen_ResumeField(work->subscreen, work->heapId);
            FieldSubscreen_SaveReturnSubscreen(work->subscreen, RETIRE_SUBSCREEN_RETURN);
        } else {
            FieldSubscreen_SaveReturnSubscreen(work->subscreen, RETIRE_SUBSCREEN_CANCEL);
        }
        InfDungeonRetire_FreeMenu(work);
        break;
    }
    InfDungeonRetire_UpdateMenu(work);
    PrintQueue_Main(work->printQueue);
}

void InfDungeonRetire_Free(InfDungeonRetire *work) {
    InfDungeonRetire_Exit(work);
    GFL_HeapFree(work);
}

static void InfDungeonRetire_Init(InfDungeonRetire *work, HeapID heapId) {
    work->font = GFL_FontCreate(0x17, 0, 0, FALSE, heapId);
    GFL_TextRndResetColorIndexLUT();
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_INFINITY_DUNGEON_RETIRE, heapId);
    work->printQueue = PrintQueue_CreateDefault(heapId);
    InfDungeonRetire_InitBGs(work, heapId);
    InfDungeonRetire_InitMenuResource(work, heapId);
    InfDungeonRetire_InitWindow(work, heapId);
    GFL_NetSetIconScreen(FALSE, heapId);
    FieldSubscreen_LoadBackdrop(work->subscreen, heapId);
}

static void InfDungeonRetire_InitBGs(InfDungeonRetire *work, HeapID heapId) {
    int bg;
    ArcTool *arc;
    u32 gender;
    static const u32 sPlayerPaletteFiles[2] = { 0, 1 };
    static const BGSetup sMessageBGSetup = {
        0,
        0,
        0x800,
        0,
        BGRES_256x256,
        GX_BG_COLORMODE_16,
        GX_BG_SCRBASE(0x7800),
        GX_BG_CHARBASE(0),
        0x6800,
        GX_BG_EXTPLTT_01,
        3,
        GX_BG_AREAOVER_XLU,
        FALSE,
    };
    static const BGSetup sMenuBGSetup = {
        0,
        0,
        0x800,
        0,
        BGRES_256x256,
        GX_BG_COLORMODE_16,
        GX_BG_SCRBASE(0x7000),
        GX_BG_CHARBASE(0),
        0x6800,
        GX_BG_EXTPLTT_01,
        2,
        GX_BG_AREAOVER_XLU,
        FALSE,
    };
    static const BGSetup sFrameBGSetup = {
        0,
        0,
        0x800,
        0,
        BGRES_256x256,
        GX_BG_COLORMODE_16,
        GX_BG_SCRBASE(0x6800),
        GX_BG_CHARBASE(0),
        0x6800,
        GX_BG_EXTPLTT_01,
        2,
        GX_BG_AREAOVER_XLU,
        FALSE,
    };

    for (bg = 4; bg <= 7; bg++) {
        GFL_BGSystemSetBGEnabled(bg, FALSE);
    }
    GFL_BGSystemCreateBG(6, &sMessageBGSetup, BGMODE_TEXT);
    GFL_BGSystemClearScript(6);
    GFL_BGSystemLoadScript(6);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemCreateBG(5, &sMenuBGSetup, BGMODE_TEXT);
    GFL_BGSystemClearScript(5);
    GFL_BGSystemLoadScript(5);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemCreateBG(4, &sFrameBGSetup, BGMODE_TEXT);
    GFL_BGSystemClearScript(4);
    GFL_BGSystemLoadScript(4);
    GFL_BGSystemSetBGEnabled(4, TRUE);

    arc = GFL_ArcSystemCreateFileHandle(0x11f, heapId);
    gender = getTrainerGender(GetGameDataPlayerInfo(GSYS_GetGameData(work->gsys)));
    GFL_G2DIOLoadArcNCLRDefault(arc, sPlayerPaletteFiles[gender & 1], 4, 0, 0x20, heapId);
    work->charOffset = GFL_BGSystemLoadArcNCGRDynamic(arc, 2, 6, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 3, 6, 0, (u16)work->charOffset, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
}

static void InfDungeonRetire_InitWindow(InfDungeonRetire *work, HeapID heapId) {
    GFL_BGSystemLoadNCLRDefault(0x17, 5, 4, 0x20, 0x20, heapId);
    work->cursorImage = LoadCursorImageEndOfHeap(5, 2, 0, heapId);
    work->window = BmpWindow_CreateDynamic(5, 1, 1, 30, 7, 1, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->window), 15);
    BmpWindow_FlushChar(work->window);
    BmpWindow_FlushMap(work->window);
}

static void InfDungeonRetire_InitMenuResource(InfDungeonRetire *work, HeapID heapId) {
    work->menuResource = AppTaskMenuResource_Create(4, 3, work->font, work->printQueue, heapId);
}

static void InfDungeonRetire_PrintMessage(InfDungeonRetire *work, BmpWindow *window, u32 messageId) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);

    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 0, 0, str, work->font);
    BmpWindow_DrawFrameEndOfHeap(window, 0, work->cursorImage, 2);
    BmpWindow_FlushChar(window);
    GFL_StringBufFree(str);
}

static void InfDungeonRetire_CreateMenu(InfDungeonRetire *work, u32 heapId) {
    sMenuInit.heapId = heapId;
    sMenuItems[RETIRE_CHOICE_YES].str = GFL_MessageDataLoadStringBufferNew(work->messageData, 1);
    sMenuItems[RETIRE_CHOICE_NUMBER].str = GFL_MessageDataLoadStringBufferNew(work->messageData, 2);
    work->menu = AppTaskMenu_CreateFastFlash(&sMenuInit, work->menuResource);
    AppTaskMenu_SetLocked(work->menu, FALSE);
    GFL_StringBufFree(sMenuItems[RETIRE_CHOICE_YES].str);
    GFL_StringBufFree(sMenuItems[RETIRE_CHOICE_NUMBER].str);
}

static void InfDungeonRetire_UpdateMenu(InfDungeonRetire *work) {
    if (work->menu != NULL) {
        AppTaskMenu_Update(work->menu);
    }
}

static u32 InfDungeonRetire_GetCursorPosition(InfDungeonRetire *work) {
    if (work->menu != NULL) {
        return AppTaskMenu_GetCursorPosition(work->menu);
    }
    return 0;
}

static BOOL InfDungeonRetire_IsFlashFinished(InfDungeonRetire *work) {
    return AppTaskMenu_IsFlashFinished(work->menu);
}

static void InfDungeonRetire_Exit(InfDungeonRetire *work) {
    InfDungeonRetire_FreeWindow(work);
    InfDungeonRetire_FreeMenuResource(work);
    InfDungeonRetire_FreeBGs(work);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
}

static void InfDungeonRetire_FreeWindow(InfDungeonRetire *work) {
    BmpWindow_Free(work->window);
    FreeCursorImageEndOfHeap(5, work->cursorImage);
}

static void InfDungeonRetire_FreeMenu(InfDungeonRetire *work) {
    if (work->menu != NULL) {
        AppTaskMenu_Free(work->menu);
        work->menu = NULL;
    }
}

static void InfDungeonRetire_FreeMenuResource(InfDungeonRetire *work) {
    AppTaskMenuResource_Free(work->menuResource);
}

static void InfDungeonRetire_FreeBGs(InfDungeonRetire *work) {
    GFL_BGSystemFreeCharMemory(6, (u16)work->charOffset, (u16)(work->charOffset >> 16));
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemSetBGEnabled(6, FALSE);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemSetBGEnabled(4, FALSE);
}
