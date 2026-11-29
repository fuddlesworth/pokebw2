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

static void WorldTournamentDownloadUtil_LoadBG(TDownloadWork *wk);
static void WorldTournamentDownloadUtil_InitWindows(TDownloadWork *wk);
static void WorldTournamentDownloadUtil_Print(TDownloadWork *wk, int window, int x, int y, const StrBuf *stringBuffer,
                                              u32 align, u16 color);
static void WorldTournamentDownloadUtil_ExitWindows(TDownloadWork *wk);
static void WorldTournamentDownloadUtil_CreateActors(TDownloadWork *wk, u32 surface,
                                                     const WorldTournamentDownloadActorData *data,
                                                     const WorldTournamentDownloadActorResource *res);
static void WorldTournamentDownloadUtil_LoadObjResource(TDownloadWork *wk, u32 vramType,
                                                        const WorldTournamentDownloadObjResource *res);
static void WorldTournamentDownloadUtil_LoadUIResource(TDownloadWork *wk, u32 vramType);
static void WorldTournamentDownloadUtil_InitObj(TDownloadWork *wk);
static void WorldTournamentDownloadUtil_ExitObj(TDownloadWork *wk);
static void WorldTournamentDownloadUtil_SetActorAnim(TDownloadWork *wk, int kind, int index, int anim);
static s16 WorldTournamentDownloadUtil_GetPosition(TDownloadWork *wk, u32 index);
static void WorldTournamentDownloadUtil_PrintStream(TDownloadWork *wk, int window, int message);
static void WorldTournamentDownloadUtil_SaveListState(TDownloadWork *wk);
static void WorldTournamentDownloadUtil_ListPrint(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void WorldTournamentDownloadUtil_ListSelect(void *work, u32 index, BOOL moved);
static void WorldTournamentDownloadUtil_ListScroll(void *work, s16 delta);
static void WorldTournamentDownloadUtil_PrintItem(TDownloadWork *wk, u32 index, PrintWindow *window, MsgData *msgData);
static void WorldTournamentDownloadUtil_PrintItemAt(TDownloadWork *wk, PrintWindow *window, PrintQueue *queue,
                                                    MsgData *msgData, u32 msgId, u16 color, int y, u32 index);
static void WorldTournamentDownloadUtil_PrintItemLine(TDownloadWork *wk, PrintWindow *window, PrintQueue *queue,
                                                      MsgData *msgData, u32 msgId, u32 index);
static void WorldTournamentDownloadUtil_LoadPalettes(TDownloadWork *wk);
static void WorldTournamentDownloadUtil_ShowCursorBGs(TDownloadWork *wk, BOOL show);
static void WorldTournamentDownloadUtil_LoadTextPalette(TDownloadWork *wk);
static void WorldTournamentDownloadUtil_TransferTextPalette(TDownloadWork *wk, BOOL dim);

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

void WorldTournamentDownloadUtil_Nop(TDownloadWork *wk) {
}

void WorldTournamentDownloadUtil_Init(TDownloadWork *wk) {
    wk->taskMenu = NULL;
    wk->taskMenuResource = AppTaskMenuResource_Create(0, 11, wk->font, wk->printQueue, wk->heapId);
    WorldTournamentDownloadUtil_LoadBG(wk);
    WorldTournamentDownloadUtil_InitWindows(wk);
    WorldTournamentDownloadUtil_InitObj(wk);
    WorldTournamentDownloadUtil_LoadPalettes(wk);
    WorldTournamentDownloadUtil_LoadTextPalette(wk);
}

void WorldTournamentDownloadUtil_Exit(TDownloadWork *wk) {
    WorldTournamentDownloadUtil_ExitWindows(wk);
    WorldTournamentDownloadUtil_ExitObj(wk);
    WorldTournamentDownloadUtil_FreeTaskMenu(wk);
}

static void WorldTournamentDownloadUtil_LoadBG(TDownloadWork *wk) {
    int i;
    const WorldTournamentDownloadBGResource *pltts = sWorldTournamentDownloadBGPltts;
    const WorldTournamentDownloadBGResource *chars = sWorldTournamentDownloadBGChars;
    const WorldTournamentDownloadBGResource *screens = sWorldTournamentDownloadBGScreens;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_T_DOWNLOAD, wk->heapId);

    for (i = 0; i < 8; i++) {
        if (pltts->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, pltts->file, pltts->bg, pltts->offset, pltts->size * 32, wk->heapId);
        pltts++;
    }
    for (i = 0; i < 8; i++) {
        if (chars->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->file, chars->bg, chars->offset, 0, FALSE, wk->heapId);
        chars++;
    }
    for (i = 0; i < 8; i++) {
        if (screens->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screens->file, screens->bg, screens->offset, 0, FALSE,
                                                  wk->heapId);
        screens++;
    }
    GFL_ArcToolFree(arc);
}

void WorldTournamentDownloadUtil_LoadModeBG(TDownloadWork *wk, int mode) {
    int i;
    const WorldTournamentDownloadBGResource *chars = sWorldTournamentDownloadModeChars[mode];
    const WorldTournamentDownloadBGResource *screens = sWorldTournamentDownloadModeScreens[mode];
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_T_DOWNLOAD, wk->heapId);

    for (i = 0; i < 8; i++) {
        if (chars->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->file, chars->bg, chars->offset, 0, FALSE, wk->heapId);
        chars++;
    }
    for (i = 0; i < 8; i++) {
        if (screens->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screens->file, screens->bg, screens->offset, 0, FALSE,
                                                  wk->heapId);
        screens++;
    }
    GFL_ArcToolFree(arc);
}

