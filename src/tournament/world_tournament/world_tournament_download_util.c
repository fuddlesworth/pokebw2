#include "types.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_print_message.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/hw.h"
#include "nnsys/gfd.h"
#include "pml/pml_pokemon_graphic.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_scroll_bar.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_word_set.h"
#include "tournament/world_tournament/world_tournament_download_graphic.h"
#include "tournament/world_tournament/world_tournament_download_local.h"
#include "tournament/world_tournament/world_tournament_download_save.h"
#include "tournament/world_tournament/world_tournament_download_util.h"

// The BGs, windows, messages, menus and cell actors of the Pokémon World Tournament's downloaded tournaments' screens.
// The name is ours, after the file between t_download.c and the ROM's "t_download_save.c"

// A palette, characters or a screen of the BGs to load
typedef struct {
    u8 bg;
    u8 file;
    u8 offset;
    u8 size;
} WorldTournamentDownloadBGResource;

// A resource of a set of cell actors to load: its file, and where it goes in the work's resources
typedef struct {
    s16 file;
    s16 index;
    u16 offset;
    u16 count;
} WorldTournamentDownloadObjResourceFile;

typedef struct {
    WorldTournamentDownloadObjResourceFile pltt;
    WorldTournamentDownloadObjResourceFile chars;
    WorldTournamentDownloadObjResourceFile cells;
    WorldTournamentDownloadObjResourceFile anims;
} WorldTournamentDownloadObjResource;

// Which resources a set of cell actors is drawn with, how many there are, and which array of the work holds them
typedef struct {
    s16 pltt;
    s16 chars;
    s16 cells;
    s16 count;
    s16 kind;
} WorldTournamentDownloadActorResource;

// A cell actor: its setup, and its position as an index into the work's positions
typedef struct {
    u8 anim;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unk4;
    u8 flags;
    u8 pos;
    u8 unk7;
} WorldTournamentDownloadActorData;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} WorldTournamentDownloadWindowData;

static void WorldTournamentDownloadUtil_LoadBG(WorldTournamentDownloadWork *work);
static void WorldTournamentDownloadUtil_InitWindows(WorldTournamentDownloadWork *work);
static void WorldTournamentDownloadUtil_Print(WorldTournamentDownloadWork *work, int window, int x, int y,
                                              const StringBuf *stringBuffer, u32 align, u16 color);
static void WorldTournamentDownloadUtil_ExitWindows(WorldTournamentDownloadWork *work);
static void WorldTournamentDownloadUtil_CreateActors(WorldTournamentDownloadWork *work, u32 surface,
                                                     const WorldTournamentDownloadActorData *data,
                                                     const WorldTournamentDownloadActorResource *res);
static void WorldTournamentDownloadUtil_LoadObjResource(WorldTournamentDownloadWork *work, u32 vramType,
                                                        const WorldTournamentDownloadObjResource *res);
