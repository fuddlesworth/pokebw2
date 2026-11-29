#include "types.h"
#include "app/ui/ui_print_message.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "field/pass_power/pass_power_app_graphic.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "system/game/game_system.h"
#include "system/player/player_pass_power.h"
#include "system/save_data/save_data_high_link.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/monolith_menu.h"

// The Pass Power screen: the running Pass Powers on the top screen, and on the touch screen the Pass Powers the
// player can use for Pass Orbs and the way to the Entralink. The ROM has no name for this file; "gpower_app.c" is a
// guess from its graphic file's, "gpower_app_graphic.c"

#define HEAPID_PASS_POWER_APP 0xa0

#define BUTTON_COUNT 4
#define POWER_BUTTON_COUNT 3
#define ACTIVE_POWER_MAX 10
#define POSITION_COUNT 9

// Ends the tables of BG files, labels, actors and windows
#define TABLE_END 0xff

// The windows: the title, the running Pass Powers' names and times, and the message
enum {
    WINDOW_TITLE,
    WINDOW_ACTIVE_NAME,
    WINDOW_ACTIVE_TIME = 11,
    WINDOW_MESSAGE = 21,
    WINDOW_COUNT,
};

// The buttons, and what a touch gives beyond them
enum {
    BUTTON_POWER_0,
    BUTTON_POWER_1,
    BUTTON_POWER_2,
    BUTTON_ENTRALINK,
    TOUCH_RETURN,
};

// The rectangles of sPassPowerAppSelectTouchRects. The Entralink button has two, the second above its right end
enum {
    SELECT_RECT_POWER_0,
    SELECT_RECT_POWER_1,
    SELECT_RECT_POWER_2,
    SELECT_RECT_ENTRALINK,
    SELECT_RECT_ENTRALINK_TOP,
    SELECT_RECT_RETURN,
};

// PassPowerApp_Main's steps
enum {
    MAIN_FADE_IN,
    MAIN_RUN,
    MAIN_START_FADE_OUT,
    MAIN_FADE_OUT,
};

enum {
    ACTOR_RETURN,
    ACTOR_BUTTON,
};

enum {
    RESOURCE_COMMON_PALETTE,
    RESOURCE_COMMON_CHARS,
    RESOURCE_COMMON_CELLS,
    RESOURCE_PALETTE,
    RESOURCE_CHARS,
    RESOURCE_CELLS,
    RESOURCE_FONT_PALETTE,
    RESOURCE_COUNT,
};

// The flags of the work
#define FLAG_REDRAW 0x1
#define FLAG_KEYS 0x2
#define FLAG_NO_ENTRALINK 0x4
#define FLAG_ABORTED 0x8
#define FLAG_PALETTE_ANIM 0x10

#define ACTOR_AUTO_ANIM 0x1
#define ACTOR_FLIP_Y 0x2
#define ACTOR_FLIP_X 0x4

#define MESSAGE_HIDDEN_Y (-64)

#define COLOR_TEXT PRINT_COLOR(15, 2, 0)

enum {
    SEQUENCE_START = 0,
    SEQUENCE_SELECT = 100,
    SEQUENCE_RETURN = 200,
    SEQUENCE_DECIDE = 300,
    SEQUENCE_SHORT_MESSAGE_IN = 310,
    SEQUENCE_SHORT_MESSAGE_WAIT = 320,
    SEQUENCE_SHORT_MESSAGE_OUT = 330,
    SEQUENCE_CONFIRM_MESSAGE_IN = 400,
    SEQUENCE_CONFIRM = 410,
    SEQUENCE_CONFIRM_FLASH = 420,
    SEQUENCE_CONFIRM_MESSAGE_OUT = 430,
    SEQUENCE_END = 10000,
};

typedef struct {
    HeapID heapId;
    u32 resources[RESOURCE_COUNT];
    CellActor *returnButton[1];
    CellActor *buttons[BUTTON_COUNT];
    PassPowerAppGraphic *graphic;
    PassPowerParam *param;
    Font *font;
    PrintQueue *printQueue;
    MessageData *messageData[2];
    PrintWindow windows[WINDOW_COUNT];
    WordSet *wordSet;
    BmpOamSystem *bmpOam;
    GFLBitmap *labelBitmaps[BUTTON_COUNT];
    BmpOamActor *labels[BUTTON_COUNT];
    AppTaskMenuWindow *yesNoWins[2];
    AppTaskMenuItem yesNoItems[2];
    AppTaskMenuResource *taskMenuResource;
    int seq;
    u32 flags;
    int cursor;
    int powerCount;
    int result;
    int decideFrame;
    int cursorPalette;
    int yesNoCursor;
    // A bit for each Pass Power that costs more Pass Orbs than the player has
    u32 shortMask;
    int prices[POWER_BUTTON_COUNT];
    int messageY;
    s16 *positions;
    int paletteAngle;
    u16 paletteFrom[16];
    u16 paletteTo[16];
    u16 palette[16];
} PassPowerApp;

// A palette, characters or screen of the screen's archive, and where it goes
typedef struct {
    u8 target;
    u8 file;
    u8 offset;
    u8 count;
} PassPowerAppBGFile;

typedef struct {
    s16 file;
    s16 resource;
    u16 offset;
    u16 count;
} PassPowerAppObjFile;

// The resources of a group of actors, how many they are and which they are
typedef struct {
    s16 palette;
    s16 chars;
    s16 cells;
    s16 count;
    s16 type;
} PassPowerAppActorGroup;

typedef struct {
    u8 sequence;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unused4;
    u8 flags;
    u8 pos;
    u8 pad;
} PassPowerAppActorSetup;

typedef struct {
    u8 width;
    u8 height;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 paletteOffset;
    u8 pos;
    u8 pad;
} PassPowerAppLabelSetup;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} PassPowerAppWindowSetup;

typedef struct {
    s16 frame;
    s16 palette;
} PassPowerAppDecideFrame;

static BOOL PassPowerApp_Init(GameProc *proc, u32 *state, void *param, void *data);
static BOOL PassPowerApp_Exit(GameProc *proc, u32 *state, void *param, void *data);
static BOOL PassPowerApp_Main(GameProc *proc, u32 *state, void *param, void *data);
static void PassPowerApp_InitWork(PassPowerApp *work);
static void PassPowerApp_Update(PassPowerApp *work);
static void PassPowerApp_FreeWork(PassPowerApp *work);
static void PassPowerApp_UpdateFrame(PassPowerApp *work);
static void PassPowerApp_UpdateSequence(PassPowerApp *work);
static void PassPowerApp_UpdatePrint(PassPowerApp *work);
static s16 PassPowerApp_GetPosition(PassPowerApp *work, u32 index);
static void PassPowerApp_LoadBG(PassPowerApp *work);
static void PassPowerApp_LoadTouchBar(PassPowerApp *work, u32 bg, u32 paletteType, u32 palette);
static void PassPowerApp_AddActors(PassPowerApp *work, u32 vramType, const PassPowerAppActorSetup *setups,
                                   const PassPowerAppActorGroup *group);
static void PassPowerApp_LoadObjResources(PassPowerApp *work, u32 vramType, const PassPowerAppObjFile *files);
static void PassPowerApp_LoadCommonObjResources(PassPowerApp *work, u32 vramType);
static void PassPowerApp_InitObj(PassPowerApp *work);
static void PassPowerApp_FreeObj(PassPowerApp *work);
static void PassPowerApp_SetActorAnim(PassPowerApp *work, int type, int index, u32 sequence);
static void PassPowerApp_SetActorVisible(PassPowerApp *work, int type, int index, BOOL visible);
static void PassPowerApp_SetActorPalette(PassPowerApp *work, int type, int index, u32 palette);
static BOOL PassPowerApp_IsActorAnimActive(PassPowerApp *work, int type, int index);
static void PassPowerApp_AddLabels(PassPowerApp *work, u32 vramType, const PassPowerAppLabelSetup *setups,
                                   u32 paletteResource);