static void WorldTournamentDownloadUtil_InitWindows(TDownloadWork *wk) {
    int i;
    const WorldTournamentDownloadWindowData *data = sWorldTournamentDownloadWindows;
    ArcTool *arc;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        if (data->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        wk->windows[i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        BmpWindow_FlushMap(wk->windows[i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(wk->windows[i].window));
        wk->mapFlushMask &= ~(1 << i);
        data++;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0xe0, 0x20, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0x120, 0x20, wk->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 4, 0x100, 0x20, wk->heapId);
    GFL_ArcToolFree(arc);
}

static void WorldTournamentDownloadUtil_Print(TDownloadWork *wk, int window, int x, int y, const StrBuf *stringBuffer,
                                              u32 align, u16 color) {
    PrintStringAligned(&wk->windows[window], wk->printQueue, x, y, stringBuffer, wk->font, color, align);
}

static void WorldTournamentDownloadUtil_ExitWindows(TDownloadWork *wk) {
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        if (wk->windows[i].window != NULL) {
            BmpWindow_Free(wk->windows[i].window);
            wk->windows[i].window = NULL;
        }
    }
    if (wk->streamString != NULL) {
        GFL_StringBufFree(wk->streamString);
        wk->streamString = NULL;
    }
    if (wk->stream != NULL) {
        PrintStream_Delete(wk->stream);
        wk->stream = NULL;
    }
}

void WorldTournamentDownloadUtil_ClearWindow(TDownloadWork *wk, int window) {
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[window].window), 0);
    wk->windows[window].flushPending = TRUE;
}

void WorldTournamentDownloadUtil_InitModeWindows(TDownloadWork *wk, int mode) {
    int i;
    const WorldTournamentDownloadWindowData *data = sWorldTournamentDownloadModeWindows[mode];
    int first = sWorldTournamentDownloadModeWindowRanges[mode][0];

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_COUNT; i++) {
        if (data->bg == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        wk->windows[first + i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        BmpWindow_FlushMap(wk->windows[first + i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(wk->windows[first + i].window));
        data++;
    }
}

void WorldTournamentDownloadUtil_ExitModeWindows(TDownloadWork *wk, int mode) {
    int i;
    s16 first = sWorldTournamentDownloadModeWindowRanges[mode][0];
    s16 count = sWorldTournamentDownloadModeWindowRanges[mode][1];

    for (i = 0; i < count; i++) {
        if (wk->windows[first + i].window != NULL) {
            GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[first + i].window), 0);
            BmpWindow_ClearScreen(wk->windows[first + i].window);
            BmpWindow_Free(wk->windows[first + i].window);
            wk->windows[first + i].window = NULL;
        }
    }
    if (mode == WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL) {
        GFL_BGSystemClearScript(0);
    } else {
        GFL_BGSystemClearScript(2);
    }
}

static void WorldTournamentDownloadUtil_CreateActors(TDownloadWork *wk, u32 surface,
                                                     const WorldTournamentDownloadActorData *data,
                                                     const WorldTournamentDownloadActorResource *res) {
    int i;
    CellActorUnit *unit = WorldTournamentDownloadGraphic_GetCellActorUnit(wk->graphic);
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
        actors = wk->actors;
    } else if (res->kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON) {
        actors = wk->buttons;
    }
    for (i = 0; i < count; i++) {
        if (data->anim == WORLD_TOURNAMENT_DOWNLOAD_TABLE_END) {
            break;
        }
        pos = data->pos * 2;
        x = WorldTournamentDownloadUtil_GetPosition(wk, pos);
        y = WorldTournamentDownloadUtil_GetPosition(wk, pos + 1);
        setup.x = x;
        setup.y = y;
        setup.sequence = data->anim;
        setup.priority = data->priority;
        setup.bgPriority = data->bgPriority;
        actors[i] = CellActor_Create(unit, wk->res[chars], wk->res[pltt], wk->res[cells], &setup, surface, wk->heapId);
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

static void WorldTournamentDownloadUtil_LoadObjResource(TDownloadWork *wk, u32 vramType,
                                                        const WorldTournamentDownloadObjResource *res) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_T_DOWNLOAD, wk->heapId);
    CellActorUnit *unit = WorldTournamentDownloadGraphic_GetCellActorUnit(wk->graphic);

    wk->res[res->pltt.index] =
        CellActorSystem_LoadPlttRange(arc, res->pltt.file, vramType, res->pltt.offset, 0, res->pltt.count, wk->heapId);
    wk->res[res->chars.index] = CellActorSystem_LoadChars(arc, res->chars.file, FALSE, vramType, wk->heapId);
    wk->res[res->cells.index] = CellActorSystem_LoadCellAnims(arc, res->cells.file, res->anims.file, wk->heapId);
    GFL_ArcToolFree(arc);
}

static void WorldTournamentDownloadUtil_LoadUIResource(TDownloadWork *wk, u32 vramType) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), wk->heapId);
    CellActorUnit *unit = WorldTournamentDownloadGraphic_GetCellActorUnit(wk->graphic);
    u32 pltt = AppMenuCommon_GetTouchBarPaletteFile();
    u32 chars = AppMenuCommon_GetTouchBarCharFile();
    u32 cells = AppMenuCommon_GetTouchBarCellFile(2);
    u32 anims = AppMenuCommon_GetTouchBarAnimFile(2);

    wk->res[0] = CellActorSystem_LoadPlttRange(arc, pltt, vramType, 0x160, 0, 4, wk->heapId);
    wk->res[1] = CellActorSystem_LoadChars(arc, chars, FALSE, vramType, wk->heapId);
    wk->res[2] = CellActorSystem_LoadCellAnims(arc, cells, anims, wk->heapId);
    GFL_ArcToolFree(arc);
}