static void WorldTournamentDownloadUtil_LoadUIResource(WorldTournamentDownloadWork *work, u32 vramType);
static void WorldTournamentDownloadUtil_InitObj(WorldTournamentDownloadWork *work);
static void WorldTournamentDownloadUtil_ExitObj(WorldTournamentDownloadWork *work);
static void WorldTournamentDownloadUtil_SetActorAnim(WorldTournamentDownloadWork *work, int kind, int index, int anim);
static s16 WorldTournamentDownloadUtil_GetPosition(WorldTournamentDownloadWork *work, u32 index);
static void WorldTournamentDownloadUtil_PrintStream(WorldTournamentDownloadWork *work, int window, int message);
static void WorldTournamentDownloadUtil_SaveListState(WorldTournamentDownloadWork *work);
static void WorldTournamentDownloadUtil_ListPrint(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void WorldTournamentDownloadUtil_ListSelect(void *work, u32 index, BOOL moved);
static void WorldTournamentDownloadUtil_ListScroll(void *work, s16 delta);
static void WorldTournamentDownloadUtil_PrintItem(WorldTournamentDownloadWork *work, u32 index, PrintWindow *window,
                                                  MessageData *messageData);
static void WorldTournamentDownloadUtil_PrintItemAt(WorldTournamentDownloadWork *work, PrintWindow *window,
                                                    PrintQueue *queue, MessageData *messageData, u32 messageId,
                                                    u16 color, int y, u32 index);
static void WorldTournamentDownloadUtil_PrintItemLine(WorldTournamentDownloadWork *work, PrintWindow *window,
                                                      PrintQueue *queue, MessageData *messageData, u32 messageId,
                                                      u32 index);
static void WorldTournamentDownloadUtil_LoadPalettes(WorldTournamentDownloadWork *work);
static void WorldTournamentDownloadUtil_ShowCursorBGs(WorldTournamentDownloadWork *work, BOOL show);
static void WorldTournamentDownloadUtil_LoadTextPalette(WorldTournamentDownloadWork *work);
static void WorldTournamentDownloadUtil_TransferTextPalette(WorldTournamentDownloadWork *work, BOOL dim);

// The tables are declared in this order for the layout of .rodata and .data
static const s16 sWorldTournamentDownloadReceivedMenuMsgs[] = { 0x32, 0x2d, 0x2e, -1 };

static const s16 sWorldTournamentDownloadSavedMenuMsgs[] = { 0x2c, 0x2d, 0x2e, -1 };

static const s16 sWorldTournamentDownloadRulesMsgs[] = { 3, 4, 5, 6 };

static const s16 sWorldTournamentDownloadSelectMenuMsgs[] = { 0x2d, 0x2e, -1, -1 };

static const WorldTournamentDownloadBGResource sWorldTournamentDownloadModeBGChars[] = {
    { 2, 4, 0 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

static const WorldTournamentDownloadBGResource sWorldTournamentDownloadModeBGScreens[] = {
    { 2, 0xc, 0 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

static const TouchRect sWorldTournamentDownloadReceivedTouchRects[] = {
    { 0xa8, 0xc0, 0xc8, 0xe0 },
    { 0xa8, 0xc0, 0xe8, 0xff },
    { TOUCH_RECT_END },
};

// The first window of each screen, and how many there are
static const s16 sWorldTournamentDownloadModeWindowRanges[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT][2] = {
    { 14, 3 },
    { 9, 5 },
    { 14, 3 },
    { 9, 5 },
};

static const s16 sWorldTournamentDownloadReturnMenuMsgs[] = { 0x10, 0x11, -1, -1 };

// The animations of the tabs, each one's idle and picked
static const s16 sWorldTournamentDownloadTabAnims[][2] = {
    { 4, 5 },
    { 6, 7 },
    { 8, 9 },
};

static const WorldTournamentDownloadActorResource sWorldTournamentDownloadButtonActorResource = {
    0, 1, 2, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON,
};

static const WorldTournamentDownloadActorResource sWorldTournamentDownloadObjActorResource = {
    3, 4, 5, WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ,
};

static const WorldTournamentDownloadBGResource sWorldTournamentDownloadBGPltts[] = {
    { 4, 1, 0, 4 },
    { 0, 0, 0, 5 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

// clang-format off
static const WorldTournamentDownloadBGResource sWorldTournamentDownloadBGScreens[] = {
    { 7, 0xd, 0 },
    { 6, 0xe, 0 },
    { 3, 8, 0 },
    { 1, 9, 0 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

// clang-format on

static const s16 sWorldTournamentDownloadDetailMsgs[] = { 0x2f, 0x30, 0x31, 0xc };

// clang-format off
static const WorldTournamentDownloadBGResource sWorldTournamentDownloadBGChars[] = {
    { 7, 5, 0 },
    { 6, 5, 0 },
    { 3, 4, 0 },
    { 1, 4, 0 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

// clang-format on

static const s16 sWorldTournamentDownloadTitleMsgs[] = { 8, 0, 9, 10, 11 };

static const s16 *sWorldTournamentDownloadMenuMsgs[] = {
    sWorldTournamentDownloadSavedMenuMsgs,
    sWorldTournamentDownloadReceivedMenuMsgs,
    sWorldTournamentDownloadReturnMenuMsgs,
    sWorldTournamentDownloadSelectMenuMsgs,
};

// The messages of the screens, each in a message box
static const s16 sWorldTournamentDownloadMessages[] = {
    0x2a, 0x2b, 0x27, 0x1d, 0x20, 0x0e, 0x15, 0x33, 0x1a, 0x19, 0x23, 0x17, 0x18,
};

static const WorldTournamentDownloadObjResource sWorldTournamentDownloadObjResource = {
    { 3, 3, 0, 6 },
    { 6, 4 },
    { 7, 5 },
    { 0xf, -1 },
};

static const FrameListCallbacks sWorldTournamentDownloadListCallbacks = {
    WorldTournamentDownloadUtil_ListPrint,
    WorldTournamentDownloadUtil_ListSelect,
    WorldTournamentDownloadUtil_ListScroll,
};

static const TouchRect sWorldTournamentDownloadDetailTouchRects[] = {
    { 0xa8, 0xc0, 0xc8, 0xe0 }, { 0xa8, 0xc0, 0xe8, 0xff }, { 0xa8, 0xc0, 0x88, 0xa0 },
    { 0xa8, 0xc0, 0xa8, 0xc0 }, { 0xa8, 0xc0, 0x08, 0x20 }, { 0xa8, 0xc0, 0x28, 0x40 },
    { 0xa8, 0xc0, 0x48, 0x60 }, { 0x20, 0xa0, 0xec, 0xff }, { TOUCH_RECT_END },
};

static const FrameListTouch sWorldTournamentDownloadListTouch[] = {
    { { 0x18, 0x2f, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x30, 0x47, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x48, 0x5f, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x60, 0x77, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x78, 0x8f, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x90, 0xa7, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x20, 0xa0, 0xec, 0xff }, FRAMELIST_TOUCH_BAR },
    { { 0xa8, 0xc0, 0x88, 0xa0 }, FRAMELIST_TOUCH_PAGE_UP },
    { { 0xa8, 0xc0, 0xa8, 0xc0 }, FRAMELIST_TOUCH_PAGE_DOWN },
    { { TOUCH_RECT_END } },
};

static const WorldTournamentDownloadWindowData sWorldTournamentDownloadSavedWindows[] = {
    { 2, 3, 5, 0x1c, 3, 2 },
    { 2, 3, 0xa, 0x1c, 3, 2 },
    { 2, 3, 0xf, 0x1c, 3, 2 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

// clang-format off
static const TouchRect sWorldTournamentDownloadSavedTouchRects[] = {
    { 0xa8, 0xc0, 0xe8, 0xff }, { 0xa8, 0xc0, 0x88, 0xa0 }, { 0xa8, 0xc0, 0xa8, 0xc0 },
    { 0x2c, 0x44, 0x08, 0xe8 }, { 0x54, 0x6c, 0x08, 0xe8 }, { 0x7c, 0x94, 0x08, 0xe8 },
    { TOUCH_RECT_END },
};

// clang-format on

// clang-format off
static const WorldTournamentDownloadWindowData sWorldTournamentDownloadReceivedWindows[] = {
    { 0, 2, 5, 0x1c, 2, 3 },
    { 0, 2, 8, 0x1c, 2, 3 },
    { 0, 2, 0xb, 0x1c, 2, 3 },
    { 0, 2, 0xe, 0x1c, 2, 3 },
    { 0, 2, 0x11, 0x1c, 2, 3 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

// clang-format on

// clang-format off
static const TouchRect sWorldTournamentDownloadSelectTouchRects[] = {
    { 0xa8, 0xc0, 0xe8, 0xff }, { 0xa8, 0xc0, 0x88, 0xa0 }, { 0xa8, 0xc0, 0xa8, 0xc0 },
    { 0x2c, 0x44, 0x08, 0xe8 }, { 0x54, 0x6c, 0x08, 0xe8 }, { 0x7c, 0x94, 0x08, 0xe8 },
    { TOUCH_RECT_END },
};

// clang-format on

// The rows and buttons of a list that doesn't scroll
static const FrameListTouch sWorldTournamentDownloadListTouchNoScroll[] = {
    { { 0x18, 0x2f, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x30, 0x47, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x48, 0x5f, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x60, 0x77, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x78, 0x8f, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0x90, 0xa7, 0x08, 0xe8 }, FRAMELIST_TOUCH_ITEM_DECIDE },
    { { 0xa8, 0xc0, 0x88, 0xa0 }, FRAMELIST_TOUCH_PAGE_UP },
    { { 0xa8, 0xc0, 0xa8, 0xc0 }, FRAMELIST_TOUCH_PAGE_DOWN },
    { { TOUCH_RECT_END } },
};

static const FrameListSetup sWorldTournamentDownloadListSetup = {
    { 2, FRAMELIST_BG_NONE, 1, 3, 0x1c, 3, 2, 0, 0x1c, 3, 2, { 0x18, 0xc, 8, 6, 4, 3 }, 2, 0x10 },
    7,
    2,
    0,
    6,
    0,
    sWorldTournamentDownloadListTouch,
};

// clang-format off
static const WorldTournamentDownloadActorData sWorldTournamentDownloadObjActors[] = {
    { 0, 0x30, 1, TRUE, 0, 1, 4 },
    { 1, 0x38, 1, TRUE, 0, 1, 0x11 },
    { 2, 0x30, 1, TRUE, 0, 1, 0x12 },
    { 4, 0x30, 1, FALSE, 0, 1, 0x18 },
    { 6, 0x30, 1, FALSE, 0, 1, 0x19 },
    { 8, 0x30, 1, FALSE, 0, 1, 0x1a },
    { 0xa, 0x30, 3, FALSE, 0, 1, 0x1b },
    { 0xa, 0x30, 3, FALSE, 0, 1, 0x1c },
    { 0xa, 0x30, 3, FALSE, 0, 1, 0x1d },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

// clang-format on

static const WorldTournamentDownloadBGResource
    *sWorldTournamentDownloadModeChars[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT] = {
        sWorldTournamentDownloadModeBGChars,
        sWorldTournamentDownloadModeBGChars,
        sWorldTournamentDownloadModeBGChars,
        sWorldTournamentDownloadModeBGChars,
    };

// The animations of the buttons, for a button pressed while it can't be, when it is pressed and when it can't be
static const s16 sWorldTournamentDownloadButtonAnims[WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT * 4] = {
    4, 0xc, 0x12, 0, 5, 0xd, 0x13, 0, 0, 8, 0xe, 0, 1, 9, 0xf, 0, 2, 0xa, 0x10, 0, 3, 0xb, 0x11, 0,
};

static const WorldTournamentDownloadWindowData
    *sWorldTournamentDownloadModeWindows[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT] = {
        sWorldTournamentDownloadSavedWindows,
        sWorldTournamentDownloadReceivedWindows,
        sWorldTournamentDownloadSavedWindows,
        sWorldTournamentDownloadReceivedWindows,
    };

static const WorldTournamentDownloadActorData sWorldTournamentDownloadButtonActors[] = {
    { 4, 0x30, 1, TRUE, 0, 1, 7 },           { 5, 0x30, 1, TRUE, 0, 1, 8 },  { 0, 0x30, 1, TRUE, 0, 1, 9 },
    { 1, 0x30, 1, TRUE, 0, 1, 10 },          { 2, 0x30, 1, FALSE, 0, 1, 7 }, { 3, 0x30, 1, FALSE, 0, 1, 8 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

static const TouchRect *sWorldTournamentDownloadTouchRects[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT] = {
    sWorldTournamentDownloadSavedTouchRects,
    sWorldTournamentDownloadReceivedTouchRects,
    sWorldTournamentDownloadSelectTouchRects,
    sWorldTournamentDownloadDetailTouchRects,
};

static const WorldTournamentDownloadBGResource
    *sWorldTournamentDownloadModeScreens[WORLD_TOURNAMENT_DOWNLOAD_MODE_COUNT] = {
        sWorldTournamentDownloadModeBGScreens,
        sWorldTournamentDownloadModeBGScreens,
        sWorldTournamentDownloadModeBGScreens,
        sWorldTournamentDownloadModeBGScreens,
    };

// clang-format off
static const WorldTournamentDownloadWindowData sWorldTournamentDownloadWindows[] = {
    { 5, 2, 3, 0x1c, 2, 2 },
    { 5, 2, 7, 0xc, 2, 2 },
    { 5, 0xf, 7, 0x10, 2, 2 },
    { 5, 2, 9, 0x1c, 6, 2 },
    { 5, 2, 0x10, 0x12, 2, 2 },
    { 5, 2, 0x12, 0x1c, 4, 2 },
    { 0, 1, 0, 0x1e, 3, 7 },
    { 0, 1, 4, 0x1e, 4, 9 },
    { 0, 1, 0x13, 0x1e, 4, 9 },
    { WORLD_TOURNAMENT_DOWNLOAD_TABLE_END },
};

// clang-format on

void WorldTournamentDownloadUtil_Nop(WorldTournamentDownloadWork *work) {
}

void WorldTournamentDownloadUtil_Init(WorldTournamentDownloadWork *work) {
    work->taskMenu = NULL;
    work->taskMenuResource = AppTaskMenuResource_Create(0, 11, work->font, work->printQueue, work->heapId);
    WorldTournamentDownloadUtil_LoadBG(work);
    WorldTournamentDownloadUtil_InitWindows(work);
    WorldTournamentDownloadUtil_InitObj(work);
    WorldTournamentDownloadUtil_LoadPalettes(work);
    WorldTournamentDownloadUtil_LoadTextPalette(work);
}

void WorldTournamentDownloadUtil_Exit(WorldTournamentDownloadWork *work) {
    WorldTournamentDownloadUtil_ExitWindows(work);
    WorldTournamentDownloadUtil_ExitObj(work);
    WorldTournamentDownloadUtil_FreeTaskMenu(work);
}

static void WorldTournamentDownloadUtil_LoadBG(WorldTournamentDownloadWork *work) {
    int i;
    const WorldTournamentDownloadBGResource *pltts = sWorldTournamentDownloadBGPltts;
    const WorldTournamentDownloadBGResource *chars = sWorldTournamentDownloadBGChars;
    const WorldTournamentDownloadBGResource *screens = sWorldTournamentDownloadBGScreens;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_T_DOWNLOAD, work->heapId);

    for (i = 0; i < 8; i++) {
        if (pltts->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, pltts->file, pltts->bg, pltts->offset, pltts->size * 32, work->heapId);
        pltts++;
    }
    for (i = 0; i < 8; i++) {
        if (chars->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->file, chars->bg, chars->offset, 0, FALSE, work->heapId);
        chars++;
    }
    for (i = 0; i < 8; i++) {
        if (screens->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screens->file, screens->bg, screens->offset, 0, FALSE,
                                                  work->heapId);
        screens++;
    }
    GFL_ArcToolFree(arc);
}

void WorldTournamentDownloadUtil_LoadModeBG(WorldTournamentDownloadWork *work, int mode) {
    int i;
    const WorldTournamentDownloadBGResource *chars = sWorldTournamentDownloadModeChars[mode];
    const WorldTournamentDownloadBGResource *screens = sWorldTournamentDownloadModeScreens[mode];
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_T_DOWNLOAD, work->heapId);

    for (i = 0; i < 8; i++) {
        if (chars->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->file, chars->bg, chars->offset, 0, FALSE, work->heapId);
        chars++;
    }
    for (i = 0; i < 8; i++) {
        if (screens->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screens->file, screens->bg, screens->offset, 0, FALSE,
                                                  work->heapId);
        screens++;
    }
    GFL_ArcToolFree(arc);
}

static void WorldTournamentDownloadUtil_InitWindows(WorldTournamentDownloadWork *work) {
    int i;
    const WorldTournamentDownloadWindowData *data = sWorldTournamentDownloadWindows;
    ArcTool *arc;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        if (data->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        BmpWindow_FlushMap(work->windows[i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
        work->mapFlushMask &= ~(1 << i);
        data++;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0xe0, 0x20, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0x120, 0x20, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 4, 0x100, 0x20, work->heapId);
    GFL_ArcToolFree(arc);
}

static void WorldTournamentDownloadUtil_Print(WorldTournamentDownloadWork *work, int window, int x, int y,
                                              const StringBuf *stringBuffer, u32 align, u16 color) {
    PrintStringAligned(&work->windows[window], work->printQueue, x, y, stringBuffer, work->font, color, align);
}

static void WorldTournamentDownloadUtil_ExitWindows(WorldTournamentDownloadWork *work) {
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        if (work->windows[i].window != NULL) {
            BmpWindow_Free(work->windows[i].window);
            work->windows[i].window = NULL;
        }
    }
    if (work->streamString != NULL) {
        GFL_StringBufFree(work->streamString);
        work->streamString = NULL;
    }
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
    }
}

void WorldTournamentDownloadUtil_ClearWindow(WorldTournamentDownloadWork *work, int window) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[window].window), 0);
    work->windows[window].flushPending = TRUE;
}

void WorldTournamentDownloadUtil_InitModeWindows(WorldTournamentDownloadWork *work, int mode) {
    int i;
    const WorldTournamentDownloadWindowData *data = sWorldTournamentDownloadModeWindows[mode];
    int first = sWorldTournamentDownloadModeWindowRanges[mode][0];

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        if (data->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        work->windows[first + i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        BmpWindow_FlushMap(work->windows[first + i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[first + i].window));
        data++;
    }
}

void WorldTournamentDownloadUtil_ExitModeWindows(WorldTournamentDownloadWork *work, int mode) {
    int i;
    s16 first = sWorldTournamentDownloadModeWindowRanges[mode][0];
    s16 count = sWorldTournamentDownloadModeWindowRanges[mode][1];

    for (i = 0; i < count; i++) {
        if (work->windows[first + i].window != NULL) {
            GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[first + i].window), 0);
            BmpWindow_ClearScreen(work->windows[first + i].window);
            BmpWindow_Free(work->windows[first + i].window);
            work->windows[first + i].window = NULL;
        }
    }
    if (mode == WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL) {
        GFL_BGSystemClearScript(0);
    } else {
        GFL_BGSystemClearScript(2);
    }
}

static void WorldTournamentDownloadUtil_CreateActors(WorldTournamentDownloadWork *work, u32 surface,
                                                     const WorldTournamentDownloadActorData *data,
                                                     const WorldTournamentDownloadActorResource *res) {
    int i;
    CellActorUnit *unit = WorldTournamentDownloadGraphic_GetCellActorUnit(work->graphic);
    CellActorSetup setup;
    CellActor **actors;
    s16 pltt, chars, cells, count;
    u32 pos;
    s16 x, y;
    BOOL visible, autoAnim;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    pltt = res->pltt;
    chars = res->chars;
    cells = res->cells;
    count = res->count;
    if (res->kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ) {
        actors = work->actors;
    } else if (res->kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON) {
        actors = work->buttons;
    }
    for (i = 0; i < count; i++) {
        if (data->anim == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        pos = data->pos * 2;
        x = WorldTournamentDownloadUtil_GetPosition(work, pos);
        y = WorldTournamentDownloadUtil_GetPosition(work, pos + 1);
        setup.x = x;
        setup.y = y;
        setup.sequence = data->anim;
        setup.priority = data->priority;
        setup.bgPriority = data->bgPriority;
        actors[i] =
            CellActor_Create(unit, work->res[chars], work->res[pltt], work->res[cells], &setup, surface, work->heapId);
        visible = FALSE;
        if (data->visible == TRUE) {
            visible = TRUE;
        }
        CellActor_SetVisible(actors[i], visible);
        autoAnim = FALSE;
        if (data->flags & 1) {
            autoAnim = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], autoAnim);
        if (data->flags & 2) {
            CellActor_SetFlip(actors[i], 1, TRUE);
        }
        if (data->flags & 4) {
            CellActor_SetFlip(actors[i], 0, TRUE);
        }
        data++;
    }
}

static void WorldTournamentDownloadUtil_LoadObjResource(WorldTournamentDownloadWork *work, u32 vramType,
                                                        const WorldTournamentDownloadObjResource *res) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_T_DOWNLOAD, work->heapId);
    CellActorUnit *unit = WorldTournamentDownloadGraphic_GetCellActorUnit(work->graphic);

    work->res[res->pltt.index] = CellActorSystem_LoadPlttRange(arc, res->pltt.file, vramType, res->pltt.offset, 0,
                                                               res->pltt.count, work->heapId);
    work->res[res->chars.index] = CellActorSystem_LoadChars(arc, res->chars.file, FALSE, vramType, work->heapId);
    work->res[res->cells.index] = CellActorSystem_LoadCellAnims(arc, res->cells.file, res->anims.file, work->heapId);
    GFL_ArcToolFree(arc);
}

static void WorldTournamentDownloadUtil_LoadUIResource(WorldTournamentDownloadWork *work, u32 vramType) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    CellActorUnit *unit = WorldTournamentDownloadGraphic_GetCellActorUnit(work->graphic);
    u32 pltt = AppMenuCommon_GetTouchBarPaletteFile();
    u32 chars = AppMenuCommon_GetTouchBarCharFile();
    u32 cells = AppMenuCommon_GetTouchBarCellFile(2);
    u32 anims = AppMenuCommon_GetTouchBarAnimFile(2);

    work->res[0] = CellActorSystem_LoadPlttRange(arc, pltt, vramType, 0x160, 0, 4, work->heapId);
    work->res[1] = CellActorSystem_LoadChars(arc, chars, FALSE, vramType, work->heapId);
    work->res[2] = CellActorSystem_LoadCellAnims(arc, cells, anims, work->heapId);
    GFL_ArcToolFree(arc);
}

static void WorldTournamentDownloadUtil_InitObj(WorldTournamentDownloadWork *work) {
    CellActorUnit *unit = WorldTournamentDownloadGraphic_GetCellActorUnit(work->graphic);

    WorldTournamentDownloadUtil_LoadObjResource(work, 0, &sWorldTournamentDownloadObjResource);
    WorldTournamentDownloadUtil_LoadUIResource(work, 0);
    WorldTournamentDownloadUtil_CreateActors(work, 0, sWorldTournamentDownloadObjActors,
                                             &sWorldTournamentDownloadObjActorResource);
    WorldTournamentDownloadUtil_CreateActors(work, 0, sWorldTournamentDownloadButtonActors,
                                             &sWorldTournamentDownloadButtonActorResource);
    GFL_NetSetIconScreen(TRUE, work->heapId);
}

static void WorldTournamentDownloadUtil_ExitObj(WorldTournamentDownloadWork *work) {
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT; i++) {
        CellActor_Delete(work->buttons[i]);
    }
    CellActorSystem_FreePltt(work->res[3]);
    CellActorSystem_FreeChars(work->res[4]);
    CellActorSystem_FreeCellAnims(work->res[5]);
    CellActorSystem_FreePltt(work->res[0]);
    CellActorSystem_FreeChars(work->res[1]);
    CellActorSystem_FreeCellAnims(work->res[2]);
}

static void WorldTournamentDownloadUtil_SetActorAnim(WorldTournamentDownloadWork *work, int kind, int index, int anim) {
    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ) {
        if (index < WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT) {
            CellActor_SetSequence(work->actors[index], anim);
            CellActor_SetAutoAnim(work->actors[index], TRUE);
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON) {
        if (index < WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT) {
            CellActor_SetSequence(work->buttons[index], anim);
            CellActor_SetAutoAnim(work->buttons[index], TRUE);
        }
    }
}

void WorldTournamentDownloadUtil_SetActorVisible(WorldTournamentDownloadWork *work, int kind, int index, BOOL visible) {
    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ) {
        if (index < WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT) {
            CellActor_SetVisible(work->actors[index], visible);
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON) {
        if (index < WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT) {
            CellActor_SetVisible(work->buttons[index], visible);
        }
    }
}

BOOL WorldTournamentDownloadUtil_IsActorAnimating(WorldTournamentDownloadWork *work, int kind, int index) {
    BOOL animating = TRUE;

    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ) {
        if (index >= WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT) {
            return FALSE;
        }
        if (CellActor_IsAnimActive(work->actors[index]) == FALSE) {
            animating = FALSE;
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON) {
        if (index >= WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT) {
            return FALSE;
        }
        if (CellActor_IsAnimActive(work->buttons[index]) == FALSE) {
            animating = FALSE;
        }
    }
    return animating;
}

static s16 WorldTournamentDownloadUtil_GetPosition(WorldTournamentDownloadWork *work, u32 index) {
    if (index >= 60) {
        return 0;
    }
    return work->objPosition[index];
}

void WorldTournamentDownloadUtil_InitTaskMenu(WorldTournamentDownloadWork *work, int type) {
    int i;
    int count = 0;
    const s16 *msgs = sWorldTournamentDownloadMenuMsgs[type];
    AppTaskMenuInit init;

    for (i = 0; i < 3; i++) {
        if (msgs[i] == -1) {
            break;
        }
        count++;
    }
    if (count > 3) {
        count = 3;
    }
    init.heapId = work->heapId;
    init.itemCount = count;
    init.items = work->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 13;
    init.height = 3;
    for (i = 0; i < count; i++) {
        work->menuItems[i].str = GFL_StringBufCreate(100, work->heapId);
        GFL_MessageDataLoadStringBuffer(work->messageData[0], msgs[i], work->menuItems[i].str);
        work->menuItems[i].color = 0x39e0;
        if (i == WORLD_TOURNAMENT_DOWNLOAD_MENU_RETURN_ITEM) {
            work->menuItems[i].type = APP_TASKMENU_ITEM_RETURN;
        } else {
            work->menuItems[i].type = 0;
        }
    }
    work->taskMenu = AppTaskMenu_Create(&init, work->taskMenuResource);
    for (i = 0; i < count; i++) {
        GFL_StringBufFree(work->menuItems[i].str);
    }
}

void WorldTournamentDownloadUtil_FreeTaskMenu(WorldTournamentDownloadWork *work) {
    if (work->taskMenu != NULL) {
        AppTaskMenu_Free(work->taskMenu);
        work->taskMenu = NULL;
    }
}

int WorldTournamentDownloadUtil_UpdateTaskMenu(WorldTournamentDownloadWork *work) {
    if (work->taskMenu == NULL) {
        return WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING;
    }
    AppTaskMenu_Update(work->taskMenu);
    if (AppTaskMenu_IsFlashFinished(work->taskMenu)) {
        return AppTaskMenu_GetCursorPosition(work->taskMenu);
    }
    return WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING;
}

static void WorldTournamentDownloadUtil_PrintStream(WorldTournamentDownloadWork *work, int window, int message) {
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
        work->stream = NULL;
    }
    if (work->streamString != NULL) {
        GFL_StringBufFree(work->streamString);
        work->streamString = NULL;
    }
    work->streamString =
        GFL_MessageDataLoadStringBufferNew(work->messageData[0], sWorldTournamentDownloadMessages[message]);
    work->stream = PrintStream_Create(work->windows[window].window, 0, 0, work->streamString, work->font,
                                      TextSpeed_GetCurrentWait(), work->tcbEx, 4, work->heapId, 15);
}

BOOL WorldTournamentDownloadUtil_UpdateMessage(WorldTournamentDownloadWork *work) {
    if (work->stream == NULL) {
        return FALSE;
    }
    KeyCursor_Update(work->keyCursor, work->stream, work->windows[WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE].window);
    if (AppPrintSystemCommon_Update(&work->printWait, work->stream) == TRUE) {
        return FALSE;
    }
    return TRUE;
}

void WorldTournamentDownloadUtil_ClearMessage(WorldTournamentDownloadWork *work, BOOL clear) {
    if (clear == FALSE) {
        GFL_BGSystemClearBG(0);
    } else {
        GFL_BGSystemClearScript(0);
    }
}

void WorldTournamentDownloadUtil_PrintMessage(WorldTournamentDownloadWork *work, int window, u32 message, BOOL stream) {
    BOOL formatted = FALSE;
    StringBuf *stringBuffer;
    StringBuf *format;
    StringBuf *name;
    WorldTournamentDownloadNetData *record;

    LoadSystemMessageBox(0, 1, 8, 0, work->heapId);
    BmpWindow_DrawFrame(work->windows[window].window, 0, 1, 8);
    BmpWindow_FlushMap(work->windows[window].window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[window].window));
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[window].window), 15);
    BmpWindow_FlushChar(work->windows[window].window);
    if (stream == FALSE) {
        switch (message) {
        case WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ENTER_PROMPT:
        case WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_ACTIONS_PROMPT:
        case WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_DELETE_PROMPT:
        case WORLD_TOURNAMENT_DOWNLOAD_MESSAGE_DELETE_CONFIRM:
            formatted = TRUE;
            break;
        }
        if (formatted == FALSE) {
            stringBuffer =
                GFL_MessageDataLoadStringBufferNew(work->messageData[0], sWorldTournamentDownloadMessages[message]);
            WorldTournamentDownloadUtil_Print(work, window, 0, 0, stringBuffer, 0, 0x440);
            GFL_StringBufFree(stringBuffer);
            return;
        }
        record = work->record;
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sWorldTournamentDownloadMessages[message]);
        name = GFL_StringBufCreate(128, work->heapId);
        stringBuffer = GFL_StringBufCreate(128, work->heapId);
        WorldTournamentDownloadSave_LoadString(work, record, WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME, name);
        GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
        GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
        WorldTournamentDownloadUtil_Print(work, window, 0, 0, stringBuffer, 0, 0x440);
        GFL_StringBufFree(format);
        GFL_StringBufFree(name);
        GFL_StringBufFree(stringBuffer);
    } else {
        WorldTournamentDownloadUtil_PrintStream(work, window, message);
    }
}

void WorldTournamentDownloadUtil_PressButton(WorldTournamentDownloadWork *work, int button, int state) {
    WorldTournamentDownloadUtil_SetActorAnim(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, button,
                                             sWorldTournamentDownloadButtonAnims[button * 4 + 1 + state]);
    if (state == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED) {
        work->objFlags |= 1 << button;
    }
}

void WorldTournamentDownloadUtil_ScrollBG(WorldTournamentDownloadWork *work) {
    // The speed of the scroll, and where it wraps around
    static const u16 sWorldTournamentDownloadBGScroll[] = { 0x40, 0x2000 };
    int y;

    work->bgScroll += sWorldTournamentDownloadBGScroll[0];
    if (work->bgScroll >= sWorldTournamentDownloadBGScroll[1]) {
        work->bgScroll = 0;
    }
    y = -(u8)(work->bgScroll >> 8);
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_Y, y);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, y);
}

void WorldTournamentDownloadUtil_PrintSlotInfo(WorldTournamentDownloadWork *work, int type, int index) {
    // The first three messages are printed below; the fourth is unused and preserves .rodata layout
    static const s16 messages[] = { 1, 2, 7, 0x24 };
    int i;
    StringBuf *name;
    StringBuf *buf;
    StringBuf *format;
    StringBuf *stringBuffer;
    WorldTournamentDownloadNetData *data;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED) {
        data = work->savedData[index];
    } else {
        data = work->receivedData[index];
    }
    for (i = 0; i < 6; i++) {
        WorldTournamentDownloadUtil_ClearWindow(work, i);
    }
    name = GFL_StringBufCreate(128, work->heapId);
    buf = GFL_StringBufCreate(128, work->heapId);
    WorldTournamentDownloadSave_LoadString(work, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME, name);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], messages[0]);
    GFL_WordSetFormatStringBuffer(work->wordSet, buf, format);
    WorldTournamentDownloadUtil_Print(work, 0, 112, 0, buf, 2, 0x31a0);
    GFL_StringBufFree(name);
    GFL_StringBufFree(format);
    GFL_StringBufFree(buf);

    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], messages[1]);
    WorldTournamentDownloadUtil_Print(work, 1, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0],
                                                      sWorldTournamentDownloadRulesMsgs[data->rules.battleType & 3]);
    WorldTournamentDownloadUtil_Print(work, 2, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_StringBufCreate(256, work->heapId);
    WorldTournamentDownloadSave_LoadString(work, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_TEXT, stringBuffer);
    WorldTournamentDownloadUtil_Print(work, 3, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], messages[2]);
    WorldTournamentDownloadUtil_Print(work, 4, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_StringBufCreate(256, work->heapId);
    WorldTournamentDownloadSave_LoadString(work, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_AUTHOR, stringBuffer);
    WorldTournamentDownloadUtil_Print(work, 5, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);
    work->record = data;
}

