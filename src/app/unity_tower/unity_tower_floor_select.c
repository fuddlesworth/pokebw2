// The ROM names this file un_select.c.
#include "types.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_print_message.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "app/unity_tower/unity_tower_floor_select.h"
#include "app/unity_tower/unity_tower_floor_select_graphic.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_brightness.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "text/system/unity_tower_floor_select.h"

// The Unity Tower's floor select, named after the ROM's "un_select.c": a list of the tower's floors, one for each
// country, that scrolls beside a picture of the tower. Only the floors of countries whose visitors the player has met
// can be chosen. The names are ours

// The floors of the list, from the top floor down to floor 2, one for each country of sUnityTowerFloorSelectCountries
#define UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT 130
#define UNITY_TOWER_FLOOR_SELECT_TOP_FLOOR (UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT + 1)
// The floor of an item of the list
#define UNITY_TOWER_FLOOR_SELECT_FLOOR(index) (UNITY_TOWER_FLOOR_SELECT_TOP_FLOOR - (index))

// The rows of the list, and the marks of a visitor's floor on each, one for each of the two BGs the rows scroll on
#define UNITY_TOWER_FLOOR_SELECT_LIST_ROWS 4
#define UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT 7

// The cell actors
enum {
    // The list's place on the picture of the tower
    UNITY_TOWER_FLOOR_SELECT_ACTOR_CURSOR = 0,
    // The floors of the latest visitors on the picture of the tower
    UNITY_TOWER_FLOOR_SELECT_ACTOR_VISITOR = UNITY_TOWER_FLOOR_SELECT_ACTOR_CURSOR + 1,
    // The marks of the visitors' floors in the list's rows, on its first BG and on its second
    UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK = UNITY_TOWER_FLOOR_SELECT_ACTOR_VISITOR + UNITY_TOWER_VISITOR_MAX,
    UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK_2 = UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK +
        UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT,
    // The scroll bar
    UNITY_TOWER_FLOOR_SELECT_ACTOR_BAR = UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK_2 +
        UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT,
    UNITY_TOWER_FLOOR_SELECT_ACTOR_COUNT,
};

// The OBJ resources
enum {
    UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS,
    UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT,
    UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS,
    UNITY_TOWER_FLOOR_SELECT_RESOURCE_COUNT,
};

#define UNITY_TOWER_FLOOR_SELECT_RESOURCE_NONE 0xffffffff
// A visitor whose country has no floor
#define UNITY_TOWER_FLOOR_SELECT_NO_FLOOR 0xffff

// The steps of the scene: the list, the question whether to go to the floor chosen, and the message that the floor
// chosen is the current one
enum {
    UNITY_TOWER_FLOOR_SELECT_STEP_LIST,
    UNITY_TOWER_FLOOR_SELECT_STEP_CONFIRM,
    UNITY_TOWER_FLOOR_SELECT_STEP_SAME_FLOOR,
    UNITY_TOWER_FLOOR_SELECT_STEP_COUNT,
};

// What UnityTowerFloorSelect_SetResult sets
enum {
    UNITY_TOWER_FLOOR_SELECT_RESULT_SELECTED,
    UNITY_TOWER_FLOOR_SELECT_RESULT_CANCEL,
};

// The messages, the windows they are printed in, and the names of the countries of the list
typedef struct {
    HeapID heapId;
    TCBExManager *tcbManager;
    MessageData *messageData;
    Font *font;
    PrintQueue *printQueue;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    StringBuf *expanded;
    PrintStream *stream;
    BmpWindow *messageWindow;
    BmpWindow *titleWindow;
    StringBuf *names[UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT];
} UnityTowerFloorSelectMessage;

typedef struct {
    HeapID heapId;
    UnityTowerFloorSelectGraphic *graphic;
    TouchBar *touchBar;
    u32 unk0C;
    u32 unk10;
    u32 unk14;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    UnityTowerFloorSelectParam *param;
    UIScene *scene;
    UnityTowerFloorSelectMessage *msg;
    FrameList *list;
    // The item chosen
    int selected;
    // For each item, whether a visitor from its country has come
    BOOL visited[UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT];
    TCB *hblankTask;
    CellActor *actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_COUNT];
    u32 res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_COUNT];
    // The item of each visitor's country, or UNITY_TOWER_FLOOR_SELECT_NO_FLOOR
    u32 visitorFloors[UNITY_TOWER_VISITOR_MAX];
    // L or R was pressed, which scrolls by a page, so the marks of the rows are hidden before they are printed again
    BOOL pageScrolled;
} UnityTowerFloorSelectWork;

// What an actor is created from: where it starts, its resources and its surface
typedef struct {
    CellActorSetup setup;
    u32 chars;
    u32 palette;
    u32 cells;
    u16 unk14;
    u16 surface;
} UnityTowerFloorSelectActorTemplate;

static BOOL UnityTowerFloorSelect_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL UnityTowerFloorSelect_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL UnityTowerFloorSelect_Main(GameProc *proc, u32 *state, void *param, void *work);
static void UnityTowerFloorSelect_LoadBG(UnityTowerFloorSelectWork *work, HeapID heapId);
static TouchBar *UnityTowerFloorSelect_CreateTouchBar(CellActorUnit *unit, HeapID heapId);
static void UnityTowerFloorSelect_FreeTouchBar(TouchBar *touchBar);
static void UnityTowerFloorSelect_UpdateTouchBar(TouchBar *touchBar);
static AppTaskMenu *UnityTowerFloorSelect_CreateYesNumber(AppTaskMenuResource *res, MessageData *messageData,
                                                          HeapID heapId);
static void UnityTowerFloorSelect_FreeMenu(AppTaskMenu *menu);
static void UnityTowerFloorSelect_UpdateMenu(AppTaskMenu *menu);
static void UnityTowerFloorSelect_StartDim(void);
static void UnityTowerFloorSelect_StartUndim(void);
static UnityTowerFloorSelectMessage *UnityTowerFloorSelectMessage_Create(HeapID heapId);
static void UnityTowerFloorSelectMessage_Free(UnityTowerFloorSelectMessage *msg);
static void UnityTowerFloorSelectMessage_Update(UnityTowerFloorSelectMessage *msg);
static void UnityTowerFloorSelectMessage_PrintItem(UnityTowerFloorSelectMessage *msg, PrintWindow *window,
                                                   PrintQueue *queue, Font *font, u32 index);