static void WorldTournamentDownloadUtil_InitObj(TDownloadWork *wk) {
    CellActorUnit *unit = WorldTournamentDownloadGraphic_GetCellActorUnit(wk->graphic);

    WorldTournamentDownloadUtil_LoadObjResource(wk, 0, &sWorldTournamentDownloadObjResource);
    WorldTournamentDownloadUtil_LoadUIResource(wk, 0);
    WorldTournamentDownloadUtil_CreateActors(wk, 0, sWorldTournamentDownloadObjActors,
                                             &sWorldTournamentDownloadObjActorResource);
    WorldTournamentDownloadUtil_CreateActors(wk, 0, sWorldTournamentDownloadButtonActors,
                                             &sWorldTournamentDownloadButtonActorResource);
    GFL_NetSetIconScreen(TRUE, wk->heapId);
}

static void WorldTournamentDownloadUtil_ExitObj(TDownloadWork *wk) {
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT; i++) {
        CellActor_Delete(wk->actors[i]);
    }
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT; i++) {
        CellActor_Delete(wk->buttons[i]);
    }
    CellActorSystem_FreePltt(wk->res[3]);
    CellActorSystem_FreeChars(wk->res[4]);
    CellActorSystem_FreeCellAnims(wk->res[5]);
    CellActorSystem_FreePltt(wk->res[0]);
    CellActorSystem_FreeChars(wk->res[1]);
    CellActorSystem_FreeCellAnims(wk->res[2]);
}

static void WorldTournamentDownloadUtil_SetActorAnim(TDownloadWork *wk, int kind, int index, int anim) {
    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ) {
        if (index < WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT) {
            CellActor_SetSequence(wk->actors[index], anim);
            CellActor_SetAutoAnim(wk->actors[index], TRUE);
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON) {
        if (index < WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT) {
            CellActor_SetSequence(wk->buttons[index], anim);
            CellActor_SetAutoAnim(wk->buttons[index], TRUE);
        }
    }
}

void WorldTournamentDownloadUtil_SetActorVisible(TDownloadWork *wk, int kind, int index, BOOL visible) {
    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ) {
        if (index < WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT) {
            CellActor_SetVisible(wk->actors[index], visible);
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON) {
        if (index < WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT) {
            CellActor_SetVisible(wk->buttons[index], visible);
        }
    }
}

BOOL WorldTournamentDownloadUtil_IsActorAnimating(TDownloadWork *wk, int kind, int index) {
    BOOL animating = TRUE;

    if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ) {
        if (index >= WORLD_TOURNAMENT_DOWNLOAD_OBJ_COUNT) {
            return FALSE;
        }
        if (CellActor_IsAnimActive(wk->actors[index]) == FALSE) {
            animating = FALSE;
        }
    } else if (kind == WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON) {
        if (index >= WORLD_TOURNAMENT_DOWNLOAD_BUTTON_COUNT) {
            return FALSE;
        }
        if (CellActor_IsAnimActive(wk->buttons[index]) == FALSE) {
            animating = FALSE;
        }
    }
    return animating;
}

static s16 WorldTournamentDownloadUtil_GetPosition(TDownloadWork *wk, u32 index) {
    if (index >= 60) {
        return 0;
    }
    return wk->objPosition[index];
}

void WorldTournamentDownloadUtil_InitTaskMenu(TDownloadWork *wk, int type) {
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
    init.heapId = wk->heapId;
    init.itemCount = count;
    init.items = wk->menuItems;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 13;
    init.height = 3;
    for (i = 0; i < count; i++) {
        wk->menuItems[i].str = GFL_StringBufCreate(100, wk->heapId);
        GFL_MessageDataLoadStringBuffer(wk->msgData[0], msgs[i], wk->menuItems[i].str);
        wk->menuItems[i].color = 0x39e0;
        if (i == WORLD_TOURNAMENT_DOWNLOAD_MENU_RETURN_ITEM) {
            wk->menuItems[i].type = APP_TASKMENU_ITEM_RETURN;
        } else {
            wk->menuItems[i].type = 0;
        }
    }
    wk->taskMenu = AppTaskMenu_Create(&init, wk->taskMenuResource);
    for (i = 0; i < count; i++) {
        GFL_StringBufFree(wk->menuItems[i].str);
    }
}

void WorldTournamentDownloadUtil_FreeTaskMenu(TDownloadWork *wk) {
    if (wk->taskMenu != NULL) {
        AppTaskMenu_Free(wk->taskMenu);
        wk->taskMenu = NULL;
    }
}

int WorldTournamentDownloadUtil_UpdateTaskMenu(TDownloadWork *wk) {
    if (wk->taskMenu == NULL) {
        return WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING;
    }
    AppTaskMenu_Update(wk->taskMenu);
    if (AppTaskMenu_IsFlashFinished(wk->taskMenu)) {
        return AppTaskMenu_GetCursorPosition(wk->taskMenu);
    }
    return WORLD_TOURNAMENT_DOWNLOAD_MENU_PENDING;
}

static void WorldTournamentDownloadUtil_PrintStream(TDownloadWork *wk, int window, int message) {
    if (wk->stream != NULL) {
        PrintStream_Delete(wk->stream);
        wk->stream = NULL;
    }
    if (wk->streamString != NULL) {
        GFL_StringBufFree(wk->streamString);
        wk->streamString = NULL;
    }
    wk->streamString = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], sWorldTournamentDownloadMessages[message]);
    wk->stream = PrintStream_Create(wk->windows[window].window, 0, 0, wk->streamString, wk->font,
                                    TextSpeed_GetCurrentWait(), wk->tcbEx, 4, wk->heapId, 15);
}