static void PassPowerApp_PrintLabel(PassPowerApp *work, int index, StringBuf *str, int x, int y);
static void PassPowerApp_SetLabelVisible(PassPowerApp *work, int index, BOOL visible);
static void PassPowerApp_InitWindows(PassPowerApp *work);
static void PassPowerApp_PrintWindow(PassPowerApp *work, int index, u32 x, u32 y, StringBuf *str, u32 align, u16 color);
static void PassPowerApp_FreeWindows(PassPowerApp *work);
static void PassPowerApp_ClearWindow(PassPowerApp *work, int index, u32 color);
static void PassPowerApp_UpdateSelect(PassPowerApp *work);
static void PassPowerApp_Draw(PassPowerApp *work, int mode);
static void PassPowerApp_DrawActivePowers(PassPowerApp *work);
static void PassPowerApp_DrawPowerButtons(PassPowerApp *work);
static void PassPowerApp_DrawEntralinkButton(PassPowerApp *work);
static int PassPowerApp_CheckTouch(PassPowerApp *work);
static void PassPowerApp_PrintMessage(PassPowerApp *work, BOOL isShort);
static void PassPowerApp_SetMessageVisible(PassPowerApp *work, BOOL visible);
static BOOL PassPowerApp_IsAborted(PassPowerApp *work);
static void PassPowerApp_InitPowers(PassPowerApp *work);
static void PassPowerApp_InitPaletteAnim(PassPowerApp *work);
static void PassPowerApp_UpdatePaletteAnim(PassPowerApp *work);
static BOOL PassPowerApp_UpdateDecideAnim(PassPowerApp *work);
static void PassPowerApp_CreateYesNumber(PassPowerApp *work);
static void PassPowerApp_FreeYesNumber(PassPowerApp *work);
static void PassPowerApp_UpdateYesNumber(PassPowerApp *work);
static BOOL PassPowerApp_UpdateYesNoInput(PassPowerApp *work);
static BOOL PassPowerApp_IsYesNoFlashFinished(PassPowerApp *work);
static BOOL PassPowerApp_CheckAnyInput(PassPowerApp *work);
static void PassPowerApp_LoadPrices(PassPowerApp *work);
static BOOL PassPowerApp_ScrollMessage(PassPowerApp *work, BOOL out);
static void PassPowerApp_SetMessagePriority(PassPowerApp *work, BOOL front);

const GameProcFunctions PASS_POWER_APP_PROC_FUNCTIONS = { PassPowerApp_Init, PassPowerApp_Main, PassPowerApp_Exit };

static const PassPowerAppBGFile sPassPowerAppPalettes[] = {
    { PALTYPE_SUB_BG, 0, 0, 3 },
    { PALTYPE_MAIN_BG, 0, 0, 3 },
    { TABLE_END, 0, 0, 0 },
};

static const PassPowerAppBGFile sPassPowerAppChars[] = {
    { 7, 2, 0, 0 },
    { 3, 2, 0, 0 },
    { 1, 2, 0, 0 },
    { TABLE_END, 0, 0, 0 },
};

// The screen's messages
enum {
    MESSAGE_ACTIVE_POWERS,
    MESSAGE_NO_ACTIVE_POWER,
    MESSAGE_ENTRALINK,
    MESSAGE_TIME,
    MESSAGE_CONFIRM,
    MESSAGE_SHORT,
    MESSAGE_YES,
    MESSAGE_NUMBER,
};

// clang-format off
static const u16 sPassPowerAppMessages[] = {
    MonolithMenu_Text_ActivePassPower, MonolithMenu_Text_None,              MonolithMenu_Text_Entralink,
    MonolithMenu_Text_Empty_19,        MonolithMenu_Text_WillUseNeededHeld, MonolithMenu_Text_NotHaveEnoughPass,
    MonolithMenu_Text_Yes,             MonolithMenu_Text_No,
};

// clang-format on

static const PassPowerAppBGFile sPassPowerAppScreens[] = {
    { 7, 6, 0, 0 },
    { 3, 5, 0, 0 },
    { 1, 7, 0, 0 },
    { TABLE_END, 0, 0, 0 },
};

static const PassPowerAppLabelSetup sPassPowerAppLabelSetups[] = {
    { 20, 2, 40, 3, TRUE, 0, 5 },
    { 20, 2, 40, 3, TRUE, 0, 6 },
    { 20, 2, 40, 3, TRUE, 0, 7 },
    { 20, 2, 40, 3, TRUE, 0, 8 },
    { TABLE_END },
};

static const PassPowerAppActorSetup sPassPowerAppReturnActorSetups[] = {
    { 1, 48, 2, TRUE, 0, ACTOR_AUTO_ANIM, 4 },
    { TABLE_END },
};

static const PassPowerAppActorGroup sPassPowerAppReturnActorGroup = { RESOURCE_COMMON_PALETTE, RESOURCE_COMMON_CHARS,
                                                                      RESOURCE_COMMON_CELLS, 1, ACTOR_RETURN };

static const PassPowerAppObjFile sPassPowerAppObjFiles[] = {
    { 1, RESOURCE_PALETTE, 0, 3 },
    { 3, RESOURCE_CHARS, 0, 0 },
    { 4, RESOURCE_CELLS, 0, 0 },
    { 8, -1, 0, 0 },
};

static const PassPowerAppActorGroup sPassPowerAppButtonActorGroup = { RESOURCE_PALETTE, RESOURCE_CHARS, RESOURCE_CELLS,
                                                                      BUTTON_COUNT, ACTOR_BUTTON };

static const PassPowerAppActorSetup sPassPowerAppButtonActorSetups[] = {
    { 0, 48, 3, TRUE, 0, ACTOR_AUTO_ANIM, 0 },
    { 0, 48, 3, TRUE, 0, ACTOR_AUTO_ANIM, 1 },
    { 0, 48, 3, TRUE, 0, ACTOR_AUTO_ANIM, 2 },
    { 1, 48, 3, TRUE, 0, ACTOR_AUTO_ANIM, 3 },
    { TABLE_END },
};

static const PassPowerAppWindowSetup sPassPowerAppWindowSetups[] = {
    { 6, 1, 0, 30, 3, 8 },  { 6, 2, 3, 20, 2, 8 },  { 6, 2, 5, 20, 2, 8 },  { 6, 2, 7, 20, 2, 8 },
    { 6, 2, 9, 20, 2, 8 },  { 6, 2, 11, 20, 2, 8 }, { 6, 2, 13, 20, 2, 8 }, { 6, 2, 15, 20, 2, 8 },
    { 6, 2, 17, 20, 2, 8 }, { 6, 2, 19, 20, 2, 8 }, { 6, 2, 21, 20, 2, 8 }, { 6, 22, 3, 8, 2, 8 },
    { 6, 22, 5, 8, 2, 8 },  { 6, 22, 7, 8, 2, 8 },  { 6, 22, 9, 8, 2, 8 },  { 6, 22, 11, 8, 2, 8 },
    { 6, 22, 13, 8, 2, 8 }, { 6, 22, 15, 8, 2, 8 }, { 6, 22, 17, 8, 2, 8 }, { 6, 22, 19, 8, 2, 8 },
    { 6, 22, 21, 8, 2, 8 }, { 0, 2, 14, 28, 6, 8 }, { TABLE_END },
};

// The cursor's palette on the frames after a Pass Power is decided
static const PassPowerAppDecideFrame sPassPowerAppDecideFrames[] = {
    { 1, 0 }, { 4, 1 }, { 8, 0 }, { 12, 1 }, { 16, -1 }, { -1, -1 },
};