static void UnityTowerFloorSelectMessage_Print(UnityTowerFloorSelectMessage *msg, u32 messageId);
static BOOL UnityTowerFloorSelectMessage_Wait(UnityTowerFloorSelectMessage *msg);
static void UnityTowerFloorSelectMessage_ClearFrame(UnityTowerFloorSelectMessage *msg);
static Font *UnityTowerFloorSelectMessage_GetFont(UnityTowerFloorSelectMessage *msg);
static PrintQueue *UnityTowerFloorSelectMessage_GetPrintQueue(UnityTowerFloorSelectMessage *msg);
static MessageData *UnityTowerFloorSelectMessage_GetMessageData(UnityTowerFloorSelectMessage *msg);
static void UnityTowerFloorSelect_PrintItem(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void UnityTowerFloorSelect_SelectItem(void *work, u32 index, BOOL moved);
static void UnityTowerFloorSelect_ScrollList(void *work, s16 delta);
static void UnityTowerFloorSelect_CreateList(UnityTowerFloorSelectWork *work);
static void UnityTowerFloorSelect_FreeList(UnityTowerFloorSelectWork *work);
static UnityTowerFloorSelectWork *UnityTowerFloorSelect_Setup(GameProc *proc, UnityTowerFloorSelectParam *param);
static void UnityTowerFloorSelect_SetResult(UnityTowerFloorSelectWork *work, u32 result);
static BOOL UnityTowerFloorSelect_ListBegin(UIScene *scene, void *param);
static BOOL UnityTowerFloorSelect_ListRun(UIScene *scene, void *param);
static BOOL UnityTowerFloorSelect_ListEnd(UIScene *scene, void *param);
static BOOL UnityTowerFloorSelect_ConfirmBegin(UIScene *scene, void *param);
static BOOL UnityTowerFloorSelect_ConfirmRun(UIScene *scene, void *param);
static BOOL UnityTowerFloorSelect_ConfirmEnd(UIScene *scene, void *param);
static BOOL UnityTowerFloorSelect_SameFloorBegin(UIScene *scene, void *param);
static BOOL UnityTowerFloorSelect_SameFloorRun(UIScene *scene, void *param);
static BOOL UnityTowerFloorSelect_SameFloorEnd(UIScene *scene, void *param);
static void UnityTowerFloorSelect_HBlank(TCB *tcb, void *data);
static void UnityTowerFloorSelect_LoadObjResource(UnityTowerFloorSelectWork *work);
static void UnityTowerFloorSelect_FreeObjResource(UnityTowerFloorSelectWork *work);
static void UnityTowerFloorSelect_CreateActors(UnityTowerFloorSelectWork *work);
static void UnityTowerFloorSelect_FreeActors(UnityTowerFloorSelectWork *work);
static CellActor *UnityTowerFloorSelect_CreateActor(CellActorUnit *unit, UnityTowerFloorSelectActorTemplate *template);
static void UnityTowerFloorSelect_HideRowMarks(UnityTowerFloorSelectWork *work);
static void UnityTowerFloorSelect_ScrollRowMarks(UnityTowerFloorSelectWork *work, int delta);
static void UnityTowerFloorSelect_PlaceVisitors(UnityTowerFloorSelectWork *work);
static void UnityTowerFloorSelect_SetBarPosition(UnityTowerFloorSelectWork *work, int pos);
static void UnityTowerFloorSelect_SetCursorPosition(UnityTowerFloorSelectWork *work, int y);
static void UnityTowerFloorSelect_ShowRowMark(UnityTowerFloorSelectWork *work, BOOL firstBG, int y);
static BOOL UnityTowerFloorSelect_ShowActor(CellActor **actors, int index, u16 surface, int y);
static BOOL UnityTowerFloorSelect_IsVisitorFloor(UnityTowerFloorSelectWork *work, u32 index);
static u32 UnityTowerFloorSelect_FindCountry(u32 country);

// The rows of the list, the scroll bar and the buttons that scroll by a page
static const FrameListTouch sUnityTowerFloorSelectListTouch[] = {
    { { 0, 39, 84, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },   { { 40, 79, 84, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 80, 119, 84, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE }, { { 120, 159, 84, 231 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 8, 160, 240, 255 }, FRAMELIST_TOUCH_BAR },         { { 168, 191, 16, 39 }, FRAMELIST_TOUCH_PAGE_UP },
    { { 168, 191, 80, 103 }, FRAMELIST_TOUCH_PAGE_DOWN },  { { TOUCH_RECT_END } },
};

static const FrameListCallbacks sUnityTowerFloorSelectListCallbacks = {
    UnityTowerFloorSelect_PrintItem,
    UnityTowerFloorSelect_SelectItem,
    UnityTowerFloorSelect_ScrollList,
};

static const UISceneStep sUnityTowerFloorSelectSteps[UNITY_TOWER_FLOOR_SELECT_STEP_COUNT] = {
    { UnityTowerFloorSelect_ListBegin, NULL, UnityTowerFloorSelect_ListRun, NULL, UnityTowerFloorSelect_ListEnd },
    { UnityTowerFloorSelect_ConfirmBegin, NULL, UnityTowerFloorSelect_ConfirmRun, NULL,
      UnityTowerFloorSelect_ConfirmEnd },
    { UnityTowerFloorSelect_SameFloorBegin, NULL, UnityTowerFloorSelect_SameFloorRun, NULL,
      UnityTowerFloorSelect_SameFloorEnd },
};

const GameProcFunctions UNITY_TOWER_FLOOR_SELECT_PROC_FUNCTIONS = {
    UnityTowerFloorSelect_Init,
    UnityTowerFloorSelect_Main,
    UnityTowerFloorSelect_Exit,
};

// The country of each floor, from the top floor down
static const u32 sUnityTowerFloorSelectCountries[UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT] = {
    1,   2,   3,   6,   8,   9,   12,  13,  15,  16,  17,  18,  20,  21,  22,  23,  25,  27,  28,  29,  31,  33,
    34,  35,  36,  40,  42,  43,  45,  47,  48,  49,  51,  53,  54,  58,  60,  61,  62,  63,  64,  71,  72,  73,
    74,  76,  79,  80,  81,  82,  83,  84,  85,  87,  88,  90,  91,  92,  93,  94,  95,  96,  98,  99,  101, 102,
    103, 105, 106, 109, 111, 115, 117, 118, 121, 125, 128, 130, 132, 134, 138, 139, 141, 145, 147, 148, 149, 150,
    151, 155, 156, 157, 160, 161, 163, 164, 166, 167, 173, 174, 181, 185, 186, 188, 189, 190, 191, 194, 170, 195,
    196, 198, 199, 200, 201, 203, 219, 205, 206, 210, 211, 215, 217, 218, 220, 221, 222, 224, 226, 227,
};

static FrameListSetup sUnityTowerFloorSelectListSetup = {
    { 2, 6, 8, 0, 22, 5, 1, 0, 20, 5, 1, 40, 20, 10, 8, 5, 4, 3, 16, 0 },
    UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT,
    2,
    0,
    UNITY_TOWER_FLOOR_SELECT_LIST_ROWS,
    0,
    sUnityTowerFloorSelectListTouch,
    &sUnityTowerFloorSelectListCallbacks,
    NULL,
};

enum {
    INIT_STEP_SETUP = 0,
    INIT_STEP_DRAW,
};

static BOOL UnityTowerFloorSelect_Init(GameProc *proc, u32 *state, void *param, void *data) {
    UnityTowerFloorSelectWork *work;

    switch (*state) {
    case INIT_STEP_SETUP:
        UnityTowerFloorSelect_Setup(proc, param);
        (*state)++;
        break;
    case INIT_STEP_DRAW:
        work = data;
        if (!FrameList_Draw(work->list)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

enum {
    EXIT_STEP_FADE = 0,
    EXIT_STEP_FADE_WAIT,
    EXIT_STEP_FREE,
};

static BOOL UnityTowerFloorSelect_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    UnityTowerFloorSelectWork *work = data;
    HeapID heapId;

    switch (*state) {
    case EXIT_STEP_FADE:
        GFL_FadeSet(3, 0, 16, 1);
        (*state)++;
        break;
    case EXIT_STEP_FADE_WAIT:
        if (GFL_FadeIsRunning() != TRUE) {
            (*state)++;
        }
        break;
    case EXIT_STEP_FREE:
        GFL_TCBRemove(work->hblankTask);
        G2_BlendNone();
        G2S_BlendNone();
        UnityTowerFloorSelect_FreeList(work);
        UIScene_Free(work->scene);
        UnityTowerFloorSelectMessage_Free(work->msg);
        UnityTowerFloorSelect_FreeActors(work);
        UnityTowerFloorSelect_FreeObjResource(work);
        AppTaskMenuResource_Free(work->menuResource);
        UnityTowerFloorSelect_FreeTouchBar(work->touchBar);
        UnityTowerFloorSelectGraphic_Free(work->graphic);
        heapId = work->heapId;
        GFL_ProcReleaseSubsystem(proc);
        GFL_HeapDelete(heapId);
        GFL_OvlUnload(OVERLAY_APP_UI);
        return TRUE;
    }
    return FALSE;
}

enum {
    MAIN_STEP_FADE_IN = 0,
    MAIN_STEP_FADE_WAIT,
    MAIN_STEP_SCENE,
};

static BOOL UnityTowerFloorSelect_Main(GameProc *proc, u32 *state, void *param, void *data) {
    UnityTowerFloorSelectWork *work = data;
    BOOL end = FALSE;

    switch (*state) {
    case MAIN_STEP_FADE_IN:
        GFL_FadeSet(3, 16, 0, 1);
        (*state)++;
        break;
    case MAIN_STEP_FADE_WAIT:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case MAIN_STEP_SCENE:
        if (UIScene_Main(work->scene)) {
            end = TRUE;
        }
        break;
    }
    UnityTowerFloorSelectMessage_Update(work->msg);
    UnityTowerFloorSelectGraphic_Update(work->graphic);
    return end ? TRUE : FALSE;
}

// Loads the BGs, and blanks the floors on the picture of the tower whose countries no visitor has come from
static void UnityTowerFloorSelect_LoadBG(UnityTowerFloorSelectWork *work, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_UN_SELECT, heapId);
    NNSG2dCharacterData *lowerChars;
    NNSG2dCharacterData *upperChars;
    void *lowerData;
    void *upperData;
    int i;

    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 0, 0, 7 * 0x20, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 4, 0, 7 * 0x20, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 12, 4, 0, 0x200, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 6, 7, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 13, 4, 0, 0, FALSE, heapId);
    upperData = GFL_G2DIOReadBGNCGRArc(arc, 0, FALSE, &upperChars, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 5, 3, 0, 0, FALSE, heapId);
    lowerData = GFL_G2DIOReadBGNCGRArc(arc, 0, FALSE, &lowerChars, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, 2, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, 6, 0, 0, FALSE, heapId);
    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT; i++) {
        // Each floor is two rows of pixels, four floors to a tile
        int floor = UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT - 1 - i;
        u8 *chars = i < 50 ? upperChars->pRawData : lowerChars->pRawData;

        if (!work->visited[i]) {
            u8 tile = floor / 4;
            u8 row = (3 - floor % 4) * 2;
            u8 offset = row * 4;
            int pos = tile * 0x20 + 0x20 + offset;

            chars[pos] = 0xff;
            chars[pos + 1] = 0xff;
            chars[pos + 2] = 0xff;
            chars[pos + 3] = 0xff;
            chars[pos + 4] = 0xff;
            chars[pos + 5] = 0xff;
            chars[pos + 6] = 0xff;
            chars[pos + 7] = 0xff;
        }
    }
    GFL_BGSystemLoadChar(7, upperChars->pRawData, upperChars->szByte, 0);
    GFL_HeapFree(upperData);
    GFL_BGSystemLoadChar(3, lowerChars->pRawData, lowerChars->szByte, 0);
    GFL_HeapFree(lowerData);
    GFL_ArcToolFree(arc);
}

static TouchBar *UnityTowerFloorSelect_CreateTouchBar(CellActorUnit *unit, HeapID heapId) {
    TouchBarItem items[] = {
        { TOUCHBAR_ICON_RETURN, { 232, 168 } },
        { TOUCHBAR_ICON_LEFT, { 16, 168 } },
        { TOUCHBAR_ICON_RIGHT, { 80, 168 } },
    };
    TouchBarSetup setup;
    TouchBar *touchBar;

    MI_CpuFill8(&setup, 0, sizeof(TouchBarSetup));
    setup.items = items;
    setup.count = NELEMS(items);
    setup.unit = unit;
    setup.bg = 1;
    setup.bgPalette = 13;
    setup.objPalette = 0;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    touchBar = TouchBar_Create(&setup, heapId);
    TouchBar_SetBgPriority(touchBar, 1);
    TouchBar_SetIconSe(touchBar, TOUCHBAR_ICON_LEFT, 0);
    TouchBar_SetIconSe(touchBar, TOUCHBAR_ICON_RIGHT, 0);
    return touchBar;
}

static void UnityTowerFloorSelect_FreeTouchBar(TouchBar *touchBar) {
    TouchBar_Free(touchBar);
}

static void UnityTowerFloorSelect_UpdateTouchBar(TouchBar *touchBar) {
    TouchBar_Main(touchBar);
}

static AppTaskMenu *UnityTowerFloorSelect_CreateYesNumber(AppTaskMenuResource *res, MessageData *messageData,
                                                          HeapID heapId) {
    AppTaskMenuInit init;
    AppTaskMenuItem items[2];
    AppTaskMenu *menu;
    u32 i;

    for (i = 0; i < 2; i++) {
        items[i].str = GFL_MessageDataLoadStringBufferNew(messageData, UnityTowerFloorSelect_Text_Yes + i);
        items[i].color = PRINT_COLOR(14, 15, 3);
        items[i].type = 0;
    }
    init.heapId = heapId;
    init.itemCount = 2;
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 18;
    init.width = 13;
    init.height = 3;
    menu = AppTaskMenu_Create(&init, res);
    for (i = 0; i < 2; i++) {
        GFL_StringBufFree(items[i].str);
    }
    return menu;
}

static void UnityTowerFloorSelect_FreeMenu(AppTaskMenu *menu) {
    AppTaskMenu_Free(menu);
}

static void UnityTowerFloorSelect_UpdateMenu(AppTaskMenu *menu) {
    AppTaskMenu_Update(menu);
}

// Darkens the lower screen's BGs behind the message, and brightens them again
static void UnityTowerFloorSelect_StartDim(void) {
    BrightnessController_Reset(1);
    BrightnessController_StartTransition(
        8, -8, 0, GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD, 1);
}

static void UnityTowerFloorSelect_StartUndim(void) {
    BrightnessController_Reset(1);
    BrightnessController_StartTransition(
        8, 0, -8, GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD, 1);
}

static UnityTowerFloorSelectMessage *UnityTowerFloorSelectMessage_Create(HeapID heapId) {
    static const u8 backColor = 15;
    UnityTowerFloorSelectMessage *msg =
        GFL_HeapAllocate(heapId, sizeof(UnityTowerFloorSelectMessage), TRUE, "un_select.c", 972);
    BmpWindow *window;

    msg->heapId = heapId;
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 14 * 0x20, 0x20, heapId);
    LoadSystemMessageBox(0, 1, 15, 0, heapId);
    msg->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    msg->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_UNITY_TOWER_FLOOR_SELECT, heapId);
    msg->printQueue = PrintQueue_CreateDefault(heapId);
    msg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    msg->stringBuffer = GFL_StringBufCreate(1600, heapId);
    msg->expanded = GFL_StringBufCreate(1600, heapId);
    msg->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 1, 0);
    msg->messageWindow = BmpWindow_CreateDynamic(0, 1, 19, 30, 4, 14, TRUE);
    window = msg->titleWindow = BmpWindow_CreateDynamic(4, 1, 1, 30, 2, 6, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(window), backColor);
    GFL_TextRndUpdateColorIndexLUT(1, 2, backColor);
    GFL_MessageDataLoadStringBuffer(msg->messageData, UnityTowerFloorSelect_Text_PleaseSelectFloor, msg->stringBuffer);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(window), 4, 0, msg->stringBuffer, msg->font);
    BmpWindow_Transfer(window);
    return msg;
}