void WorldTournamentDownloadUtil_InitList(WorldTournamentDownloadWork *work, int mode) {
    FrameListSetup setup = sWorldTournamentDownloadListSetup;
    ArcTool *arc;
    int i;

    setup.work = work;
    WorldTournamentDownloadUtil_FreeList(work);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_T_DOWNLOAD, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 2, 0, 0, FALSE, work->heapId);
    setup.callbacks = &sWorldTournamentDownloadListCallbacks;
    setup.count = work->listCount;
    setup.cursorPos = work->listCursor[0];
    setup.scroll = work->listScroll[0];
    if (work->listCount <= 6) {
        setup.touch = sWorldTournamentDownloadListTouchNoScroll;
    }
    work->list = FrameList_Create(&setup, work->heapId);
    FrameList_LoadScreen(work->list, arc, 10, FALSE, 0);
    FrameList_LoadScreen(work->list, arc, 11, FALSE, 1);
    FrameList_LoadCursorPalette(work->list, arc, 0, 2, 2);
    GFL_ArcToolFree(arc);
    for (i = 0; i < setup.count; i++) {
        BOOL type = FALSE;

        if (WorldTournamentDownloadSave_IsSaved(work, i) == TRUE) {
            type = TRUE;
        }
        FrameList_AddItem(work->list, type, i);
    }
}