static const TouchRect sPassPowerAppSelectTouchRects[] = {
    { 28, 52, 56, 248 },   { 60, 84, 32, 224 },    { 92, 116, 8, 200 },         { 132, 156, 128, 232 },
    { 96, 132, 216, 240 }, { 168, 192, 232, 255 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sPassPowerAppYesNoTouchRects[] = {
    { 168, 192, 128, 192 },
    { 168, 192, 192, 255 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static BOOL PassPowerApp_Init(GameProc *proc, u32 *state, void *param, void *data) {
    PassPowerApp *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_PASS_POWER_APP, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(PassPowerApp), HEAPID_PASS_POWER_APP);
    MI_CpuFill8(work, 0, sizeof(PassPowerApp));
    work->heapId = HEAPID_PASS_POWER_APP;
    work->param = param;
    work->graphic = PassPowerAppGraphic_Create(0, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData[0] =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MONOLITH_MENU, work->heapId);
    work->messageData[1] = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PASS_POWERS, work->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->yesNoWins[0] = NULL;
    work->yesNoWins[1] = NULL;
    work->taskMenuResource = AppTaskMenuResource_Create(1, 10, work->font, work->printQueue, work->heapId);
    PassPowerApp_InitWork(work);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
    return TRUE;
}

static BOOL PassPowerApp_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    PassPowerApp *work = data;
    HeapID heapId;
    int i;

    PassPowerApp_FreeWork(work);
    for (i = 0; i < 2; i++) {
        if (work->messageData[i] != NULL) {
            GFL_MessageDataFree(work->messageData[i]);
            work->messageData[i] = NULL;
        }
    }
    GFL_WordSetSystemFree(work->wordSet);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    PassPowerApp_FreeYesNumber(work);
    AppTaskMenuResource_Free(work->taskMenuResource);
    PassPowerAppGraphic_Free(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL PassPowerApp_Main(GameProc *proc, u32 *state, void *param, void *data) {
    PassPowerApp *work = data;

    switch (*state) {
    case MAIN_FADE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
        }
        break;
    case MAIN_RUN:
        if (work->seq == SEQUENCE_END && PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            (*state)++;
        }
        break;
    case MAIN_START_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        (*state)++;
        break;
    case MAIN_FADE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    PassPowerApp_Update(work);
    PassPowerApp_UpdatePrint(work);
    PassPowerAppGraphic_Update(work->graphic);
    PassPowerAppGraphic_Begin3D(work->graphic);
    PassPowerAppGraphic_End3D(work->graphic);
    return FALSE;
}

static void PassPowerApp_InitWork(PassPowerApp *work) {
    int i;

    work->seq = SEQUENCE_START;
    work->flags = 0;
    work->cursor = 0;
    work->powerCount = work->param->highLinkCount;
    if (work->powerCount <= 0) {
        work->cursor = BUTTON_ENTRALINK;
    }
    work->result = -1;
    work->decideFrame = 0;
    work->cursorPalette = 0;
    work->yesNoCursor = 0;
    work->shortMask = 0;
    work->messageY = 0;
    work->paletteAngle = 0;
    for (i = 0; i < POWER_BUTTON_COUNT; i++) {
        work->prices[i] = 0;
    }
    for (i = 0; i < WINDOW_COUNT; i++) {
        work->windows[i].window = NULL;
    }
    work->positions = GFL_ArcSystemReadHeapNew(ARCID_GPOWER_APP, 9, work->heapId);
    PassPowerApp_InitPowers(work);
    PassPowerApp_LoadBG(work);
    PassPowerApp_LoadTouchBar(work, 2, PALTYPE_MAIN_BG, 6);
    PassPowerApp_InitWindows(work);
    PassPowerApp_InitObj(work);
    PassPowerApp_InitPaletteAnim(work);
    if (!GCTX_HIDIsUsingTouch()) {
        work->flags |= FLAG_KEYS;
        PassPowerApp_SetActorPalette(work, ACTOR_BUTTON, work->cursor, 2);
    }
    PassPowerApp_Draw(work, 0);
    work->flags |= FLAG_REDRAW;
    PassPowerApp_SetMessageVisible(work, FALSE);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 3, 0x3f, 14, 2);
}

static void PassPowerApp_Update(PassPowerApp *work) {
    PassPowerApp_UpdateFrame(work);
}

// Gives the result to the caller and frees what PassPowerApp_InitWork made
static void PassPowerApp_FreeWork(PassPowerApp *work) {
    if (work->flags & FLAG_ABORTED) {
        work->param->result = PASS_POWER_APP_ABORTED;
    } else {
        switch (work->result) {
        case BUTTON_ENTRALINK:
            work->param->result = PASS_POWER_APP_ENTRALINK;
            break;
        case BUTTON_POWER_0:
        case BUTTON_POWER_1:
        case BUTTON_POWER_2:
            work->param->result = PASS_POWER_APP_USE;
            work->param->passPower = work->param->highLinkIds[work->result];
            break;
        default:
            work->param->result = PASS_POWER_APP_NONE;
            break;
        }
    }
    GFL_HeapFree(work->positions);
    PassPowerApp_FreeWindows(work);
    PassPowerApp_FreeObj(work);
}

static void PassPowerApp_UpdateFrame(PassPowerApp *work) {
    PassPowerApp_UpdateSequence(work);
    PassPowerApp_UpdatePaletteAnim(work);
}

static void PassPowerApp_UpdateSequence(PassPowerApp *work) {
    switch (work->seq) {
    case SEQUENCE_START:
        work->seq = SEQUENCE_SELECT;
        break;
    case SEQUENCE_SELECT:
        if (PassPowerApp_IsAborted(work) == TRUE) {
            work->flags |= FLAG_ABORTED;
            work->seq = SEQUENCE_END;
        } else {
            PassPowerApp_UpdateSelect(work);
        }
        break;
    case SEQUENCE_RETURN:
        if (!PassPowerApp_IsActorAnimActive(work, ACTOR_RETURN, 0)) {
            work->seq = SEQUENCE_END;
            work->result = -1;
        }
        break;
    case SEQUENCE_DECIDE: {
        BOOL finished = PassPowerApp_UpdateDecideAnim(work);

        PassPowerApp_SetActorPalette(work, ACTOR_BUTTON, work->cursor, work->cursorPalette);
        if (finished == TRUE) {
            if (work->cursor == BUTTON_ENTRALINK) {
                work->seq = SEQUENCE_END;
                work->result = work->cursor;
            } else {
                if (work->shortMask & (1 << work->cursor)) {
                    work->messageY = MESSAGE_HIDDEN_Y;
                    PassPowerApp_ScrollMessage(work, FALSE);
                    PassPowerApp_SetMessagePriority(work, FALSE);
                    PassPowerApp_PrintMessage(work, TRUE);
                    PassPowerApp_SetMessageVisible(work, TRUE);
                    work->seq = SEQUENCE_SHORT_MESSAGE_IN;
                } else {
                    work->messageY = MESSAGE_HIDDEN_Y;
                    PassPowerApp_ScrollMessage(work, FALSE);
                    PassPowerApp_SetMessagePriority(work, FALSE);
                    PassPowerApp_PrintMessage(work, FALSE);
                    PassPowerApp_SetMessageVisible(work, TRUE);
                    work->seq = SEQUENCE_CONFIRM_MESSAGE_IN;
                }
                PassPowerApp_SetActorVisible(work, ACTOR_RETURN, 0, FALSE);
            }
        }
        break;
    }
    case SEQUENCE_SHORT_MESSAGE_IN:
        if (PassPowerApp_ScrollMessage(work, FALSE) == TRUE) {
            work->seq = SEQUENCE_SHORT_MESSAGE_WAIT;
            PassPowerApp_SetMessagePriority(work, TRUE);
        }
        break;
    case SEQUENCE_SHORT_MESSAGE_WAIT:
        if (PassPowerApp_IsAborted(work) == TRUE) {
            work->flags |= FLAG_ABORTED;
            work->seq = SEQUENCE_END;
        } else if (PassPowerApp_CheckAnyInput(work) == TRUE) {
            PassPowerApp_ScrollMessage(work, TRUE);
            PassPowerApp_SetMessagePriority(work, FALSE);
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            work->seq = SEQUENCE_SHORT_MESSAGE_OUT;
        }
        break;
    case SEQUENCE_SHORT_MESSAGE_OUT:
        if (PassPowerApp_ScrollMessage(work, TRUE) == TRUE) {
            PassPowerApp_SetMessagePriority(work, TRUE);
            PassPowerApp_SetMessageVisible(work, FALSE);
            work->seq = SEQUENCE_SELECT;
            work->flags |= FLAG_REDRAW;
            PassPowerApp_SetActorVisible(work, ACTOR_RETURN, 0, TRUE);
            if (GCTX_HIDIsUsingTouch() == TRUE) {
                work->flags &= ~FLAG_KEYS;
                PassPowerApp_SetActorPalette(work, ACTOR_BUTTON, work->cursor, 0);
            }
        }
        break;
    case SEQUENCE_CONFIRM_MESSAGE_IN:
        if (PassPowerApp_ScrollMessage(work, FALSE) == TRUE) {
            PassPowerApp_SetMessagePriority(work, TRUE);
            PassPowerApp_CreateYesNumber(work);
            work->seq = SEQUENCE_CONFIRM;
        }
        break;
    case SEQUENCE_CONFIRM:
        if (PassPowerApp_IsAborted(work) == TRUE) {
            work->flags |= FLAG_ABORTED;
            work->seq = SEQUENCE_END;
        } else {
            PassPowerApp_UpdateYesNumber(work);
            if (PassPowerApp_UpdateYesNoInput(work) == TRUE) {
                work->seq = SEQUENCE_CONFIRM_FLASH;
            }
        }
        break;
    case SEQUENCE_CONFIRM_FLASH:
        PassPowerApp_UpdateYesNumber(work);
        if (PassPowerApp_IsYesNoFlashFinished(work) == TRUE) {
            PassPowerApp_ScrollMessage(work, TRUE);
            PassPowerApp_SetMessagePriority(work, FALSE);
            PassPowerApp_FreeYesNumber(work);
            work->seq = SEQUENCE_CONFIRM_MESSAGE_OUT;
        }
        break;
    case SEQUENCE_CONFIRM_MESSAGE_OUT:
        if (PassPowerApp_ScrollMessage(work, TRUE) == TRUE) {
            if (work->yesNoCursor == 0) {
                work->seq = SEQUENCE_END;
                work->result = work->cursor;
            } else {
                work->seq = SEQUENCE_SELECT;
                work->flags |= FLAG_REDRAW;
                if (GCTX_HIDIsUsingTouch() == TRUE) {
                    work->flags &= ~FLAG_KEYS;
                    PassPowerApp_SetActorPalette(work, ACTOR_BUTTON, work->cursor, 0);
                }
            }
            PassPowerApp_SetMessagePriority(work, TRUE);
            PassPowerApp_SetMessageVisible(work, FALSE);
            PassPowerApp_SetActorVisible(work, ACTOR_RETURN, 0, TRUE);
        }
        break;
    case SEQUENCE_END:
        break;
    }
}

static void PassPowerApp_UpdatePrint(PassPowerApp *work) {
    int i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->windows[i], work->printQueue);
    }
}

// A value of the positions' table, which holds an x and a y for each position
static s16 PassPowerApp_GetPosition(PassPowerApp *work, u32 index) {
    if (index >= POSITION_COUNT * 2) {
        return 0;
    }
    return work->positions[index];
}

static void PassPowerApp_LoadBG(PassPowerApp *work) {
    const PassPowerAppBGFile *palette = sPassPowerAppPalettes;
    const PassPowerAppBGFile *chars = sPassPowerAppChars;
    const PassPowerAppBGFile *screen = sPassPowerAppScreens;
    int i;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GPOWER_APP, work->heapId);

    for (i = 0; i < 8; i++) {
        if (palette->target == TABLE_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, palette->file, palette->target, palette->offset, palette->count * 32,
                                    work->heapId);
        palette++;
    }
    for (i = 0; i < 8; i++) {
        if (chars->target == TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->file, chars->target, chars->offset, 0, FALSE, work->heapId);
        chars++;
    }
    for (i = 0; i < 8; i++) {
        if (screen->target == TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screen->file, screen->target, screen->offset, 0, FALSE,
                                                  work->heapId);
        screen++;
    }
    GFL_ArcToolFree(arc);
}