static void UnityTowerFloorSelectMessage_Free(UnityTowerFloorSelectMessage *msg) {
    if (msg->stream != NULL) {
        PrintStream_Delete(msg->stream);
        msg->stream = NULL;
    }
    BmpWindow_Free(msg->titleWindow);
    BmpWindow_Free(msg->messageWindow);
    GFL_StringBufFree(msg->stringBuffer);
    GFL_StringBufFree(msg->expanded);
    GFL_MessageDataFree(msg->messageData);
    PrintQueue_Free(msg->printQueue);
    GFL_FontFree(msg->font);
    GFL_TCBExManagerFree(msg->tcbManager);
    GFL_WordSetSystemFree(msg->wordSet);
    GFL_HeapFree(msg);
}

static void UnityTowerFloorSelectMessage_Update(UnityTowerFloorSelectMessage *msg) {
    PrintQueue_Main(msg->printQueue);
    GFL_TCBExManagerUpdate(msg->tcbManager);
}

// Prints a row of the list: its floor, and the name of its country, in one line or two
static void UnityTowerFloorSelectMessage_PrintItem(UnityTowerFloorSelectMessage *msg, PrintWindow *window,
                                                   PrintQueue *queue, Font *font, u32 index) {
    int pos = index;
    u32 y = 12;
    u32 floor = UNITY_TOWER_FLOOR_SELECT_FLOOR(pos);

    GFL_MessageDataLoadStringBuffer(msg->messageData,
                                    floor == 2 ? UnityTowerFloorSelect_Text_F_2 : UnityTowerFloorSelect_Text_F,
                                    msg->stringBuffer);
    WordSetNumber(msg->wordSet, 2, floor, 3, 0, TRUE);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->expanded, msg->stringBuffer);
    PrintStringAligned(window, queue, 0, 12, msg->expanded, font, PRINT_COLOR(14, 15, 0), PRINT_ALIGN_LEFT);
    if (GFL_FontGetLineCount(msg->names[pos]) > 1) {
        y = 4;
    }
    PrintStringAligned(window, queue, 30, y, msg->names[pos], font, PRINT_COLOR(14, 15, 0), PRINT_ALIGN_LEFT);
}