u32 WorldTournamentDownloadUtil_UpdateList(WorldTournamentDownloadWork *work) {
    u32 result = FRAMELIST_NONE;

    if (work->list != NULL) {
        result = FrameList_Main(work->list);
    }
    return result;
}

int WorldTournamentDownloadUtil_ListResult(WorldTournamentDownloadWork *work, u32 result) {
    int handled = WORLD_TOURNAMENT_DOWNLOAD_LIST_NONE;

    switch (result) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        handled = WORLD_TOURNAMENT_DOWNLOAD_LIST_DECIDED;
        break;
    case FRAMELIST_PAGE_UP:
    case FRAMELIST_CURSOR_TOP:
        WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        handled = WORLD_TOURNAMENT_DOWNLOAD_LIST_ARROW;
        break;
    case FRAMELIST_PAGE_DOWN:
    case FRAMELIST_CURSOR_BOTTOM:
        WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_DOWN,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        handled = WORLD_TOURNAMENT_DOWNLOAD_LIST_ARROW;
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        handled = WORLD_TOURNAMENT_DOWNLOAD_LIST_JUMPED;
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
        handled = WORLD_TOURNAMENT_DOWNLOAD_LIST_MOVED;
        break;
    }
    // The empty first case is kept: written as one test of 2 or 4, the code comes out 2 bytes shorter, so the
    // original seems to have handled 1 here, perhaps with code compiled out of the release build
    if (handled == WORLD_TOURNAMENT_DOWNLOAD_LIST_MOVED) {
    } else if (handled == WORLD_TOURNAMENT_DOWNLOAD_LIST_DECIDED) {
        WorldTournamentDownloadUtil_SaveListState(work);
        work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
    } else if (handled == WORLD_TOURNAMENT_DOWNLOAD_LIST_JUMPED) {
        WorldTournamentDownloadUtil_SaveListState(work);
        work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
    }
    return handled;
}