BOOL WorldTournamentDownloadUtil_UpdateMessage(TDownloadWork *wk) {
    if (wk->stream == NULL) {
        return FALSE;
    }
    KeyCursor_Update(wk->keyCursor, wk->stream, wk->windows[WORLD_TOURNAMENT_DOWNLOAD_WINDOW_MESSAGE].window);
    if (AppPrintSystemCommon_Update(&wk->printWait, wk->stream) == TRUE) {
        return FALSE;
    }
    return TRUE;
}

void WorldTournamentDownloadUtil_ClearMessage(TDownloadWork *wk, BOOL clear) {
    if (clear == FALSE) {
        GFL_BGSystemClearBG(0);
    } else {
        GFL_BGSystemClearScript(0);
    }
}

void WorldTournamentDownloadUtil_PrintMessage(TDownloadWork *wk, int window, u32 message, BOOL stream) {
    BOOL formatted = FALSE;
    StrBuf *stringBuffer;
    StrBuf *format;
    StrBuf *name;
    WorldTournamentDownloadNetData *record;

    LoadSystemMessageBox(0, 1, 8, 0, wk->heapId);
    BmpWindow_DrawFrame(wk->windows[window].window, 0, 1, 8);
    BmpWindow_FlushMap(wk->windows[window].window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(wk->windows[window].window));
    GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[window].window), 15);
    BmpWindow_FlushChar(wk->windows[window].window);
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
                GFL_MessageDataLoadStringBufferNew(wk->msgData[0], sWorldTournamentDownloadMessages[message]);
            WorldTournamentDownloadUtil_Print(wk, window, 0, 0, stringBuffer, 0, 0x440);
            GFL_StringBufFree(stringBuffer);
            return;
        }
        record = wk->record;
        format = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], sWorldTournamentDownloadMessages[message]);
        name = GFL_StringBufCreate(128, wk->heapId);
        stringBuffer = GFL_StringBufCreate(128, wk->heapId);
        WorldTournamentDownloadSave_LoadString(wk, record, WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME, name);
        GFL_WordSetSetStringBuffer(wk->wordSet, 0, name, 0, 1, 2);
        GFL_WordSetFormatStringBuffer(wk->wordSet, stringBuffer, format);
        WorldTournamentDownloadUtil_Print(wk, window, 0, 0, stringBuffer, 0, 0x440);
        GFL_StringBufFree(format);
        GFL_StringBufFree(name);
        GFL_StringBufFree(stringBuffer);
    } else {
        WorldTournamentDownloadUtil_PrintStream(wk, window, message);
    }
}

void WorldTournamentDownloadUtil_PressButton(TDownloadWork *wk, int button, int state) {
    WorldTournamentDownloadUtil_SetActorAnim(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, button,
                                             sWorldTournamentDownloadButtonAnims[button * 4 + 1 + state]);
    if (state == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED) {
        wk->objFlags |= 1 << button;
    }
}

void WorldTournamentDownloadUtil_ScrollBG(TDownloadWork *wk) {
    // The speed of the scroll, and where it wraps around
    static const u16 sWorldTournamentDownloadBGScroll[] = { 0x40, 0x2000 };
    int y;

    wk->bgScroll += sWorldTournamentDownloadBGScroll[0];
    if (wk->bgScroll >= sWorldTournamentDownloadBGScroll[1]) {
        wk->bgScroll = 0;
    }
    y = -(u8)(wk->bgScroll >> 8);
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_Y, y);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, y);
}

void WorldTournamentDownloadUtil_PrintSlotInfo(TDownloadWork *wk, int type, int index) {
    // The first three messages are printed below; the fourth is unused and preserves .rodata layout
    static const s16 messages[] = { 1, 2, 7, 0x24 };
    int i;
    StrBuf *name;
    StrBuf *buf;
    StrBuf *format;
    StrBuf *stringBuffer;
    WorldTournamentDownloadNetData *data;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED) {
        data = wk->savedData[index];
    } else {
        data = wk->receivedData[index];
    }
    for (i = 0; i < 6; i++) {
        WorldTournamentDownloadUtil_ClearWindow(wk, i);
    }
    name = GFL_StringBufCreate(128, wk->heapId);
    buf = GFL_StringBufCreate(128, wk->heapId);
    WorldTournamentDownloadSave_LoadString(wk, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME, name);
    GFL_WordSetSetStringBuffer(wk->wordSet, 0, name, 0, 1, 2);
    format = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], messages[0]);
    GFL_WordSetFormatStringBuffer(wk->wordSet, buf, format);
    WorldTournamentDownloadUtil_Print(wk, 0, 112, 0, buf, 2, 0x31a0);
    GFL_StringBufFree(name);
    GFL_StringBufFree(format);
    GFL_StringBufFree(buf);

    stringBuffer = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], messages[1]);
    WorldTournamentDownloadUtil_Print(wk, 1, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_MessageDataLoadStringBufferNew(wk->msgData[0],
                                                      sWorldTournamentDownloadRulesMsgs[data->rules.battleType & 3]);
    WorldTournamentDownloadUtil_Print(wk, 2, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_StringBufCreate(256, wk->heapId);
    WorldTournamentDownloadSave_LoadString(wk, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_TEXT, stringBuffer);
    WorldTournamentDownloadUtil_Print(wk, 3, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], messages[2]);
    WorldTournamentDownloadUtil_Print(wk, 4, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_StringBufCreate(256, wk->heapId);
    WorldTournamentDownloadSave_LoadString(wk, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_AUTHOR, stringBuffer);
    WorldTournamentDownloadUtil_Print(wk, 5, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);
    wk->record = data;
}

void WorldTournamentDownloadUtil_InitList(TDownloadWork *wk, int mode) {
    FrameListSetup setup = sWorldTournamentDownloadListSetup;
    ArcTool *arc;
    int i;

    setup.work = wk;
    WorldTournamentDownloadUtil_FreeList(wk);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_T_DOWNLOAD, wk->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 2, 0, 0, FALSE, wk->heapId);
    setup.callbacks = &sWorldTournamentDownloadListCallbacks;
    setup.count = wk->listCount;
    setup.cursorPos = wk->listCursor[0];
    setup.scroll = wk->listScroll[0];
    if (wk->listCount <= 6) {
        setup.touch = sWorldTournamentDownloadListTouchNoScroll;
    }
    wk->list = FrameList_Create(&setup, wk->heapId);
    FrameList_LoadScreen(wk->list, arc, 10, FALSE, 0);
    FrameList_LoadScreen(wk->list, arc, 11, FALSE, 1);
    FrameList_LoadCursorPalette(wk->list, arc, 0, 2, 2);
    GFL_ArcToolFree(arc);
    for (i = 0; i < setup.count; i++) {
        BOOL type = FALSE;

        if (WorldTournamentDownloadSave_IsSaved(wk, i) == TRUE) {
            type = TRUE;
        }
        FrameList_AddItem(wk->list, type, i);
    }
}