static void UnityTowerFloorSelectMessage_Print(UnityTowerFloorSelectMessage *msg, u32 messageId) {
    static const u8 backColor = 15;
    s32 wait = TextSpeed_GetCurrentWait();
    BmpWindow *window = msg->messageWindow;

    GFL_BitmapFill(BmpWindow_GetBitmap(window), backColor);
    GFL_TextRndUpdateColorIndexLUT(1, 2, backColor);
    GFL_MessageDataLoadStringBuffer(msg->messageData, messageId, msg->stringBuffer);
    GFL_WordSetFormatStringBuffer(msg->wordSet, msg->expanded, msg->stringBuffer);
    msg->stream =
        PrintStream_Create(window, 4, 0, msg->expanded, msg->font, wait, msg->tcbManager, 0xffff, msg->heapId, 15);
    BmpWindow_DrawFrame(msg->messageWindow, 2, 1, 15);
    BmpWindow_Transfer(window);
}

// Whether the message has been printed and the player has gone on
static BOOL UnityTowerFloorSelectMessage_Wait(UnityTowerFloorSelectMessage *msg) {
    if (msg->stream != NULL) {
        switch (PrintStream_GetState(msg->stream)) {
        case PRINT_STREAM_DONE:
            PrintStream_Delete(msg->stream);
            msg->stream = NULL;
            return TRUE;
        case PRINT_STREAM_PAUSED:
            if (GCTX_HIDGetPressedKeys() == PAD_BUTTON_A || GCTX_HIDGetPressedKeys() == PAD_BUTTON_B ||
                GFL_HIDIsTouchPressed()) {
                PrintStream_Continue(msg->stream);
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            break;
        case PRINT_STREAM_RUNNING:
            if ((GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchHeld()) {
                PrintStream_SkipWait(msg->stream, 0);
            }
            break;
        }
        return FALSE;
    }
    return FALSE;
}

static void UnityTowerFloorSelectMessage_ClearFrame(UnityTowerFloorSelectMessage *msg) {
    BmpWindow_ClearFrame(msg->messageWindow, TRUE);
}

static Font *UnityTowerFloorSelectMessage_GetFont(UnityTowerFloorSelectMessage *msg) {
    return msg->font;
}

static PrintQueue *UnityTowerFloorSelectMessage_GetPrintQueue(UnityTowerFloorSelectMessage *msg) {
    return msg->printQueue;
}

static MessageData *UnityTowerFloorSelectMessage_GetMessageData(UnityTowerFloorSelectMessage *msg) {
    return msg->messageData;
}

static void UnityTowerFloorSelect_PrintItem(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    UnityTowerFloorSelectWork *work = data;
    PrintQueue *queue;

    UnityTowerFloorSelect_HideRowMarks(work);
    FrameList_GetValue(work->list, index);
    queue = FrameList_GetPrintQueue(work->list);
    UnityTowerFloorSelectMessage_PrintItem(work->msg, window, queue, UnityTowerFloorSelectMessage_GetFont(work->msg),
                                           index);
    if (UnityTowerFloorSelect_IsVisitorFloor(work, index)) {
        UnityTowerFloorSelect_ShowRowMark(work, firstBG, y + 20);
    }
}

static void UnityTowerFloorSelect_SelectItem(void *data, u32 index, BOOL moved) {
    UnityTowerFloorSelectWork *work = data;
    s16 pos = FrameList_GetBarPosition(work->list);

    UnityTowerFloorSelect_SetBarPosition(work, pos);
    UnityTowerFloorSelect_SetCursorPosition(
        work, (FrameList_GetSelected(work->list) - FrameList_GetCursor(work->list)) * 2 + 92);
}

static void UnityTowerFloorSelect_ScrollList(void *data, s16 delta) {
    UnityTowerFloorSelectWork *work = data;
    s16 pos;

    UnityTowerFloorSelect_ScrollRowMarks(work, -delta);
    pos = FrameList_GetBarPosition(work->list);
    UnityTowerFloorSelect_SetBarPosition(work, pos);
    UnityTowerFloorSelect_SetCursorPosition(
        work, (FrameList_GetSelected(work->list) - FrameList_GetCursor(work->list)) * 2 + 92);
}

// Creates the list with the floor the player is on at its top, or the floor above floor 2 when they are on the ground
// floor
static void UnityTowerFloorSelect_CreateList(UnityTowerFloorSelectWork *work) {
    int i;
    int floor;
    ArcTool *arc;
    MessageData *messageData;

    sUnityTowerFloorSelectListSetup.work = work;
    floor = work->param->floor;
    if (floor <= 1) {
        floor = 2;
    }
    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT; i++) {
        if (UNITY_TOWER_FLOOR_SELECT_FLOOR(i) == floor) {
            if (i > UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT - UNITY_TOWER_FLOOR_SELECT_LIST_ROWS) {
                sUnityTowerFloorSelectListSetup.cursorPos =
                    i - (UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT - UNITY_TOWER_FLOOR_SELECT_LIST_ROWS);
                sUnityTowerFloorSelectListSetup.scroll = i - sUnityTowerFloorSelectListSetup.cursorPos;
            } else {
                sUnityTowerFloorSelectListSetup.scroll = i;
            }
        }
    }
    work->list = FrameList_Create(&sUnityTowerFloorSelectListSetup, work->heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_UN_SELECT, work->heapId);
    FrameList_LoadScreen(work->list, arc, 3, FALSE, 0);
    FrameList_LoadScreen(work->list, arc, 4, FALSE, 1);
    FrameList_LoadCursorPalette(work->list, arc, 1, 2, 3);
    GFL_ArcToolFree(arc);
    messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_UNITY_TOWER_FLOOR_SELECT, work->heapId);
    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT; i++) {
        u32 type = 1;

        if (work->visited[i] == TRUE) {
            type = 0;
        }
        FrameList_AddItem(work->list, type, i);
        if (type == 0) {
            work->msg->names[i] = GFL_MessageDataLoadStringBufferNew(messageData, sUnityTowerFloorSelectCountries[i]);
        } else {
            work->msg->names[i] = GFL_MessageDataLoadStringBufferNew(messageData, UnityTowerFloorSelect_Text_Empty_2);
        }
    }
    GFL_MessageDataFree(messageData);
}