void WorldTournamentDownloadUtil_FreeList(WorldTournamentDownloadWork *work) {
    if (work->list != NULL) {
        FrameList_Free(work->list);
        work->list = NULL;
    }
}

static void WorldTournamentDownloadUtil_SaveListState(WorldTournamentDownloadWork *work) {
    if (work->list != NULL) {
        work->listPosition[0] = FrameList_GetSelected(work->list);
        work->listCursor[0] = FrameList_GetCursor(work->list);
        work->listScroll[0] = FrameList_GetScroll(work->list);
        FrameList_SetShownRows(work->list, 7);
    }
}

static void WorldTournamentDownloadUtil_ListPrint(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    WorldTournamentDownloadWork *work = data;

    WorldTournamentDownloadUtil_PrintItem(work, index, window, work->messageData[0]);
}

static void WorldTournamentDownloadUtil_ListSelect(void *data, u32 index, BOOL moved) {
    WorldTournamentDownloadWork *work = data;

    WorldTournamentDownloadUtil_SaveListState(work);
    work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
}

static void WorldTournamentDownloadUtil_ListScroll(void *data, s16 delta) {
}

static void WorldTournamentDownloadUtil_PrintItem(WorldTournamentDownloadWork *work, u32 index, PrintWindow *window,
                                                  MessageData *messageData) {
    PrintQueue *queue = FrameList_GetPrintQueue(work->list);

    WorldTournamentDownloadUtil_PrintItemLine(work, window, queue, messageData, FrameList_GetValue(work->list, index),
                                              index);
}