// Loads the touch bar's BG and gives its screen a palette
static void PassPowerApp_LoadTouchBar(PassPowerApp *work, u32 bg, u32 paletteType, u32 palette) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    u16 *screen;
    int x;
    int y;

    GFL_G2DIOLoadArcNCLRDefault(arc, AppMenuCommon_GetBarBgPaletteFile(), paletteType, palette * 32, 32, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, AppMenuCommon_GetBarBgCharFile(), bg, 0, 0, FALSE, work->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, AppMenuCommon_GetBarScreenFile(), bg, 0, 0, FALSE, work->heapId);
    screen = GFL_BGSystemIsScriptHeapExists(bg);
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 32; x++) {
            screen[y * 32 + x] += (u16)((palette & 0xf) << 12);
        }
    }
    GFL_BGSystemLoadScript(bg);
    GFL_ArcToolFree(arc);
}

static void PassPowerApp_AddActors(PassPowerApp *work, u32 vramType, const PassPowerAppActorSetup *setups,
                                   const PassPowerAppActorGroup *group) {
    int i;
    CellActorUnit *unit = PassPowerAppGraphic_GetCellActorUnit(work->graphic);
    CellActorSetup setup;
    CellActor **actors;
    s16 count;
    s16 palette;
    s16 chars;
    s16 cells;
    s16 type;

    MI_CpuFill8(&setup, 0, sizeof(setup));
    palette = group->palette;
    chars = group->chars;
    cells = group->cells;
    count = group->count;
    type = group->type;
    if (type == ACTOR_BUTTON) {
        actors = work->buttons;
    } else if (type == ACTOR_RETURN) {
        actors = work->returnButton;
    }
    for (i = 0; i < count; i++) {
        u32 pos;
        s16 x;
        s16 y;
        BOOL visible;
        BOOL autoAnim;

        if (setups->sequence == TABLE_END) {
            break;
        }
        pos = setups->pos * 2;
        x = PassPowerApp_GetPosition(work, pos);
        y = PassPowerApp_GetPosition(work, pos + 1);
        setup.x = x;
        setup.y = y;
        setup.sequence = setups->sequence;
        setup.priority = setups->priority;
        setup.bgPriority = setups->bgPriority;
        actors[i] = CellActor_Create(unit, work->resources[chars], work->resources[palette], work->resources[cells],
                                     &setup, vramType, work->heapId);
        visible = FALSE;
        if (setups->visible == TRUE) {
            visible = TRUE;
        }
        CellActor_SetVisible(actors[i], visible);
        autoAnim = FALSE;
        if (setups->flags & ACTOR_AUTO_ANIM) {
            autoAnim = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], autoAnim);
        if (setups->flags & ACTOR_FLIP_Y) {
            CellActor_SetFlip(actors[i], 1, TRUE);
        }
        if (setups->flags & ACTOR_FLIP_X) {
            CellActor_SetFlip(actors[i], 0, TRUE);
        }
        setups++;
    }
}

// Loads the screen's own palette, characters, and cells and animations
static void PassPowerApp_LoadObjResources(PassPowerApp *work, u32 vramType, const PassPowerAppObjFile *files) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GPOWER_APP, work->heapId);

    PassPowerAppGraphic_GetCellActorUnit(work->graphic);
    work->resources[files[0].resource] =
        CellActorSystem_LoadPlttRange(arc, files[0].file, vramType, files[0].offset, 0, files[0].count, work->heapId);
    work->resources[files[1].resource] = CellActorSystem_LoadChars(arc, files[1].file, FALSE, vramType, work->heapId);
    work->resources[files[2].resource] = CellActorSystem_LoadCellAnims(arc, files[2].file, files[3].file, work->heapId);
    GFL_ArcToolFree(arc);
}