static void UnityTowerFloorSelect_FreeList(UnityTowerFloorSelectWork *work) {
    int i;

    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT; i++) {
        GFL_StringBufFree(work->msg->names[i]);
    }
    FrameList_Free(work->list);
}

static UnityTowerFloorSelectWork *UnityTowerFloorSelect_Setup(GameProc *proc, UnityTowerFloorSelectParam *param) {
    UnityTowerFloorSelectWork *work;
    int i;
    Font *font;
    PrintQueue *queue;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_UNITY_TOWER_FLOOR_SELECT, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(UnityTowerFloorSelectWork), HEAPID_UNITY_TOWER_FLOOR_SELECT);
    MI_CpuFill8(work, 0, sizeof(UnityTowerFloorSelectWork));
    work->heapId = HEAPID_UNITY_TOWER_FLOOR_SELECT;
    work->param = param;
    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT; i++) {
        if (param->countryVisited[sUnityTowerFloorSelectCountries[i] - 1]) {
            work->visited[i] = TRUE;
        } else {
            work->visited[i] = FALSE;
        }
    }
    for (i = 0; i < UNITY_TOWER_VISITOR_MAX; i++) {
        work->visitorFloors[i] = param->visitorCountries[i] != 0
                                     ? UnityTowerFloorSelect_FindCountry(param->visitorCountries[i])
                                     : UNITY_TOWER_FLOOR_SELECT_NO_FLOOR;
    }
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    work->graphic = UnityTowerFloorSelectGraphic_Create(0, work->heapId);
    work->scene = UIScene_Create(work->heapId, sUnityTowerFloorSelectSteps, UNITY_TOWER_FLOOR_SELECT_STEP_COUNT,
                                 UNITY_TOWER_FLOOR_SELECT_STEP_LIST, work);
    UnityTowerFloorSelect_LoadBG(work, work->heapId);
    work->msg = UnityTowerFloorSelectMessage_Create(work->heapId);
    work->touchBar = UnityTowerFloorSelect_CreateTouchBar(UnityTowerFloorSelectGraphic_GetCellActorUnit(work->graphic),
                                                          work->heapId);
    font = UnityTowerFloorSelectMessage_GetFont(work->msg);
    queue = UnityTowerFloorSelectMessage_GetPrintQueue(work->msg);
    work->menuResource = AppTaskMenuResource_Create(1, 11, font, queue, work->heapId);
    UnityTowerFloorSelect_LoadObjResource(work);
    UnityTowerFloorSelect_CreateList(work);
    UnityTowerFloorSelect_CreateActors(work);
    UnityTowerFloorSelect_PlaceVisitors(work);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG3, 6, 10);
    work->hblankTask = GFL_HBlankTCBAdd(UnityTowerFloorSelect_HBlank, work, 0);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    return work;
}