u32 WorldTournamentDownloadUtil_UpdateList(TDownloadWork *wk) {
    u32 result = FRAMELIST_NONE;

    if (wk->list != NULL) {
        result = FrameList_Main(wk->list);
    }
    return result;
}

int WorldTournamentDownloadUtil_ListResult(TDownloadWork *wk, u32 result) {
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
        WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP,
                                                WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_PRESSED);
        handled = WORLD_TOURNAMENT_DOWNLOAD_LIST_ARROW;
        break;
    case FRAMELIST_PAGE_DOWN:
    case FRAMELIST_CURSOR_BOTTOM:
        WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_DOWN,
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
        WorldTournamentDownloadUtil_SaveListState(wk);
        wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
    } else if (handled == WORLD_TOURNAMENT_DOWNLOAD_LIST_JUMPED) {
        WorldTournamentDownloadUtil_SaveListState(wk);
        wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
    }
    return handled;
}

void WorldTournamentDownloadUtil_FreeList(TDownloadWork *wk) {
    if (wk->list != NULL) {
        FrameList_Free(wk->list);
        wk->list = NULL;
    }
}

static void WorldTournamentDownloadUtil_SaveListState(TDownloadWork *wk) {
    if (wk->list != NULL) {
        wk->listPosition[0] = FrameList_GetSelected(wk->list);
        wk->listCursor[0] = FrameList_GetCursor(wk->list);
        wk->listScroll[0] = FrameList_GetScroll(wk->list);
        FrameList_SetShownRows(wk->list, 7);
    }
}

static void WorldTournamentDownloadUtil_ListPrint(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    TDownloadWork *wk = work;

    WorldTournamentDownloadUtil_PrintItem(wk, index, window, wk->msgData[0]);
}

static void WorldTournamentDownloadUtil_ListSelect(void *work, u32 index, BOOL moved) {
    TDownloadWork *wk = work;

    WorldTournamentDownloadUtil_SaveListState(wk);
    wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_MOVED;
}

static void WorldTournamentDownloadUtil_ListScroll(void *work, s16 delta) {
}

static void WorldTournamentDownloadUtil_PrintItem(TDownloadWork *wk, u32 index, PrintWindow *window, MsgData *msgData) {
    PrintQueue *queue = FrameList_GetPrintQueue(wk->list);

    WorldTournamentDownloadUtil_PrintItemLine(wk, window, queue, msgData, FrameList_GetValue(wk->list, index), index);
}

static void WorldTournamentDownloadUtil_PrintItemAt(TDownloadWork *wk, PrintWindow *window, PrintQueue *queue,
                                                    MsgData *msgData, u32 msgId, u16 color, int y, u32 index) {
    StrBuf *name;
    StrBuf *buf;
    StrBuf *format;
    WorldTournamentDownloadNetData *data = wk->receivedData[index];

    name = GFL_StringBufCreate(128, wk->heapId);
    buf = GFL_StringBufCreate(128, wk->heapId);
    WorldTournamentDownloadSave_LoadString(wk, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME, name);
    GFL_WordSetSetStringBuffer(wk->wordSet, 0, name, 0, 1, 2);
    format = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], 1);
    GFL_WordSetFormatStringBuffer(wk->wordSet, buf, format);
    PrintWindow_Print(window, queue, 0, y, buf, wk->font, color);
    GFL_StringBufFree(name);
    GFL_StringBufFree(format);
    GFL_StringBufFree(buf);
}

static void WorldTournamentDownloadUtil_PrintItemLine(TDownloadWork *wk, PrintWindow *window, PrintQueue *queue,
                                                      MsgData *msgData, u32 msgId, u32 index) {
    WorldTournamentDownloadUtil_PrintItemAt(wk, window, queue, msgData, msgId, 0x39e0, 4, index);
}