static void WorldTournamentDownloadUtil_PrintItemAt(WorldTournamentDownloadWork *work, PrintWindow *window,
                                                    PrintQueue *queue, MessageData *messageData, u32 messageId,
                                                    u16 color, int y, u32 index) {
    StringBuf *name;
    StringBuf *buf;
    StringBuf *format;
    WorldTournamentDownloadNetData *data = work->receivedData[index];

    name = GFL_StringBufCreate(128, work->heapId);
    buf = GFL_StringBufCreate(128, work->heapId);
    WorldTournamentDownloadSave_LoadString(work, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME, name);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, buf, format);
    PrintWindow_Print(window, queue, 0, y, buf, work->font, color);
    GFL_StringBufFree(name);
    GFL_StringBufFree(format);
    GFL_StringBufFree(buf);
}

static void WorldTournamentDownloadUtil_PrintItemLine(WorldTournamentDownloadWork *work, PrintWindow *window,
                                                      PrintQueue *queue, MessageData *messageData, u32 messageId,
                                                      u32 index) {
    WorldTournamentDownloadUtil_PrintItemAt(work, window, queue, messageData, messageId, 0x39e0, 4, index);
}

void WorldTournamentDownloadUtil_MoveCursor(WorldTournamentDownloadWork *work, int type, int pos) {
    CellActorPosition cursor;
    u32 index;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST) {
        cursor.x = WorldTournamentDownloadUtil_GetPosition(work, (pos + 18) * 2);
        index = pos + 18;
        cursor.y = WorldTournamentDownloadUtil_GetPosition(work, index * 2 + 1);
    } else {
        cursor.x = WorldTournamentDownloadUtil_GetPosition(work, (pos + 27) * 2);
        index = pos + 27;
        cursor.y = WorldTournamentDownloadUtil_GetPosition(work, index * 2 + 1);
    }
    CellActor_SetSurfacePosition(work->actors[2], &cursor, 0);
    if (!(work->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_CURSOR_KEYS)) {
        WorldTournamentDownloadUtil_SetActorAnim(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, 2);
    }
}

void WorldTournamentDownloadUtil_SetCursorKeys(WorldTournamentDownloadWork *work, BOOL active) {
    int anim;

    work->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_CURSOR_KEYS;
    anim = 2;
    if (active == TRUE) {
        anim = 3;
        work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_CURSOR_KEYS;
    }
    WorldTournamentDownloadUtil_SetActorAnim(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, anim);
}

static void WorldTournamentDownloadUtil_LoadPalettes(WorldTournamentDownloadWork *work) {
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLR(ARCID_T_DOWNLOAD, 3, &palette, work->heapId);
    u8 *colors = palette->pRawData;

    MI_CpuCopy8(colors + 0x60, work->paletteFadeFrom, 0x20);
    MI_CpuCopy8(colors + 0x80, work->paletteFadeTo, 0x20);
    GFL_HeapFree(file);
    work->paletteAnimCount = 0;
    work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PALETTE_ANIM;
}

void WorldTournamentDownloadUtil_AnimatePalette(WorldTournamentDownloadWork *work) {
    int i;
    s16 ratio;

    if (work->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PALETTE_ANIM) {
        work->paletteAnimCount += 0x400;
        if (work->paletteAnimCount >= 0x10000) {
            work->paletteAnimCount -= 0x10000;
        }
        ratio = (FX_SinCosTable_[(work->paletteAnimCount >> 4) * 2 + 1] + 0x1000) / 2;
        for (i = 0; i < 16; i++) {
            u16 from = work->paletteFadeFrom[i];
            u16 to = work->paletteFadeTo[i];
            u8 fr, fg, fb, trainer, tg, tb;
            u8 r, g, b;

            fg = (from & 0x3e0) >> 5;
            fr = from & 0x1f;
            fb = (from & 0x7c00) >> 10;
            tb = (to & 0x7c00) >> 10;
            b = fb + ((tb - fb) * ratio >> 12);
            trainer = to & 0x1f;
            r = fr + ((trainer - fr) * ratio >> 12);
            tg = (to & 0x3e0) >> 5;
            g = fg + ((tg - fg) * ratio >> 12);
            work->paletteFadeWork[i] = GX_RGB(r, g, b);
        }
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 0x80, work->paletteFadeWork, 0x20);
    }
}