static void UnityTowerFloorSelect_SetResult(UnityTowerFloorSelectWork *work, u32 result) {
    switch (result) {
    case UNITY_TOWER_FLOOR_SELECT_RESULT_SELECTED: {
        int selected = work->selected;

        work->param->selectedFloor = UNITY_TOWER_FLOOR_SELECT_FLOOR(selected);
        work->param->selectedCountry = sUnityTowerFloorSelectCountries[selected];
        work->param->selected = TRUE;
        break;
    }
    case UNITY_TOWER_FLOOR_SELECT_RESULT_CANCEL:
        work->param->selectedFloor = 0;
        work->param->selectedCountry = 0;
        work->param->selected = FALSE;
        break;
    }
}

static BOOL UnityTowerFloorSelect_ListBegin(UIScene *scene, void *param) {
    return TRUE;
}

static BOOL UnityTowerFloorSelect_ListRun(UIScene *scene, void *param) {
    UnityTowerFloorSelectWork *work = param;
    BOOL pageScrolled;
    int selected;
    u16 next;

    work->pageScrolled = FALSE;
    pageScrolled = FALSE;
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_L) {
        pageScrolled = TRUE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_R) {
        pageScrolled = TRUE;
    }
    if (pageScrolled) {
        work->pageScrolled = TRUE;
    }
    if (FrameList_Main(work->list) < UNITY_TOWER_FLOOR_SELECT_LIST_ROWS) {
        selected = FrameList_GetSelected(work->list);
        if (work->visited[selected] == TRUE) {
            work->selected = selected;
            FrameList_SetRowPalette(work->list, (u16)FrameList_GetCursor(work->list), 3);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            if (work->param->floor == UNITY_TOWER_FLOOR_SELECT_FLOOR(selected)) {
                next = UNITY_TOWER_FLOOR_SELECT_STEP_SAME_FLOOR;
            } else {
                next = UNITY_TOWER_FLOOR_SELECT_STEP_CONFIRM;
            }
            UIScene_SetNext(scene, next);
            return TRUE;
        }
    }
    UnityTowerFloorSelect_UpdateTouchBar(work->touchBar);
    switch (TouchBar_GetDecided(work->touchBar)) {
    case TOUCHBAR_ICON_NONE:
    case TOUCHBAR_ICON_CLOSE:
        break;
    case TOUCHBAR_ICON_RETURN:
        UnityTowerFloorSelect_SetResult(work, UNITY_TOWER_FLOOR_SELECT_RESULT_CANCEL);
        UIScene_SetNext(scene, UI_SCENE_END);
        return TRUE;
    case TOUCHBAR_ICON_DOWN:
    case TOUCHBAR_ICON_UP:
    case TOUCHBAR_ICON_LEFT:
    case TOUCHBAR_ICON_RIGHT:
        break;
    }
    return FALSE;
}

static BOOL UnityTowerFloorSelect_ListEnd(UIScene *scene, void *param) {
    return TRUE;
}

enum {
    CONFIRM_BEGIN_STEP_DIM = 0,
    CONFIRM_BEGIN_STEP_PRINT,
    CONFIRM_BEGIN_STEP_WAIT,
    CONFIRM_BEGIN_STEP_MENU,
};

static BOOL UnityTowerFloorSelect_ConfirmBegin(UIScene *scene, void *param) {
    UnityTowerFloorSelectWork *work = param;

    switch (UIScene_GetCounter(scene)) {
    case CONFIRM_BEGIN_STEP_DIM:
        UnityTowerFloorSelect_StartDim();
        UIScene_IncCounter(scene);
        break;
    case CONFIRM_BEGIN_STEP_PRINT:
        if (GFL_FadeIsRunning() != TRUE && BrightnessController_IsTransitionComplete(1)) {
            loadCountryToStringBuffer(work->msg->wordSet, 0, sUnityTowerFloorSelectCountries[work->selected]);
            UnityTowerFloorSelectMessage_Print(work->msg, UnityTowerFloorSelect_Text_WillGoFloor);
            UIScene_IncCounter(scene);
        }
        break;
    case CONFIRM_BEGIN_STEP_WAIT:
        if (UnityTowerFloorSelectMessage_Wait(work->msg)) {
            UIScene_IncCounter(scene);
        }
        break;
    case CONFIRM_BEGIN_STEP_MENU:
        work->menu = UnityTowerFloorSelect_CreateYesNumber(
            work->menuResource, UnityTowerFloorSelectMessage_GetMessageData(work->msg), work->heapId);
        return TRUE;
    }
    return FALSE;
}

// The choices of the confirmation
enum {
    CONFIRM_YES,
    CONFIRM_NUMBER,
};