void WorldTournamentDownloadUtil_MoveCursor(TDownloadWork *wk, int type, int pos) {
    CellActorPosition cursor;
    u32 index;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_CURSOR_LIST) {
        cursor.x = WorldTournamentDownloadUtil_GetPosition(wk, (pos + 18) * 2);
        index = pos + 18;
        cursor.y = WorldTournamentDownloadUtil_GetPosition(wk, index * 2 + 1);
    } else {
        cursor.x = WorldTournamentDownloadUtil_GetPosition(wk, (pos + 27) * 2);
        index = pos + 27;
        cursor.y = WorldTournamentDownloadUtil_GetPosition(wk, index * 2 + 1);
    }
    CellActor_SetSurfacePosition(wk->actors[2], &cursor, 0);
    if (!(wk->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_CURSOR_KEYS)) {
        WorldTournamentDownloadUtil_SetActorAnim(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, 2);
    }
}

void WorldTournamentDownloadUtil_SetCursorKeys(TDownloadWork *wk, BOOL active) {
    int anim;

    wk->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_CURSOR_KEYS;
    anim = 2;
    if (active == TRUE) {
        anim = 3;
        wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_CURSOR_KEYS;
    }
    WorldTournamentDownloadUtil_SetActorAnim(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, anim);
}

static void WorldTournamentDownloadUtil_LoadPalettes(TDownloadWork *wk) {
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLR(ARCID_T_DOWNLOAD, 3, &palette, wk->heapId);
    u8 *colors = palette->pRawData;

    MI_CpuCopy8(colors + 0x60, wk->paletteFadeFrom, 0x20);
    MI_CpuCopy8(colors + 0x80, wk->paletteFadeTo, 0x20);
    GFL_HeapFree(file);
    wk->paletteAnimCount = 0;
    wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PALETTE_ANIM;
}

void WorldTournamentDownloadUtil_AnimatePalette(TDownloadWork *wk) {
    int i;
    s16 ratio;

    if (wk->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PALETTE_ANIM) {
        wk->paletteAnimCount += 0x400;
        if (wk->paletteAnimCount >= 0x10000) {
            wk->paletteAnimCount -= 0x10000;
        }
        ratio = (FX_SinCosTable_[(wk->paletteAnimCount >> 4) * 2 + 1] + 0x1000) / 2;
        for (i = 0; i < 16; i++) {
            u16 from = wk->paletteFadeFrom[i];
            u16 to = wk->paletteFadeTo[i];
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
            wk->paletteFadeWork[i] = GX_RGB(r, g, b);
        }
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 0x80, wk->paletteFadeWork, 0x20);
    }
}

void WorldTournamentDownloadUtil_SetPaletteAnim(TDownloadWork *wk, BOOL start) {
    if (start == TRUE) {
        wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PALETTE_ANIM;
    } else {
        wk->objFlags &= ~WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PALETTE_ANIM;
    }
}

void WorldTournamentDownloadUtil_SetTab(TDownloadWork *wk, int tab) {
    int i;

    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_TABS; i++) {
        WorldTournamentDownloadUtil_SetActorAnim(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, i + 3,
                                                 sWorldTournamentDownloadTabAnims[i][0]);
    }
    WorldTournamentDownloadUtil_SetActorAnim(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, tab + 3,
                                             sWorldTournamentDownloadTabAnims[tab][1]);
    wk->paletteAnimCount = 0;
}

void WorldTournamentDownloadUtil_ShowPageButtons(TDownloadWork *wk, int tab) {
    BOOL show = TRUE;

    if (wk->pageCount[tab] == 1) {
        show = FALSE;
    }
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 0, show);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 5, show);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, 4, show);
}

void WorldTournamentDownloadUtil_ClampScrollBar(TDownloadWork *wk) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(wk->actors[0], &pos, 0);
    pos.y = FrameList_ClampBarPosition(wk->list, pos.y);
    if (pos.y < 0x28) {
        pos.y = 0x28;
    } else if (pos.y > 0x98) {
        pos.y = 0x98;
    }
    CellActor_SetSurfacePosition(wk->actors[0], &pos, 0);
}

void WorldTournamentDownloadUtil_PrintDetails(TDownloadWork *wk, int type, int index, int tab) {
    int i;
    int none = FALSE;
    int offset;
    StrBuf *buf;
    int last;
    int row;
    StrBuf *format2;
    StrBuf *format;
    int perPage;
    int page;
    WorldTournamentDownloadNetData *data;
    u32 id;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED) {
        data = wk->savedData[index];
    } else {
        data = wk->receivedData[index];
    }
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL_COUNT; i++) {
        WorldTournamentDownloadUtil_ClearWindow(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL + i);
    }
    perPage = 10;
    page = wk->page[tab];
    if (page == wk->pageCount[tab] - 1) {
        last = wk->itemCount[tab];
        perPage = last % 10;
        if (perPage == 0) {
            if (last == 0) {
                none = TRUE;
            }
            perPage = 10;
        }
    }
    offset = page * 10;
    buf = GFL_StringBufCreate(128, wk->heapId);
    i = 0;
    row = 0;
    do {
        if (none == TRUE) {
            format = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], 0xc);
            WorldTournamentDownloadUtil_Print(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL + row, 0, 0, format, 0,
                                              0x39e0);
            GFL_StringBufFree(format);
            break;
        }
        format = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], sWorldTournamentDownloadDetailMsgs[tab]);
        if (tab == WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON) {
            id =
                WorldTournamentDownloadSave_GetEntry(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES, offset + 1 + i);
            WordSet_LoadSpeciesName(wk->wordSet, 0, (u16)id);
        } else if (tab == WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_ITEMS) {
            id = WorldTournamentDownloadSave_GetEntry(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_ITEMS, offset + 1 + i);
            loadItemNameToStringBuffer(wk->wordSet, 0, id);
        } else {
            id = WorldTournamentDownloadSave_GetEntry(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_MOVE, offset + 1 + i);
            loadMoveNameToStringBuffer(wk->wordSet, 0, id);
        }
        GFL_WordSetFormatStringBuffer(wk->wordSet, buf, format);
        WorldTournamentDownloadUtil_Print(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL + row, 0, 0, buf, 0, 0x39e0);
        GFL_StringBufFree(format);
        if (i + 1 >= perPage) {
            break;
        }
        format2 = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], sWorldTournamentDownloadDetailMsgs[tab]);
        if (tab == WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON) {
            id = WorldTournamentDownloadSave_GetEntry(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES,
                                                      (i + 2) + offset);
            WordSet_LoadSpeciesName(wk->wordSet, 0, (u16)id);
        } else if (tab == WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_ITEMS) {
            id =
                WorldTournamentDownloadSave_GetEntry(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_ITEMS, (i + 2) + offset);
            loadItemNameToStringBuffer(wk->wordSet, 0, id);
        } else {
            id = WorldTournamentDownloadSave_GetEntry(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_MOVE, (i + 2) + offset);
            loadMoveNameToStringBuffer(wk->wordSet, 0, id);
        }
        GFL_WordSetFormatStringBuffer(wk->wordSet, buf, format2);
        WorldTournamentDownloadUtil_Print(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_DETAIL + row, 104, 0, buf, 0, 0x39e0);
        GFL_StringBufFree(format2);
        i += 2;
        if (i >= perPage) {
            break;
        }
        row++;
    } while (row < 5);
    GFL_StringBufFree(buf);
}