void WorldTournamentDownloadUtil_SetPaletteAnim(WorldTournamentDownloadWork *work, BOOL start) {
    if (start == TRUE) {
        work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PALETTE_ANIM;
    } else {
        work->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PALETTE_ANIM;
    }
}

void WorldTournamentDownloadUtil_SetTab(WorldTournamentDownloadWork *work, int tab) {
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_TABS; i++) {
        WorldTournamentDownloadUtil_SetActorAnim(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 3,
                                                 sWorldTournamentDownloadTabAnims[i][0]);
    }
    WorldTournamentDownloadUtil_SetActorAnim(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, tab + 3,
                                             sWorldTournamentDownloadTabAnims[tab][1]);
    work->paletteAnimCount = 0;
}

void WorldTournamentDownloadUtil_ShowPageButtons(WorldTournamentDownloadWork *work, int tab) {
    BOOL show = TRUE;

    if (work->pageCount[tab] == 1) {
        show = FALSE;
    }
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, show);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 5, show);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 4, show);
}

void WorldTournamentDownloadUtil_ClampScrollBar(WorldTournamentDownloadWork *work) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(work->actors[0], &pos, 0);
    pos.y = FrameList_ClampBarPosition(work->list, pos.y);
    if (pos.y < 0x28) {
        pos.y = 0x28;
    } else if (pos.y > 0x98) {
        pos.y = 0x98;
    }
    CellActor_SetSurfacePosition(work->actors[0], &pos, 0);
}

void WorldTournamentDownloadUtil_PrintDetails(WorldTournamentDownloadWork *work, int type, int index, int tab) {
    int i;
    int none = FALSE;
    int offset;
    StringBuf *buf;
    int last;
    int row;
    StringBuf *format2;
    StringBuf *format;
    int perPage;
    int page;
    WorldTournamentDownloadNetData *data;
    u32 id;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED) {
        data = work->savedData[index];
    } else {
        data = work->receivedData[index];
    }
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL_COUNT; i++) {
        WorldTournamentDownloadUtil_ClearWindow(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL + i);
    }
    perPage = 10;
    page = work->page[tab];
    if (page == work->pageCount[tab] - 1) {
        last = work->itemCount[tab];
        perPage = last % 10;
        if (perPage == 0) {
            if (last == 0) {
                none = TRUE;
            }
            perPage = 10;
        }
    }
    offset = page * 10;
    buf = GFL_StringBufCreate(128, work->heapId);
    i = 0;
    row = 0;
    do {
        if (none == TRUE) {
            format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], 0xc);
            WorldTournamentDownloadUtil_Print(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL + row, 0, 0, format, 0,
                                              0x39e0);
            GFL_StringBufFree(format);
            break;
        }
        format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sWorldTournamentDownloadDetailMsgs[tab]);
        if (tab == WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON) {
            id = WorldTournamentDownloadSave_GetEntry(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES,
                                                      offset + 1 + i);
            WordSet_LoadSpeciesName(work->wordSet, 0, (u16)id);
        } else if (tab == WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_ITEMS) {
            id =
                WorldTournamentDownloadSave_GetEntry(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_ITEMS, offset + 1 + i);
            loadItemNameToStringBuffer(work->wordSet, 0, id);
        } else {
            id = WorldTournamentDownloadSave_GetEntry(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_MOVE, offset + 1 + i);
            loadMoveNameToStringBuffer(work->wordSet, 0, id);
        }
        GFL_WordSetFormatStringBuffer(work->wordSet, buf, format);
        WorldTournamentDownloadUtil_Print(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL + row, 0, 0, buf, 0, 0x39e0);
        GFL_StringBufFree(format);
        if (i + 1 >= perPage) {
            break;
        }
        format2 = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sWorldTournamentDownloadDetailMsgs[tab]);
        if (tab == WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON) {
            id = WorldTournamentDownloadSave_GetEntry(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES,
                                                      (i + 2) + offset);
            WordSet_LoadSpeciesName(work->wordSet, 0, (u16)id);
        } else if (tab == WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_ITEMS) {
            id = WorldTournamentDownloadSave_GetEntry(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_ITEMS,
                                                      (i + 2) + offset);
            loadItemNameToStringBuffer(work->wordSet, 0, id);
        } else {
            id = WorldTournamentDownloadSave_GetEntry(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_MOVE,
                                                      (i + 2) + offset);
            loadMoveNameToStringBuffer(work->wordSet, 0, id);
        }
        GFL_WordSetFormatStringBuffer(work->wordSet, buf, format2);
        WorldTournamentDownloadUtil_Print(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL + row, 104, 0, buf, 0, 0x39e0);
        GFL_StringBufFree(format2);
        i += 2;
        if (i >= perPage) {
            break;
        }
        row++;
    } while (row < 5);
    GFL_StringBufFree(buf);
}

void WorldTournamentDownloadUtil_CountDetails(WorldTournamentDownloadWork *work, int type, int index) {
    int i;
    WorldTournamentDownloadNetData *data;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED) {
        data = work->savedData[index];
    } else {
        data = work->receivedData[index];
    }
    work->itemCount[WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON] =
        WorldTournamentDownloadSave_CountEntries(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES);
    work->itemCount[WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_ITEMS] =
        WorldTournamentDownloadSave_CountEntries(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_ITEMS);
    work->itemCount[WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_MOVES] =
        WorldTournamentDownloadSave_CountEntries(work, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_MOVE);
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_TABS; i++) {
        int count = work->itemCount[i];

        if (count == 0) {
            work->pageCount[i] = 1;
        } else {
            int pages = count / 10;

            if (count % 10 != 0) {
                pages++;
            }
            work->pageCount[i] = pages;
        }
    }
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_TABS; i++) {
        work->page[i] = 0;
    }
}

int WorldTournamentDownloadUtil_GetTouchedPage(WorldTournamentDownloadWork *work, int tab) {
    int page = -1;
    u32 y, x;

    if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
        page = ScrollBar_GetValue(work->pageCount[tab] - 1, y, 0x20, 0xa0, 0x10);
    }
    return page;
}

BOOL WorldTournamentDownloadUtil_UpdatePageBar(WorldTournamentDownloadWork *work, int tab, int page, BOOL touch) {
    int moved = FALSE;
    CellActorPosition pos;
    u32 y, x;

    CellActor_GetSurfacePosition(work->actors[0], &pos, 0);
    if (touch == FALSE) {
        pos.y = ScrollBar_GetPosition(work->pageCount[tab] - 1, page, 0x20, 0xa0, 0x10);
    } else if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
        int diff = pos.y - y;

        if (diff < 0) {
            diff = -diff;
        }
        if (diff > 1 && pos.y != 0x28 && pos.y != 0x98) {
            moved = TRUE;
        }
        pos.y = y;
    }
    if (pos.y < 0x28) {
        pos.y = 0x28;
    } else if (pos.y > 0x98) {
        pos.y = 0x98;
    }
    CellActor_SetSurfacePosition(work->actors[0], &pos, 0);
    return moved;
}

void WorldTournamentDownloadUtil_PrintTitle(WorldTournamentDownloadWork *work, int mode, int tab) {
    StringBuf *stringBuffer;
    int index;

    WorldTournamentDownloadUtil_ClearWindow(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_TITLE);
    work->mapFlushMask |= 1 << WORLD_TOURNAMENT_DOWNLOAD_WINDOW_TITLE;
    index = 0;
    if (mode == WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED) {
        index = 1;
    } else if (mode == WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL) {
        index = tab + 2;
    }
    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], sWorldTournamentDownloadTitleMsgs[index]);
    WorldTournamentDownloadUtil_Print(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_TITLE, 0, 4, stringBuffer, 0, 0x3c40);
    GFL_StringBufFree(stringBuffer);
}