static BOOL UnityTowerFloorSelect_ConfirmRun(UIScene *scene, void *param) {
    UnityTowerFloorSelectWork *work = param;

    UnityTowerFloorSelect_UpdateMenu(work->menu);
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        switch (AppTaskMenu_GetCursorPosition(work->menu)) {
        case CONFIRM_YES:
            UnityTowerFloorSelect_SetResult(work, UNITY_TOWER_FLOOR_SELECT_RESULT_SELECTED);
            UnityTowerFloorSelect_StartUndim();
            UnityTowerFloorSelectMessage_ClearFrame(work->msg);
            UnityTowerFloorSelect_FreeMenu(work->menu);
            UIScene_SetNext(scene, UI_SCENE_END);
            break;
        case CONFIRM_NUMBER:
            UnityTowerFloorSelect_StartUndim();
            UnityTowerFloorSelectMessage_ClearFrame(work->msg);
            UnityTowerFloorSelect_FreeMenu(work->menu);
            UIScene_SetNext(scene, UNITY_TOWER_FLOOR_SELECT_STEP_LIST);
            break;
        }
        return TRUE;
    }
    return FALSE;
}

static BOOL UnityTowerFloorSelect_ConfirmEnd(UIScene *scene, void *param) {
    if (GFL_FadeIsRunning() == TRUE || !BrightnessController_IsTransitionComplete(1)) {
        return FALSE;
    }
    return TRUE;
}

enum {
    SAME_FLOOR_STEP_DIM = 0,
    SAME_FLOOR_STEP_PRINT,
    SAME_FLOOR_STEP_DONE,
};

static BOOL UnityTowerFloorSelect_SameFloorBegin(UIScene *scene, void *param) {
    UnityTowerFloorSelectWork *work = param;

    switch (UIScene_GetCounter(scene)) {
    case SAME_FLOOR_STEP_DIM:
        UnityTowerFloorSelect_StartDim();
        UIScene_IncCounter(scene);
        break;
    case SAME_FLOOR_STEP_PRINT:
        if (GFL_FadeIsRunning() != TRUE && BrightnessController_IsTransitionComplete(1)) {
            UnityTowerFloorSelectMessage_Print(work->msg, UnityTowerFloorSelect_Text_SelectedCurrentFloor);
            UIScene_IncCounter(scene);
        }
        break;
    case SAME_FLOOR_STEP_DONE:
        return TRUE;
    }
    return FALSE;
}

static BOOL UnityTowerFloorSelect_SameFloorRun(UIScene *scene, void *param) {
    UnityTowerFloorSelectWork *work = param;

    if (UnityTowerFloorSelectMessage_Wait(work->msg)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL UnityTowerFloorSelect_SameFloorEnd(UIScene *scene, void *param) {
    UnityTowerFloorSelectWork *work = param;

    UnityTowerFloorSelect_StartUndim();
    UnityTowerFloorSelectMessage_ClearFrame(work->msg);
    UIScene_SetNext(scene, UNITY_TOWER_FLOOR_SELECT_STEP_LIST);
    return TRUE;
}

// Blends the lower screen's BGs less toward its bottom
static void UnityTowerFloorSelect_HBlank(TCB *tcb, void *data) {
    s32 line = GX_GetVCount();

    if (line >= 152) {
        G2S_ChangeBlendAlpha(11, 5);
    } else if (line >= 112) {
        G2S_ChangeBlendAlpha(10, 6);
    } else if (line >= 72) {
        G2S_ChangeBlendAlpha(9, 7);
    } else if (line >= 32) {
        G2S_ChangeBlendAlpha(8, 8);
    } else {
        G2S_ChangeBlendAlpha(6, 10);
    }
}

static void UnityTowerFloorSelect_LoadObjResource(UnityTowerFloorSelectWork *work) {
    HeapID heapId = work->heapId;
    ArcTool *arc;

    work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS] = UNITY_TOWER_FLOOR_SELECT_RESOURCE_NONE;
    work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT] = UNITY_TOWER_FLOOR_SELECT_RESOURCE_NONE;
    work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS] = UNITY_TOWER_FLOOR_SELECT_RESOURCE_NONE;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_UN_SELECT, heapId);
    work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS] =
        CellActorSystem_LoadChars(arc, 10, FALSE, CELL_ACTOR_VRAM_BOTH, heapId);
    work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT] =
        CellActorSystem_LoadPltt(arc, 11, CELL_ACTOR_VRAM_BOTH, 3 * 0x20, heapId);
    work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS] = CellActorSystem_LoadCellAnims(arc, 9, 8, heapId);
    GFL_ArcToolFree(arc);
}

static void UnityTowerFloorSelect_FreeObjResource(UnityTowerFloorSelectWork *work) {
    if (work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS] != UNITY_TOWER_FLOOR_SELECT_RESOURCE_NONE) {
        CellActorSystem_FreeChars(work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS]);
    }
    if (work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT] != UNITY_TOWER_FLOOR_SELECT_RESOURCE_NONE) {
        CellActorSystem_FreePltt(work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT]);
    }
    if (work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS] != UNITY_TOWER_FLOOR_SELECT_RESOURCE_NONE) {
        CellActorSystem_FreeCellAnims(work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS]);
    }
}

static void UnityTowerFloorSelect_CreateActors(UnityTowerFloorSelectWork *work) {
    CellActorUnit *unit = UnityTowerFloorSelectGraphic_GetCellActorUnit(work->graphic);
    int i;

    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_ACTOR_COUNT; i++) {
        work->actors[i] = NULL;
    }
    {
        UnityTowerFloorSelectActorTemplate template = {
            { 8, 104, 2, 0, 2 },
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS],
            3,
            0xffff,
        };

        work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_CURSOR] = UnityTowerFloorSelect_CreateActor(unit, &template);
    }
    {
        UnityTowerFloorSelectActorTemplate template = {
            { 40, 0, 0, 0, 2 },
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS],
            3,
            0xffff,
        };

        for (i = 0; i < UNITY_TOWER_VISITOR_MAX; i++) {
            work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_VISITOR + i] =
                UnityTowerFloorSelect_CreateActor(unit, &template);
        }
    }
    {
        UnityTowerFloorSelectActorTemplate template = {
            { 242, 0, 1, 0, 2 },
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS],
            3,
            0,
        };

        for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT; i++) {
            CellActor *actor = UnityTowerFloorSelect_CreateActor(unit, &template);

            CellActor_SetVisible(actor, FALSE);
            work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK + i] = actor;
        }
    }
    {
        UnityTowerFloorSelectActorTemplate template = {
            { 242, 0, 1, 0, 2 },
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS],
            3,
            1,
        };

        for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT; i++) {
            CellActor *actor = UnityTowerFloorSelect_CreateActor(unit, &template);

            CellActor_SetObjMode(actor, 1);
            CellActor_SetVisible(actor, FALSE);
            work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK_2 + i] = actor;
        }
    }
    {
        UnityTowerFloorSelectActorTemplate template = {
            { 246, 152, 3, 0, 2 },
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CHARS],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_PLTT],
            work->res[UNITY_TOWER_FLOOR_SELECT_RESOURCE_CELLS],
            3,
            0,
        };

        work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_BAR] = UnityTowerFloorSelect_CreateActor(unit, &template);
    }
}