void WorldTournamentDownloadUtil_CountDetails(TDownloadWork *wk, int type, int index) {
    int i;
    WorldTournamentDownloadNetData *data;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED) {
        data = wk->savedData[index];
    } else {
        data = wk->receivedData[index];
    }
    wk->itemCount[WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_POKEMON] =
        WorldTournamentDownloadSave_CountEntries(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_SPECIES);
    wk->itemCount[WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_ITEMS] =
        WorldTournamentDownloadSave_CountEntries(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_ITEMS);
    wk->itemCount[WORLD_TOURNAMENT_DOWNLOAD_TAB_BANNED_MOVES] =
        WorldTournamentDownloadSave_CountEntries(wk, data, WORLD_TOURNAMENT_DOWNLOAD_ENTRY_MOVE);
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_TABS; i++) {
        int count = wk->itemCount[i];

        if (count == 0) {
            wk->pageCount[i] = 1;
        } else {
            int pages = count / 10;

            if (count % 10 != 0) {
                pages++;
            }
            wk->pageCount[i] = pages;
        }
    }
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_TABS; i++) {
        wk->page[i] = 0;
    }
}

int WorldTournamentDownloadUtil_GetTouchedPage(TDownloadWork *wk, int tab) {
    int page = -1;
    u32 y, x;

    if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
        page = ScrollBar_GetValue(wk->pageCount[tab] - 1, y, 0x20, 0xa0, 0x10);
    }
    return page;
}

BOOL WorldTournamentDownloadUtil_UpdatePageBar(TDownloadWork *wk, int tab, int page, BOOL touch) {
    int moved = FALSE;
    CellActorPosition pos;
    u32 y, x;

    CellActor_GetSurfacePosition(wk->actors[0], &pos, 0);
    if (touch == FALSE) {
        pos.y = ScrollBar_GetPosition(wk->pageCount[tab] - 1, page, 0x20, 0xa0, 0x10);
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
    CellActor_SetSurfacePosition(wk->actors[0], &pos, 0);
    return moved;
}

void WorldTournamentDownloadUtil_PrintTitle(TDownloadWork *wk, int mode, int tab) {
    StrBuf *stringBuffer;
    int index;

    WorldTournamentDownloadUtil_ClearWindow(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_TITLE);
    wk->mapFlushMask |= 1 << WORLD_TOURNAMENT_DOWNLOAD_WINDOW_TITLE;
    index = 0;
    if (mode == WORLD_TOURNAMENT_DOWNLOAD_MODE_RECEIVED) {
        index = 1;
    } else if (mode == WORLD_TOURNAMENT_DOWNLOAD_MODE_DETAIL) {
        index = tab + 2;
    }
    stringBuffer = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], sWorldTournamentDownloadTitleMsgs[index]);
    WorldTournamentDownloadUtil_Print(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_TITLE, 0, 4, stringBuffer, 0, 0x3c40);
    GFL_StringBufFree(stringBuffer);
}

int WorldTournamentDownloadUtil_GetTouch(TDownloadWork *wk, BOOL held, int mode) {
    if (held == FALSE) {
        return GFL_HIDGetTouchPressedRect(sWorldTournamentDownloadTouchRects[mode]);
    }
    return GFL_HIDGetTouchHeldRect(sWorldTournamentDownloadTouchRects[mode]);
}

void WorldTournamentDownloadUtil_DimScreen(TDownloadWork *wk, BOOL show) {
    s32 brightness = 0;

    if (show == TRUE) {
        brightness = -8;
    }
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x1e, brightness);
    WorldTournamentDownloadUtil_TransferTextPalette(wk, show);
}

void WorldTournamentDownloadUtil_DimScreenUpload(TDownloadWork *wk, BOOL show) {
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
    GX_LoadBGPltt(&wk->textPltt[0][offset], 0xe0, 0x20);
}

void WorldTournamentDownloadUtil_PauseActors(TDownloadWork *wk, BOOL show) {
    if (CellActor_IsVisible(wk->actors[0]) == TRUE) {
        if (show == TRUE) {
            CellActor_StopAnim(wk->actors[0]);
        } else {
            CellActor_StartAnim(wk->actors[0]);
        }
    }
    if (CellActor_IsVisible(wk->actors[2]) == TRUE) {
        if (show == TRUE) {
            CellActor_StopAnim(wk->actors[2]);
        } else {
            CellActor_StartAnim(wk->actors[2]);
        }
    }
}