int WorldTournamentDownloadUtil_GetTouch(WorldTournamentDownloadWork *work, BOOL held, int mode) {
    if (held == FALSE) {
        return GFL_HIDGetTouchPressedRect(sWorldTournamentDownloadTouchRects[mode]);
    }
    return GFL_HIDGetTouchHeldRect(sWorldTournamentDownloadTouchRects[mode]);
}

void WorldTournamentDownloadUtil_DimScreen(WorldTournamentDownloadWork *work, BOOL show) {
    s32 brightness = 0;

    if (show == TRUE) {
        brightness = -8;
    }
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1e, brightness);
    WorldTournamentDownloadUtil_TransferTextPalette(work, show);
}

void WorldTournamentDownloadUtil_DimScreenUpload(WorldTournamentDownloadWork *work, BOOL show) {
    s32 brightness = 0;
    int offset;

    if (show == TRUE) {
        brightness = -8;
    }
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1e, brightness);
    offset = 0;
    if (show == TRUE) {
        offset = 16;
    }
    GX_LoadBGPltt(&work->textPltt[0][offset], 0xe0, 0x20);
}

void WorldTournamentDownloadUtil_PauseActors(WorldTournamentDownloadWork *work, BOOL show) {
    if (CellActor_IsVisible(work->actors[0]) == TRUE) {
        if (show == TRUE) {
            CellActor_StopAnim(work->actors[0]);
        } else {
            CellActor_StartAnim(work->actors[0]);
        }
    }
    if (CellActor_IsVisible(work->actors[2]) == TRUE) {
        if (show == TRUE) {
            CellActor_StopAnim(work->actors[2]);
        } else {
            CellActor_StartAnim(work->actors[2]);
        }
    }
}

void WorldTournamentDownloadUtil_PrintSlotName(WorldTournamentDownloadWork *work, int type, int slot) {
    WorldTournamentDownloadNetData *data;
    StringBuf *name;
    StringBuf *buf;
    StringBuf *format;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED) {
        data = work->savedData[slot];
    } else {
        data = work->receivedData[slot];
    }
    WorldTournamentDownloadUtil_ClearWindow(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_SLOT + slot);
    name = GFL_StringBufCreate(128, work->heapId);
    buf = GFL_StringBufCreate(128, work->heapId);
    WorldTournamentDownloadSave_LoadString(work, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME, name);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], 1);
    GFL_WordSetFormatStringBuffer(work->wordSet, buf, format);
    WorldTournamentDownloadUtil_Print(work, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_SLOT + slot, 0, 4, buf, 0, 0x39e2);
    GFL_StringBufFree(name);
    GFL_StringBufFree(format);
    GFL_StringBufFree(buf);
}

static void WorldTournamentDownloadUtil_ShowCursorBGs(WorldTournamentDownloadWork *work, BOOL show) {
    u8 enabled = TRUE;

    if (show == FALSE) {
        enabled = FALSE;
    }
    GFL_BGSystemSetBGEnabled(5, enabled);
    GFL_BGSystemSetBGEnabled(6, enabled);
}

void WorldTournamentDownloadUtil_UpdateCursorMode(WorldTournamentDownloadWork *work, BOOL keys, BOOL touch, BOOL hide) {
    BOOL visible;

    if (keys == FALSE && touch == FALSE) {
        if (GCTX_HIDIsUsingTouch() == TRUE) {
            visible = FALSE;
        } else if (GCTX_HIDIsUsingTouch() == FALSE) {
            visible = TRUE;
        }
    }
    if (touch == TRUE) {
        GCTX_HIDSetUsingTouch(TRUE);
        visible = FALSE;
    } else if (keys == TRUE) {
        GCTX_HIDSetUsingTouch(FALSE);
        visible = TRUE;
    }
    if (hide == TRUE) {
        visible = TRUE;
    }
    WorldTournamentDownloadUtil_ShowCursorBGs(work, visible);
    WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, visible);
}

static void WorldTournamentDownloadUtil_LoadTextPalette(WorldTournamentDownloadWork *work) {
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLR(ARCID_T_DOWNLOAD, 2, &palette, work->heapId);

    MI_CpuCopy8(palette->pRawData, work->textPltt, 0x40);
    GFL_HeapFree(file);
}

static void WorldTournamentDownloadUtil_TransferTextPalette(WorldTournamentDownloadWork *work, BOOL dim) {
    int offset = 0;

    if (dim == TRUE) {
        offset = 16;
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 0xe0, &work->textPltt[0][offset], 0x20);
}

void WorldTournamentDownloadUtil_UpdateArrows(WorldTournamentDownloadWork *work, int type, int min, int max, int pos) {
    if (type == WORLD_TOURNAMENT_DOWNLOAD_ARROWS_LIST) {
        if (!(work->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_ARROWS)) {
            if (min >= pos) {
                WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_DISABLED);
            } else {
                WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_IDLE);
            }
            if (pos >= max) {
                WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_DOWN,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_DISABLED);
            } else {
                WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_DOWN,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_IDLE);
            }
        }
    } else if (type == WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES) {
        if (!(work->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PAGE_ARROWS)) {
            if (min >= pos) {
                WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_DISABLED);
            } else {
                WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_IDLE);
            }
            if (pos >= max) {
                WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_DISABLED);
            } else {
                WorldTournamentDownloadUtil_PressButton(work, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_IDLE);
            }
        }
    }
}

BOOL WorldTournamentDownloadUtil_IsButtonDone(WorldTournamentDownloadWork *work, int noResult) {
    BOOL found = FALSE;
    s16 button = WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP;
    BOOL done = FALSE;
    u32 flags = work->objFlags;

    if (flags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_BUTTON_UP) {
        button = WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP;
        found = TRUE;
    } else if (flags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_BUTTON_DOWN) {
        button = WORLD_TOURNAMENT_DOWNLOAD_BUTTON_DOWN;
        found = TRUE;
    } else if (flags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_BUTTON_RETURN) {
        button = WORLD_TOURNAMENT_DOWNLOAD_BUTTON_RETURN;
        found = TRUE;
    } else if (flags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_BUTTON_X) {
        button = WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X;
        found = TRUE;
    } else if (flags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_BUTTON_TAB_UP) {
        button = WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP;
        found = TRUE;
    } else if (flags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_BUTTON_TAB_DOWN) {
        button = WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN;
        found = TRUE;
    }
    if (found == TRUE) {
        if (WorldTournamentDownloadUtil_IsActorAnimating(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, button) ==
            FALSE) {
            work->objFlags &= ~(1 << button);
            if (noResult == FALSE) {
                if (button == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_RETURN || button == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X) {
                    if (button == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_RETURN) {
                        work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_YES;
                    } else if (button == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X) {
                        work->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_NUMBER;
                    }
                }
            }
            done = TRUE;
        }
    }
    return done;
}

void WorldTournamentDownloadUtil_ShowSlot(WorldTournamentDownloadWork *work, int type, int slot) {
    if (type == 1) {
        WorldTournamentDownloadUtil_ShowCursorBGs(work, FALSE);
        WorldTournamentDownloadUtil_ClearWindow(work, slot + 14);
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, slot + 6, FALSE);
        WorldTournamentDownloadUtil_SetActorVisible(work, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    } else {
        WorldTournamentDownloadUtil_ShowCursorBGs(work, TRUE);
    }
}