// Loads the touch bar's icons, for the return button
static void PassPowerApp_LoadCommonObjResources(PassPowerApp *work, u32 vramType) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    u32 palette;
    u32 chars;
    u32 cells;
    u32 anims;

    PassPowerAppGraphic_GetCellActorUnit(work->graphic);
    palette = AppMenuCommon_GetTouchBarPaletteFile();
    chars = AppMenuCommon_GetTouchBarCharFile();
    cells = AppMenuCommon_GetTouchBarCellFile(2);
    anims = AppMenuCommon_GetTouchBarAnimFile(2);
    work->resources[RESOURCE_COMMON_PALETTE] =
        CellActorSystem_LoadPlttRange(arc, palette, vramType, 8 * 32, 0, 4, work->heapId);
    work->resources[RESOURCE_COMMON_CHARS] = CellActorSystem_LoadChars(arc, chars, FALSE, vramType, work->heapId);
    work->resources[RESOURCE_COMMON_CELLS] = CellActorSystem_LoadCellAnims(arc, cells, anims, work->heapId);
    GFL_ArcToolFree(arc);
}

static void PassPowerApp_InitObj(PassPowerApp *work) {
    CellActorUnit *unit = PassPowerAppGraphic_GetCellActorUnit(work->graphic);
    ArcTool *arc;

    PassPowerApp_LoadObjResources(work, CELL_ACTOR_VRAM_MAIN, sPassPowerAppObjFiles);
    PassPowerApp_LoadCommonObjResources(work, CELL_ACTOR_VRAM_MAIN);
    PassPowerApp_AddActors(work, CELL_ACTOR_VRAM_MAIN, sPassPowerAppButtonActorSetups, &sPassPowerAppButtonActorGroup);
    PassPowerApp_AddActors(work, CELL_ACTOR_VRAM_MAIN, sPassPowerAppReturnActorSetups, &sPassPowerAppReturnActorGroup);
    GFL_NetSetIconScreen(FALSE, work->heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);
    work->resources[RESOURCE_FONT_PALETTE] =
        CellActorSystem_LoadPlttEx(arc, 6, CELL_ACTOR_VRAM_MAIN, 4 * 32, work->heapId);
    GFL_ArcToolFree(arc);
    work->bmpOam = BmpOam_Init(work->heapId, unit);
    PassPowerApp_AddLabels(work, CELL_ACTOR_VRAM_MAIN, sPassPowerAppLabelSetups, RESOURCE_FONT_PALETTE);
}

static void PassPowerApp_FreeObj(PassPowerApp *work) {
    int i;

    for (i = 0; i < BUTTON_COUNT; i++) {
        CellActor_Delete(work->buttons[i]);
    }
    CellActor_Delete(work->returnButton[0]);
    CellActorSystem_FreePltt(work->resources[RESOURCE_PALETTE]);
    CellActorSystem_FreeChars(work->resources[RESOURCE_CHARS]);
    CellActorSystem_FreeCellAnims(work->resources[RESOURCE_CELLS]);
    CellActorSystem_FreePltt(work->resources[RESOURCE_COMMON_PALETTE]);
    CellActorSystem_FreeChars(work->resources[RESOURCE_COMMON_CHARS]);
    CellActorSystem_FreeCellAnims(work->resources[RESOURCE_COMMON_CELLS]);
    CellActorSystem_FreePltt(work->resources[RESOURCE_FONT_PALETTE]);
    for (i = 0; i < BUTTON_COUNT; i++) {
        BmpOam_ActorDel(work->labels[i]);
        GFL_BitmapFree(work->labelBitmaps[i]);
    }
    BmpOam_Exit(work->bmpOam);
}

static void PassPowerApp_SetActorAnim(PassPowerApp *work, int type, int index, u32 sequence) {
    if (type == ACTOR_BUTTON) {
        if (index < BUTTON_COUNT) {
            CellActor_SetSequence(work->buttons[index], (u16)sequence);
            CellActor_SetAutoAnim(work->buttons[index], TRUE);
        }
    } else if (type == ACTOR_RETURN) {
        if (index < 1) {
            CellActor_SetSequence(work->returnButton[index], (u16)sequence);
            CellActor_SetAutoAnim(work->returnButton[index], TRUE);
        }
    }
}

static void PassPowerApp_SetActorVisible(PassPowerApp *work, int type, int index, BOOL visible) {
    if (type == ACTOR_BUTTON) {
        if (index < BUTTON_COUNT) {
            CellActor_SetVisible(work->buttons[index], visible);
        }
    } else if (type == ACTOR_RETURN) {
        if (index < 1) {
            CellActor_SetVisible(work->returnButton[index], visible);
        }
    }
}

static void PassPowerApp_SetActorPalette(PassPowerApp *work, int type, int index, u32 palette) {
    if (type == ACTOR_BUTTON) {
        if (index < BUTTON_COUNT) {
            CellActor_SetPalette(work->buttons[index], (u8)palette, 1);
        }
    } else if (type == ACTOR_RETURN) {
        if (index < 1) {
            CellActor_SetPalette(work->returnButton[index], (u8)palette, 1);
        }
    }
}

static BOOL PassPowerApp_IsActorAnimActive(PassPowerApp *work, int type, int index) {
    BOOL active = TRUE;

    if (type == ACTOR_BUTTON) {
        if (index >= BUTTON_COUNT) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(work->buttons[index])) {
            active = FALSE;
        }
    } else if (type == ACTOR_RETURN) {
        if (index >= 1) {
            return FALSE;
        }
        if (!CellActor_IsAnimActive(work->returnButton[index])) {
            active = FALSE;
        }
    }
    return active;
}

// Creates the buttons' labels. Every label gets the first setup, since `setups` never advances; PassPowerApp_PrintLabel
// puts each where it belongs
static void PassPowerApp_AddLabels(PassPowerApp *work, u32 vramType, const PassPowerAppLabelSetup *setups,
                                   u32 paletteResource) {
    int i;

    for (i = 0; i < BUTTON_COUNT; i++) {
        BmpOamActorSetup setup;
        u32 pos;
        s16 x;
        s16 y;

        if (setups->width == TABLE_END) {
            break;
        }
        work->labelBitmaps[i] = GFL_BitmapCreate(setups->width, setups->height, 0x20, work->heapId);
        pos = setups->pos;
        x = PassPowerApp_GetPosition(work, pos * 2);
        y = PassPowerApp_GetPosition(work, pos * 2 + 1);
        MI_CpuFill8(&setup, 0, sizeof(setup));
        setup.bitmap = work->labelBitmaps[i];
        setup.x = x;
        setup.y = y;
        setup.palette = work->resources[paletteResource];
        setup.priority = setups->priority;
        setup.bgPriority = setups->bgPriority;
        setup.paletteOffset = setups->paletteOffset;
        setup.surface = vramType;
        setup.vramType = vramType;
        work->labels[i] = BmpOam_ActorAdd(work->bmpOam, &setup);
        if (!setups->visible) {
            BmpOam_ActorSetDrawEnable(work->labels[i], FALSE);
        }
    }
}

static void PassPowerApp_PrintLabel(PassPowerApp *work, int index, StringBuf *str, int x, int y) {
    if (index < BUTTON_COUNT) {
        const PassPowerAppLabelSetup *setup;
        u32 pos;
        s16 posX;
        s16 posY;

        GFL_BitmapFill(work->labelBitmaps[index], 0);
        GFL_TextRendererDrawToBitmapEx(work->labelBitmaps[index], 0, 0, str, work->font, COLOR_TEXT);
        BmpOam_ActorBmpTrans(work->labels[index]);
        setup = &sPassPowerAppLabelSetups[index];
        pos = setup->pos * 2;
        posX = PassPowerApp_GetPosition(work, pos);
        posY = PassPowerApp_GetPosition(work, pos + 1);
        posX += x;
        posY += y;
        BmpOam_ActorSetPosition(work->labels[index], posX, posY);
        BmpOam_ActorSetDrawEnable(work->labels[index], TRUE);
    }
}