void WorldTournamentDownloadUtil_PrintSlotName(TDownloadWork *wk, int type, int slot) {
    WorldTournamentDownloadNetData *data;
    StrBuf *name;
    StrBuf *buf;
    StrBuf *format;

    if (type == WORLD_TOURNAMENT_DOWNLOAD_SOURCE_SAVED) {
        data = wk->savedData[slot];
    } else {
        data = wk->receivedData[slot];
    }
    WorldTournamentDownloadUtil_ClearWindow(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_SLOT + slot);
    name = GFL_StringBufCreate(128, wk->heapId);
    buf = GFL_StringBufCreate(128, wk->heapId);
    WorldTournamentDownloadSave_LoadString(wk, data, WORLD_TOURNAMENT_DOWNLOAD_STRING_NAME, name);
    GFL_WordSetSetStringBuffer(wk->wordSet, 0, name, 0, 1, 2);
    format = GFL_MessageDataLoadStringBufferNew(wk->msgData[0], 1);
    GFL_WordSetFormatStringBuffer(wk->wordSet, buf, format);
    WorldTournamentDownloadUtil_Print(wk, WORLD_TOURNAMENT_DOWNLOAD_WINDOW_SLOT + slot, 0, 4, buf, 0, 0x39e2);
    GFL_StringBufFree(name);
    GFL_StringBufFree(format);
    GFL_StringBufFree(buf);
}

static void WorldTournamentDownloadUtil_ShowCursorBGs(TDownloadWork *wk, BOOL show) {
    u8 enabled = TRUE;

    if (show == FALSE) {
        enabled = FALSE;
    }
    GFL_BGSystemSetBGEnabled(5, enabled);
    GFL_BGSystemSetBGEnabled(6, enabled);
}

void WorldTournamentDownloadUtil_UpdateCursorMode(TDownloadWork *wk, BOOL keys, BOOL touch, BOOL hide) {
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
    WorldTournamentDownloadUtil_ShowCursorBGs(wk, visible);
    WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, visible);
}

static void WorldTournamentDownloadUtil_LoadTextPalette(TDownloadWork *wk) {
    NNSG2dPaletteData *palette;
    void *file = GFL_G2DIOReadNCLR(ARCID_T_DOWNLOAD, 2, &palette, wk->heapId);

    MI_CpuCopy8(palette->pRawData, wk->textPltt, 0x40);
    GFL_HeapFree(file);
}

static void WorldTournamentDownloadUtil_TransferTextPalette(TDownloadWork *wk, BOOL dim) {
    int offset = 0;

    if (dim == TRUE) {
        offset = 16;
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 0xe0, &wk->textPltt[0][offset], 0x20);
}

void WorldTournamentDownloadUtil_UpdateArrows(TDownloadWork *wk, int type, int min, int max, int pos) {
    if (type == WORLD_TOURNAMENT_DOWNLOAD_ARROWS_LIST) {
        if (!(wk->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_LIST_ARROWS)) {
            if (min >= pos) {
                WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_DISABLED);
            } else {
                WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_IDLE);
            }
            if (pos >= max) {
                WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_DOWN,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_DISABLED);
            } else {
                WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_DOWN,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_IDLE);
            }
        }
    } else if (type == WORLD_TOURNAMENT_DOWNLOAD_ARROWS_PAGES) {
        if (!(wk->objFlags & WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_PAGE_ARROWS)) {
            if (min >= pos) {
                WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_DISABLED);
            } else {
                WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_DOWN,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_IDLE);
            }
            if (pos >= max) {
                WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_DISABLED);
            } else {
                WorldTournamentDownloadUtil_PressButton(wk, WORLD_TOURNAMENT_DOWNLOAD_BUTTON_TAB_UP,
                                                        WORLD_TOURNAMENT_DOWNLOAD_BUTTON_STATE_IDLE);
            }
        }
    }
}

BOOL WorldTournamentDownloadUtil_IsButtonDone(TDownloadWork *wk, int noResult) {
    BOOL found = FALSE;
    s16 button = WORLD_TOURNAMENT_DOWNLOAD_BUTTON_UP;
    BOOL done = FALSE;
    u32 flags = wk->objFlags;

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
        if (WorldTournamentDownloadUtil_IsActorAnimating(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_BUTTON, button) == FALSE) {
            wk->objFlags &= ~(1 << button);
            if (noResult == FALSE) {
                if (button == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_RETURN || button == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X) {
                    if (button == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_RETURN) {
                        wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_YES;
                    } else if (button == WORLD_TOURNAMENT_DOWNLOAD_BUTTON_X) {
                        wk->objFlags |= WORLD_TOURNAMENT_DOWNLOAD_OBJ_FLAG_NUMBER;
                    }
                }
            }
            done = TRUE;
        }
    }
    return done;
}

void WorldTournamentDownloadUtil_ShowSlot(TDownloadWork *wk, int type, int slot) {
    if (type == 1) {
        WorldTournamentDownloadUtil_ShowCursorBGs(wk, FALSE);
        WorldTournamentDownloadUtil_ClearWindow(wk, slot + 14);
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, slot + 6, FALSE);
        WorldTournamentDownloadUtil_SetActorVisible(wk, WORLD_TOURNAMENT_DOWNLOAD_ACTOR_OBJ, 2, FALSE);
    } else {
        WorldTournamentDownloadUtil_ShowCursorBGs(wk, TRUE);
    }
}