static void UnityTowerFloorSelect_FreeActors(UnityTowerFloorSelectWork *work) {
    int i;

    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_ACTOR_COUNT; i++) {
        if (work->actors[i] != NULL) {
            CellActor_Delete(work->actors[i]);
        }
    }
}

static CellActor *UnityTowerFloorSelect_CreateActor(CellActorUnit *unit, UnityTowerFloorSelectActorTemplate *template) {
    CellActor *actor = CellActor_Create(unit, template->chars, template->palette, template->cells, &template->setup,
                                        template->surface, HEAPID_UNITY_TOWER_FLOOR_SELECT);

    CellActor_SetAutoAnim(actor, TRUE);
    return actor;
}

static void UnityTowerFloorSelect_HideRowMarks(UnityTowerFloorSelectWork *work) {
    int i;
    CellActor *actor;

    if (work->pageScrolled) {
        work->pageScrolled = FALSE;
        for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT; i++) {
            actor = work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK + i];
            if (CellActor_IsVisible(actor)) {
                CellActor_SetVisible(actor, FALSE);
            }
        }
        for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT; i++) {
            actor = work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK_2 + i];
            if (CellActor_IsVisible(actor)) {
                CellActor_SetVisible(actor, FALSE);
            }
        }
    }
}

// Moves the marks with the rows, and hides those that have scrolled off
static void UnityTowerFloorSelect_ScrollRowMarks(UnityTowerFloorSelectWork *work, int delta) {
    int i;
    s16 y;
    CellActorPosition pos;

    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT; i++) {
        CellActor *actor = work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK + i];

        if (CellActor_IsVisible(actor)) {
            CellActor_GetSurfacePosition(actor, &pos, 0);
            pos.y += (s16)delta;
            y = pos.y;
            CellActor_SetSurfacePosition(actor, &pos, 0);
            if (y <= -20 || y >= 220) {
                CellActor_SetVisible(actor, FALSE);
            }
        }
    }
    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT; i++) {
        CellActor *actor = work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK_2 + i];

        if (CellActor_IsVisible(actor)) {
            CellActor_GetSurfacePosition(actor, &pos, 1);
            pos.y += (s16)delta;
            y = pos.y;
            CellActor_SetSurfacePosition(actor, &pos, 1);
            if (y <= -28 || y >= 212) {
                CellActor_SetVisible(actor, FALSE);
            }
        }
    }
}

// Marks the floors of the latest visitors on the picture of the tower
static void UnityTowerFloorSelect_PlaceVisitors(UnityTowerFloorSelectWork *work) {
    int i;

    for (i = 0; i < UNITY_TOWER_VISITOR_MAX; i++) {
        CellActor *actor = work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_VISITOR + i];

        if (work->visitorFloors[i] == UNITY_TOWER_FLOOR_SELECT_NO_FLOOR) {
            CellActor_SetVisible(actor, FALSE);
        } else {
            CellActorPosition pos;

            CellActor_GetSurfacePosition(actor, &pos, 0xffff);
            pos.y = work->visitorFloors[i] * 2 + 92;
            CellActor_SetSurfacePosition(actor, &pos, 0xffff);
        }
    }
}

static void UnityTowerFloorSelect_SetBarPosition(UnityTowerFloorSelectWork *work, int pos) {
    s16 y;
    CellActor *actor = work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_BAR];
    CellActorPosition actorPosition;

    y = pos;
    if (y < 16) {
        y = 16;
    } else if (y > 152) {
        y = 152;
    }
    CellActor_GetSurfacePosition(actor, &actorPosition, 0);
    actorPosition.y = y;
    CellActor_SetSurfacePosition(actor, &actorPosition, 0);
}

static void UnityTowerFloorSelect_SetCursorPosition(UnityTowerFloorSelectWork *work, int y) {
    CellActor *actor = work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_CURSOR];
    CellActorPosition pos;

    CellActor_GetSurfacePosition(actor, &pos, 0xffff);
    pos.y = y;
    CellActor_SetSurfacePosition(actor, &pos, 0xffff);
}

// Shows a mark that is hidden at y
static void UnityTowerFloorSelect_ShowRowMark(UnityTowerFloorSelectWork *work, BOOL firstBG, int y) {
    int i;
    int count;
    CellActor **actors;
    u16 surface;

    if (firstBG) {
        surface = 0;
        actors = &work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK];
        count = UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT;
    } else {
        surface = 1;
        actors = &work->actors[UNITY_TOWER_FLOOR_SELECT_ACTOR_ROW_MARK_2];
        count = UNITY_TOWER_FLOOR_SELECT_ROW_MARK_COUNT;
    }
    for (i = 0; i < count; i++) {
        if (UnityTowerFloorSelect_ShowActor(actors, i, surface, y)) {
            break;
        }
    }
}

// Shows an actor at y unless it is shown already, and returns whether it did
static BOOL UnityTowerFloorSelect_ShowActor(CellActor **actors, int index, u16 surface, int y) {
    CellActorPosition pos;
    BOOL shown;
    CellActor *actor = actors[index];

    shown = FALSE;
    if (!CellActor_IsVisible(actor)) {
        CellActor_SetVisible(actor, TRUE);
        shown = TRUE;
        CellActor_GetSurfacePosition(actor, &pos, surface);
        pos.y = y;
        CellActor_SetSurfacePosition(actor, &pos, surface);
    }
    return shown;
}

static BOOL UnityTowerFloorSelect_IsVisitorFloor(UnityTowerFloorSelectWork *work, u32 index) {
    int i;

    for (i = 0; i < UNITY_TOWER_VISITOR_MAX; i++) {
        if (index == work->visitorFloors[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

// The item of a country, or UNITY_TOWER_FLOOR_SELECT_NO_FLOOR
static u32 UnityTowerFloorSelect_FindCountry(u32 country) {
    int i;

    for (i = 0; i < UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT; i++) {
        if (country == sUnityTowerFloorSelectCountries[i]) {
            break;
        }
    }
    if (i >= UNITY_TOWER_FLOOR_SELECT_FLOOR_COUNT) {
        return UNITY_TOWER_FLOOR_SELECT_NO_FLOOR;
    }
    return i;
}