static void PassPowerApp_SetLabelVisible(PassPowerApp *work, int index, BOOL visible) {
    BmpOam_ActorSetDrawEnable(work->labels[index], visible);
}

static void PassPowerApp_InitWindows(PassPowerApp *work) {
    int i;
    const PassPowerAppWindowSetup *setup = sPassPowerAppWindowSetups;
    ArcTool *arc;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (setup->bg == TABLE_END) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
        BmpWindow_FlushMap(work->windows[i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
        setup++;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_MAIN_BG, 8 * 32, 32, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_SUB_BG, 8 * 32, 32, work->heapId);
    GFL_ArcToolFree(arc);
}

static void PassPowerApp_PrintWindow(PassPowerApp *work, int index, u32 x, u32 y, StringBuf *str, u32 align,
                                     u16 color) {
    PassPowerApp_ClearWindow(work, index, 0);
    PrintStringAligned(&work->windows[index], work->printQueue, x, y, str, work->font, color, align);
}

static void PassPowerApp_FreeWindows(PassPowerApp *work) {
    int i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (work->windows[i].window != NULL) {
            BmpWindow_Free(work->windows[i].window);
            work->windows[i].window = NULL;
        }
    }
}

static void PassPowerApp_ClearWindow(PassPowerApp *work, int index, u32 color) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[index].window), color);
    work->windows[index].flushPending = TRUE;
}

// The choice of a Pass Power, the Entralink or the way back, by touch or keys
static void PassPowerApp_UpdateSelect(PassPowerApp *work) {
    BOOL decided = FALSE;
    int changed = 0;
    int cursor = work->cursor;
    int touch;

    if (work->flags & FLAG_REDRAW) {
        changed = 1;
        work->flags &= ~FLAG_REDRAW;
    }
    touch = PassPowerApp_CheckTouch(work);
    if (touch >= 0 && touch <= BUTTON_ENTRALINK) {
        work->cursor = touch;
        decided = TRUE;
        work->flags |= FLAG_KEYS;
        changed = 1;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (touch == TOUCH_RETURN) {
        changed = 2;
        PassPowerApp_SetActorAnim(work, ACTOR_RETURN, 0, 9);
        work->seq = SEQUENCE_RETURN;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (changed == 0) {
        if (!(work->flags & FLAG_KEYS) && GCTX_HIDGetPressedKeys()) {
            work->flags |= FLAG_KEYS;
            changed = 1;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            GCTX_HIDSetUsingTouch(FALSE);
        }
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if ((work->flags & FLAG_KEYS) && changed == 0) {
                if (work->cursor == BUTTON_ENTRALINK) {
                    if (work->powerCount != 0) {
                        work->cursor = work->powerCount - 1;
                    }
                } else {
                    work->cursor--;
                    if (work->cursor < 0) {
                        if (work->flags & FLAG_NO_ENTRALINK) {
                            work->cursor = work->powerCount - 1;
                        } else {
                            work->cursor = BUTTON_ENTRALINK;
                        }
                    }
                }
                changed = 1;
                if (work->cursor != cursor) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                }
                GCTX_HIDSetUsingTouch(FALSE);
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if ((work->flags & FLAG_KEYS) && changed == 0) {
                if (work->cursor == BUTTON_ENTRALINK) {
                    if (work->powerCount != 0) {
                        work->cursor = 0;
                    }
                } else {
                    work->cursor++;
                    if (work->cursor > work->powerCount - 1) {
                        if (work->flags & FLAG_NO_ENTRALINK) {
                            work->cursor = 0;
                        } else {
                            work->cursor = BUTTON_ENTRALINK;
                        }
                    }
                }
                changed = 1;
                if (work->cursor != cursor) {
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                }
                GCTX_HIDSetUsingTouch(FALSE);
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            changed = 2;
            PassPowerApp_SetActorAnim(work, ACTOR_RETURN, 0, 9);
            work->seq = SEQUENCE_RETURN;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            if ((work->flags & FLAG_KEYS) && changed == 0) {
                changed = 2;
                decided = TRUE;
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
            GCTX_HIDSetUsingTouch(FALSE);
        }
    }
    if (decided == TRUE) {
        work->decideFrame = 0;
        work->seq = SEQUENCE_DECIDE;
    }
    if (changed == 1) {
        PassPowerApp_Draw(work, 1);
        PassPowerApp_SetActorPalette(work, ACTOR_BUTTON, cursor, 0);
        if (work->flags & FLAG_KEYS) {
            PassPowerApp_SetActorPalette(work, ACTOR_BUTTON, work->cursor, 2);
        }
    }
}

// Draws everything for mode 0; nothing changes after that
static void PassPowerApp_Draw(PassPowerApp *work, int mode) {
    if (mode == 0) {
        StringBuf *str =
            GFL_MessageDataLoadStringBufferNew(work->messageData[0], sPassPowerAppMessages[MESSAGE_ACTIVE_POWERS]);

        PassPowerApp_PrintWindow(work, WINDOW_TITLE, 0, 4, str, PRINT_ALIGN_LEFT, COLOR_TEXT);
        GFL_StringBufFree(str);
        PassPowerApp_DrawActivePowers(work);
        PassPowerApp_DrawPowerButtons(work);
        PassPowerApp_DrawEntralinkButton(work);
    }
}

// The running Pass Powers with their minutes and seconds left
static void PassPowerApp_DrawActivePowers(PassPowerApp *work) {
    int count;
    int i;

    for (i = 0; i < ACTIVE_POWER_MAX; i++) {
        PassPowerApp_ClearWindow(work, WINDOW_ACTIVE_NAME + i, 0);
        PassPowerApp_ClearWindow(work, WINDOW_ACTIVE_TIME + i, 0);
    }
    count = work->param->powerCount;
    if (count == 0) {
        StringBuf *str =
            GFL_MessageDataLoadStringBufferNew(work->messageData[0], sPassPowerAppMessages[MESSAGE_NO_ACTIVE_POWER]);

        PassPowerApp_PrintWindow(work, WINDOW_ACTIVE_NAME, 0, 0, str, PRINT_ALIGN_LEFT, COLOR_TEXT);
        GFL_StringBufFree(str);
        return;
    }
    for (i = 0; i < count; i++) {
        StringBuf *name = GFL_MessageDataLoadStringBufferNew(work->messageData[1], work->param->powers[i].id);
        StringBuf *format;
        StringBuf *number;
        StringBuf *time;
        int seconds;

        PassPowerApp_PrintWindow(work, WINDOW_ACTIVE_NAME + i, 0, 0, name, PRINT_ALIGN_LEFT, COLOR_TEXT);
        GFL_StringBufFree(name);
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sPassPowerAppMessages[MESSAGE_TIME]);
        seconds = work->param->powers[i].seconds;
        number = GFL_StringBufCreate(0x40, work->heapId);
        time = GFL_StringBufCreate(0x40, work->heapId);
        GFL_WordSetFormatNumber(number, seconds / 60, 2, 2, TRUE);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, number, 0, 1, 2);
        GFL_WordSetFormatNumber(number, seconds % 60, 2, 2, TRUE);
        GFL_WordSetSetStringBuffer(work->wordSet, 1, number, 0, 1, 2);
        GFL_WordSetFormatStringBuffer(work->wordSet, time, format);
        PassPowerApp_PrintWindow(work, WINDOW_ACTIVE_TIME + i, 0, 0, time, PRINT_ALIGN_LEFT, COLOR_TEXT);
        GFL_StringBufFree(format);
        GFL_StringBufFree(number);
        GFL_StringBufFree(time);
    }
}

// The buttons of the Pass Powers the player can use
static void PassPowerApp_DrawPowerButtons(PassPowerApp *work) {
    int count;
    int i;

    for (i = 0; i < POWER_BUTTON_COUNT; i++) {
        PassPowerApp_SetLabelVisible(work, i, FALSE);
    }
    count = work->powerCount;
    if (count != 0) {
        for (i = 0; i < count; i++) {
            StringBuf *name = GFL_MessageDataLoadStringBufferNew(work->messageData[1], work->param->highLinkIds[i]);

            PassPowerApp_PrintLabel(work, i, name, 0, 0);
            PassPowerApp_SetLabelVisible(work, i, TRUE);
            GFL_StringBufFree(name);
        }
    }
    for (i = 0; i < POWER_BUTTON_COUNT; i++) {
        PassPowerApp_SetActorAnim(work, ACTOR_BUTTON, i, count > i ? 0 : 2);
    }
}

static void PassPowerApp_DrawEntralinkButton(PassPowerApp *work) {
    BOOL enabled = TRUE;

    if (work->flags & FLAG_NO_ENTRALINK) {
        enabled = FALSE;
    }
    PassPowerApp_SetLabelVisible(work, BUTTON_ENTRALINK, FALSE);
    if (enabled == TRUE) {
        StringBuf *str =
            GFL_MessageDataLoadStringBufferNew(work->messageData[0], sPassPowerAppMessages[MESSAGE_ENTRALINK]);

        PassPowerApp_PrintLabel(work, BUTTON_ENTRALINK, str, 0, 0);
        GFL_StringBufFree(str);
    }
    PassPowerApp_SetActorAnim(work, ACTOR_BUTTON, BUTTON_ENTRALINK, enabled ? 1 : 3);
}

// The button touched, TOUCH_RETURN, or -1. A touch on a button that is off shows the cursor nowhere
static int PassPowerApp_CheckTouch(PassPowerApp *work) {
    int result = -1;
    int hit = GFL_HIDGetTouchPressedRect(sPassPowerAppSelectTouchRects);

    if (hit >= SELECT_RECT_POWER_0 && hit <= SELECT_RECT_POWER_2) {
        if (work->powerCount > hit) {
            result = hit;
        } else {
            work->flags &= ~FLAG_KEYS;
            work->flags |= FLAG_REDRAW;
        }
    } else if (hit == SELECT_RECT_ENTRALINK || hit == SELECT_RECT_ENTRALINK_TOP) {
        if (!(work->flags & FLAG_NO_ENTRALINK)) {
            result = BUTTON_ENTRALINK;
        } else {
            work->flags = (work->flags & ~FLAG_KEYS) | FLAG_REDRAW;
        }
    } else if (hit == SELECT_RECT_RETURN) {
        result = TOUCH_RETURN;
    }
    return result;
}

// Prints the question whether to use the Pass Power, or that the player is short of Pass Orbs
static void PassPowerApp_PrintMessage(PassPowerApp *work, BOOL isShort) {
    PassPowerApp_ClearWindow(work, WINDOW_MESSAGE, 0);
    if (!isShort) {
        StringBuf *format =
            GFL_MessageDataLoadStringBufferNew(work->messageData[0], sPassPowerAppMessages[MESSAGE_CONFIRM]);
        StringBuf *message = GFL_StringBufCreate(0x100, work->heapId);
        StringBuf *name =
            GFL_MessageDataLoadStringBufferNew(work->messageData[1], work->param->highLinkIds[work->cursor]);
        StringBuf *number;

        GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
        number = GFL_StringBufCreate(0x40, work->heapId);
        GFL_WordSetFormatNumber(number, work->prices[work->cursor], 4, 1, TRUE);
        GFL_WordSetSetStringBuffer(work->wordSet, 1, number, 0, 1, 2);
        GFL_WordSetFormatNumber(number, work->param->itemCount, 4, 1, TRUE);
        GFL_WordSetSetStringBuffer(work->wordSet, 2, number, 0, 1, 2);
        GFL_WordSetFormatStringBuffer(work->wordSet, message, format);
        PassPowerApp_PrintWindow(work, WINDOW_MESSAGE, 0, 0, message, PRINT_ALIGN_LEFT, COLOR_TEXT);
        GFL_StringBufFree(format);
        GFL_StringBufFree(name);
        GFL_StringBufFree(message);
        GFL_StringBufFree(number);
    } else {
        StringBuf *format =
            GFL_MessageDataLoadStringBufferNew(work->messageData[0], sPassPowerAppMessages[MESSAGE_SHORT]);
        StringBuf *message = GFL_StringBufCreate(0x100, work->heapId);
        StringBuf *number = GFL_StringBufCreate(0x40, work->heapId);

        GFL_WordSetFormatNumber(number, work->prices[work->cursor], 4, 1, TRUE);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, number, 0, 1, 2);
        GFL_WordSetFormatNumber(number, work->param->itemCount, 4, 1, TRUE);
        GFL_WordSetSetStringBuffer(work->wordSet, 1, number, 0, 1, 2);
        GFL_WordSetFormatStringBuffer(work->wordSet, message, format);
        PassPowerApp_PrintWindow(work, WINDOW_MESSAGE, 0, 0, message, PRINT_ALIGN_LEFT, COLOR_TEXT);
        GFL_StringBufFree(format);
        GFL_StringBufFree(message);
        GFL_StringBufFree(number);
    }
}

static void PassPowerApp_SetMessageVisible(PassPowerApp *work, BOOL visible) {
    if (visible == TRUE) {
        GFL_BGSystemSetBGEnabled(0, TRUE);
        GFL_BGSystemSetBGEnabled(1, TRUE);
    } else {
        GFL_BGSystemSetBGEnabled(0, FALSE);
        GFL_BGSystemSetBGEnabled(1, FALSE);
    }
}

static BOOL PassPowerApp_IsAborted(PassPowerApp *work) {
    return GSYS_IsLowBatteryCGearOff(work->param->gsys);
}

static void PassPowerApp_InitPowers(PassPowerApp *work) {
    if (work->param->argument == 1) {
        work->flags |= FLAG_NO_ENTRALINK;
    }
    PassPowerApp_LoadPrices(work);
}

// The cursor's palette fades between two palettes of the screen's
static void PassPowerApp_InitPaletteAnim(PassPowerApp *work) {
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLR(ARCID_GPOWER_APP, 1, &palette, work->heapId);
    u16 *colors = palette->pRawData;

    MI_CpuCopy8(&colors[1 * 16], work->paletteFrom, sizeof(work->paletteFrom));
    MI_CpuCopy8(&colors[2 * 16], work->paletteTo, sizeof(work->paletteTo));
    GFL_HeapFree(file);
    work->paletteAngle = 0;
    work->flags |= FLAG_PALETTE_ANIM;
}

static void PassPowerApp_UpdatePaletteAnim(PassPowerApp *work) {
    fx16 ratio;
    int i;

    if (!(work->flags & FLAG_PALETTE_ANIM)) {
        return;
    }
    work->paletteAngle += 0x400;
    if (work->paletteAngle >= 0x10000) {
        work->paletteAngle -= 0x10000;
    }
    ratio = (FX_CosIdx(work->paletteAngle) + FX32_ONE) / 2;
    for (i = 0; i < 16; i++) {
        u16 from = work->paletteFrom[i];
        u16 to = work->paletteTo[i];
        u8 r0 = from & 0x1f;
        u8 g0 = (from & 0x3e0) >> 5;
        u8 b0 = (from & 0x7c00) >> 10;
        u8 r1 = to & 0x1f;
        u8 g1 = (to & 0x3e0) >> 5;
        u8 b1 = (to & 0x7c00) >> 10;
        u8 r = r0 + (((r1 - r0) * ratio) >> FX32_SHIFT);
        u8 g = g0 + (((g1 - g0) * ratio) >> FX32_SHIFT);
        u8 b = b0 + (((b1 - b0) * ratio) >> FX32_SHIFT);

        work->palette[i] = r | (g << 5) | (b << 10);
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 2 * 32, work->palette, 32);
}

// Flashes the decided button's palette, and returns TRUE when it is over
static BOOL PassPowerApp_UpdateDecideAnim(PassPowerApp *work) {
    int i;

    work->decideFrame++;
    for (i = 0; i < 10; i++) {
        s16 frame = sPassPowerAppDecideFrames[i].frame;
        s16 palette = sPassPowerAppDecideFrames[i].palette;

        if (frame == -1) {
            break;
        }
        if (frame == work->decideFrame) {
            if (palette == -1) {
                return TRUE;
            }
            work->cursorPalette = palette;
            break;
        }
    }
    return FALSE;
}

static void PassPowerApp_CreateYesNumber(PassPowerApp *work) {
    PassPowerApp_FreeYesNumber(work);
    work->yesNoItems[0].str =
        GFL_MessageDataLoadStringBufferNew(work->messageData[0], sPassPowerAppMessages[MESSAGE_YES]);
    work->yesNoItems[0].color = PRINT_COLOR(14, 15, 3);
    work->yesNoItems[0].type = 0;
    work->yesNoItems[1].str =
        GFL_MessageDataLoadStringBufferNew(work->messageData[0], sPassPowerAppMessages[MESSAGE_NUMBER]);
    work->yesNoItems[1].color = PRINT_COLOR(14, 15, 3);
    work->yesNoItems[1].type = 0;
    work->yesNoWins[0] =
        AppTaskMenuWindow_Create(work->taskMenuResource, &work->yesNoItems[0], 16, 21, 8, work->heapId);
    work->yesNoWins[1] =
        AppTaskMenuWindow_Create(work->taskMenuResource, &work->yesNoItems[1], 24, 21, 8, work->heapId);
    GFL_StringBufFree(work->yesNoItems[0].str);
    GFL_StringBufFree(work->yesNoItems[1].str);
    AppTaskMenuWindow_SetActive(work->yesNoWins[0], TRUE);
    AppTaskMenuWindow_SetActive(work->yesNoWins[1], FALSE);
    work->yesNoCursor = 0;
}

static void PassPowerApp_FreeYesNumber(PassPowerApp *work) {
    int i;

    for (i = 0; i < 2; i++) {
        if (work->yesNoWins[i] != NULL) {
            AppTaskMenuWindow_Free(work->yesNoWins[i]);
            work->yesNoWins[i] = NULL;
        }
    }
}

static void PassPowerApp_UpdateYesNumber(PassPowerApp *work) {
    int i;

    for (i = 0; i < 2; i++) {
        if (work->yesNoWins[i] != NULL) {
            AppTaskMenuWindow_Update(work->yesNoWins[i]);
        }
    }
}

// Returns TRUE once Yes or No is picked
static BOOL PassPowerApp_UpdateYesNoInput(PassPowerApp *work) {
    BOOL touched = FALSE;
    BOOL decided = FALSE;
    int hit;

    if (work->yesNoWins[0] == NULL || work->yesNoWins[1] == NULL) {
        return FALSE;
    }
    hit = GFL_HIDGetTouchPressedRect(sPassPowerAppYesNoTouchRects);
    if (hit == 0) {
        AppTaskMenuWindow_SetFlashing(work->yesNoWins[0], TRUE);
        AppTaskMenuWindow_SetActive(work->yesNoWins[1], FALSE);
        decided = TRUE;
        work->yesNoCursor = 0;
        touched = TRUE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (hit == 1) {
        AppTaskMenuWindow_SetActive(work->yesNoWins[0], FALSE);
        AppTaskMenuWindow_SetFlashing(work->yesNoWins[1], TRUE);
        decided = TRUE;
        work->yesNoCursor = 1;
        touched = TRUE;
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (!touched) {
        if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
            if (work->yesNoCursor != 0) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            AppTaskMenuWindow_SetActive(work->yesNoWins[0], TRUE);
            AppTaskMenuWindow_SetActive(work->yesNoWins[1], FALSE);
            work->yesNoCursor = 0;
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
            if (work->yesNoCursor != 1) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            AppTaskMenuWindow_SetActive(work->yesNoWins[0], FALSE);
            AppTaskMenuWindow_SetActive(work->yesNoWins[1], TRUE);
            work->yesNoCursor = 1;
            GCTX_HIDSetUsingTouch(FALSE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            if (work->yesNoCursor == 0) {
                AppTaskMenuWindow_SetFlashing(work->yesNoWins[0], TRUE);
                AppTaskMenuWindow_SetActive(work->yesNoWins[1], FALSE);
            } else {
                AppTaskMenuWindow_SetActive(work->yesNoWins[0], FALSE);
                AppTaskMenuWindow_SetFlashing(work->yesNoWins[1], TRUE);
            }
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            GCTX_HIDSetUsingTouch(FALSE);
            decided = TRUE;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            AppTaskMenuWindow_SetActive(work->yesNoWins[0], FALSE);
            AppTaskMenuWindow_SetFlashing(work->yesNoWins[1], TRUE);
            decided = TRUE;
            work->yesNoCursor = 1;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            GCTX_HIDSetUsingTouch(FALSE);
        }
    }
    return decided;
}

static BOOL PassPowerApp_IsYesNoFlashFinished(PassPowerApp *work) {
    if (work->yesNoWins[work->yesNoCursor] == NULL) {
        return TRUE;
    }
    if (AppTaskMenuWindow_IsFlashFinished(work->yesNoWins[work->yesNoCursor])) {
        return TRUE;
    }
    return FALSE;
}

// Whether A or B was pressed or the screen touched
static BOOL PassPowerApp_CheckAnyInput(PassPowerApp *work) {
    BOOL result = FALSE;

    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        GCTX_HIDSetUsingTouch(FALSE);
        result = TRUE;
    }
    if (GFL_HIDIsTouchPressed() == TRUE) {
        GCTX_HIDSetUsingTouch(TRUE);
        result = TRUE;
    }
    return result;
}

static void PassPowerApp_LoadPrices(PassPowerApp *work) {
    PassPowerData *data = PassPowerData_Create(work->heapId);
    int i;

    for (i = 0; i < work->param->highLinkCount; i++) {
        work->prices[i] = PassPowerData_GetPrice(data, work->param->highLinkIds[i]);
        if (work->param->itemCount < work->prices[i]) {
            work->shortMask |= 1 << i;
        }
    }
    PassPowerData_Free(data);
}

// Slides the message's BGs in from the top or back out, and returns TRUE when they are there
static BOOL PassPowerApp_ScrollMessage(PassPowerApp *work, BOOL out) {
    BOOL finished = FALSE;

    if (!out) {
        work->messageY += 8;
        if (work->messageY >= 0) {
            work->messageY = 0;
            finished = TRUE;
        }
    } else {
        work->messageY -= 8;
        if (work->messageY <= MESSAGE_HIDDEN_Y) {
            work->messageY = MESSAGE_HIDDEN_Y;
            finished = TRUE;
        }
    }
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, work->messageY);
    GFL_BGSystemMoveBG(0, BG_MOVE_SET_Y, work->messageY);
    return finished;
}

// Puts the message's BGs behind the buttons' while they slide, or in front
static void PassPowerApp_SetMessagePriority(PassPowerApp *work, BOOL front) {
    if (!front) {
        GFL_BGSystemSetBGPriority(0, 1);
        GFL_BGSystemSetBGPriority(1, 2);
        GFL_BGSystemSetBGPriority(2, 0);
    } else {
        GFL_BGSystemSetBGPriority(0, 0);
        GFL_BGSystemSetBGPriority(1, 1);
        GFL_BGSystemSetBGPriority(2, 2);
    }
}
