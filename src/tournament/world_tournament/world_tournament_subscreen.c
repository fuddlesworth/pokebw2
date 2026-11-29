// The ROM names this file wbt_subscreen.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_subscreen.h"

// The Pokémon World Tournament's touch screen, named after the ROM's "wbt_subscreen.c": the tournament's name and
// battle style, centered on the sub screen, over a background from archive 245. The names are ours

// The most entries a table of resources can have before its terminator
#define RESOURCE_MAX 4

// Ends a table of resources or of windows, in its first field
#define TABLE_END 0xff

enum {
    WINDOW_TOURNAMENT,
    WINDOW_STYLE,
    WINDOW_MAX,
};

typedef void (*WorldTournamentSubscreenFunction)(WorldTournamentSubscreen *work);

typedef struct {
    BmpWindow *window;
    u32 unused;
} WorldTournamentSubscreenWindow;

struct WorldTournamentSubscreen {
    WorldTournamentSubscreenFunction func;
    u32 unk04;
    u16 heapId;
    u32 unk0C;
    u32 unk10;
    // The characters of BG 6 that were allocated, a position and size that CHAR_POSITION and CHAR_SIZE take apart.
    // Never set
    u32 bg6Chars;
    GameSystem *gsys;
    Font *font;
    WorldTournamentSubscreenWindow windows[WINDOW_MAX];
    u32 unk30;
};

// A palette, character or screen file to load: for a palette, a PALTYPE_* and an offset and size in palettes, and
// for characters or a screen, a BG and an offset in characters (size is unused)
typedef struct {
    u8 target;
    u8 fileId;
    u8 offset;
    u8 size;
} WorldTournamentSubscreenResource;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} WorldTournamentSubscreenWindowSetup;

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} WorldTournamentSubscreenBGSetup;

static void WorldTournamentSubscreen_SetFunction(WorldTournamentSubscreen *work, WorldTournamentSubscreenFunction func);
static void WorldTournamentSubscreen_Init(WorldTournamentSubscreen *work);
static void WorldTournamentSubscreen_Exit(WorldTournamentSubscreen *work);
static void WorldTournamentSubscreen_FunctionNone(WorldTournamentSubscreen *work);
static void WorldTournamentSubscreen_InitBG(WorldTournamentSubscreen *work);
static void WorldTournamentSubscreen_LoadGraphics(WorldTournamentSubscreen *work);
static void WorldTournamentSubscreen_CreateWindows(WorldTournamentSubscreen *work);
static void WorldTournamentSubscreen_PrintCentered(WorldTournamentSubscreen *work, u32 window, s32 x, s32 y,
                                                   StringBuf *stringBuffer);
static void WorldTournamentSubscreen_FreeWindows(WorldTournamentSubscreen *work);
static void WorldTournamentSubscreen_PrintTournament(WorldTournamentSubscreen *work);
static void WorldTournamentSubscreen_InitWirelessIcons(WorldTournamentSubscreen *work);

static const WorldTournamentSubscreenResource sWorldTournamentSubscreenPalettes[] = {
    { PALTYPE_SUB_BG, 0, 0, 3 },
    { TABLE_END },
};

static const WorldTournamentSubscreenResource sWorldTournamentSubscreenChars[] = {
    { 6, 3, 0 },
    { TABLE_END },
};

static const WorldTournamentSubscreenResource sWorldTournamentSubscreenScreens[] = {
    { 5, 8, 0 },
    { 6, 7, 0 },
    { TABLE_END },
};

static const WorldTournamentSubscreenWindowSetup sWorldTournamentSubscreenWindows[] = {
    { 4, 2, 4, 28, 2, 2 },
    { 4, 2, 17, 28, 2, 2 },
    { TABLE_END },
};

static const WorldTournamentSubscreenBGSetup sWorldTournamentSubscreenBGSetups[] = {
    { 4,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6800), GX_BG_CHARBASE(0x04000), 0x2000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 5,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7000), GX_BG_CHARBASE(0x00000), 0x4000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
    { 6,
      { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7800), GX_BG_CHARBASE(0x00000), 0x4000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      BGMODE_TEXT,
      TRUE },
};

static void WorldTournamentSubscreen_SetFunction(WorldTournamentSubscreen *work,
                                                 WorldTournamentSubscreenFunction func) {
    work->func = func;
}

static void WorldTournamentSubscreen_Init(WorldTournamentSubscreen *work) {
    WorldTournamentSubscreen_InitBG(work);
    WorldTournamentSubscreen_LoadGraphics(work);
    WorldTournamentSubscreen_CreateWindows(work);
    WorldTournamentSubscreen_PrintTournament(work);
    WorldTournamentSubscreen_InitWirelessIcons(work);
    WorldTournamentSubscreen_SetFunction(work, WorldTournamentSubscreen_FunctionNone);
}

static void WorldTournamentSubscreen_Exit(WorldTournamentSubscreen *work) {
    GFL_BGSystemFreeCharMemory(6, CHAR_POSITION(work->bg6Chars), CHAR_SIZE(work->bg6Chars));
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemSetBGEnabled(4, FALSE);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemSetBGEnabled(6, FALSE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
    WorldTournamentSubscreen_FreeWindows(work);
}

static void WorldTournamentSubscreen_FunctionNone(WorldTournamentSubscreen *work) {
}

WorldTournamentSubscreen *WorldTournamentSubscreen_Create(CGearSettings *saveData, FieldSubscreen *subscreen,
                                                          GameSystem *gsys) {
    WorldTournamentSubscreen *work =
        GFL_HeapAllocate(HEAPID_FIELD_MAP, sizeof(WorldTournamentSubscreen), TRUE, "wbt_subscreen.c", 426);
    work->heapId = HEAPID_FIELD_MAP;
    work->gsys = gsys;
    WorldTournamentSubscreen_Init(work);
    return work;
}

void WorldTournamentSubscreen_Update(WorldTournamentSubscreen *work) {
    if (work->func != NULL) {
        work->func(work);
    }
    WirelessScanDwc_GetStatus(GameData_GetWifiList(GSYS_GetGameData(work->gsys)));
}

void WorldTournamentSubscreen_Draw(WorldTournamentSubscreen *work) {
}

void WorldTournamentSubscreen_Free(WorldTournamentSubscreen *work) {
    WorldTournamentSubscreen_Exit(work);
    G2S_BlendNone();
    GFL_HeapFree(work);
}

static void WorldTournamentSubscreen_InitBG(WorldTournamentSubscreen *work) {
    int i;

    // The sub engine's BGs
    for (i = 4; i <= 7; i++) {
        GFL_BGSystemSetBGEnabled(i, FALSE);
    }
    for (i = 0; i < NELEMS(sWorldTournamentSubscreenBGSetups); i++) {
        const WorldTournamentSubscreenBGSetup *bgSetup = &sWorldTournamentSubscreenBGSetups[i];
        u32 bg = bgSetup->bg;
        GFL_BGSystemCreateBG(bg, &bgSetup->setup, bgSetup->mode);
        GFL_BGSystemClearBG(bg);
        GFL_BGSystemSetBGEnabled(bg, bgSetup->enabled);
    }
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
}

static void WorldTournamentSubscreen_LoadGraphics(WorldTournamentSubscreen *work) {
    int i;
    const WorldTournamentSubscreenResource *palette = sWorldTournamentSubscreenPalettes;
    const WorldTournamentSubscreenResource *chars = sWorldTournamentSubscreenChars;
    const WorldTournamentSubscreenResource *screens = sWorldTournamentSubscreenScreens;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WBT_SUBSCREEN, work->heapId);

    for (i = 0; i < RESOURCE_MAX; i++) {
        if (palette->target == TABLE_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, palette->fileId, palette->target, palette->offset * 32, palette->size * 32,
                                    work->heapId);
        palette++;
    }
    for (i = 0; i < RESOURCE_MAX; i++) {
        if (chars->target == TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->fileId, chars->target, chars->offset, 0, FALSE, work->heapId);
        chars++;
    }
    for (i = 0; i < RESOURCE_MAX; i++) {
        if (screens->target == TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screens->fileId, screens->target, screens->offset, 0, FALSE,
                                                  work->heapId);
        screens++;
    }
    GFL_ArcToolFree(arc);
}

static void WorldTournamentSubscreen_CreateWindows(WorldTournamentSubscreen *work) {
    int i;
    const WorldTournamentSubscreenWindowSetup *setup = sWorldTournamentSubscreenWindows;

    for (i = 0; i < WINDOW_MAX; i++) {
        if (setup->bg == TABLE_END) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
        setup++;
    }
}

// Prints a string centered on x
static void WorldTournamentSubscreen_PrintCentered(WorldTournamentSubscreen *work, u32 window, s32 x, s32 y,
                                                   StringBuf *stringBuffer) {
    u32 halfWidth = GFL_FontGetBlockWidth(stringBuffer, work->font, 0) / 2;

    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(work->windows[window].window), x - halfWidth, y, stringBuffer,
                                   work->font, PRINT_COLOR(15, 14, 0));
    BmpWindow_FlushMap(work->windows[window].window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[window].window));
    BmpWindow_FlushChar(work->windows[window].window);
}

static void WorldTournamentSubscreen_FreeWindows(WorldTournamentSubscreen *work) {
    int i;

    for (i = 0; i < WINDOW_MAX; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
    GFL_FontFree(work->font);
}

static void WorldTournamentSubscreen_PrintTournament(WorldTournamentSubscreen *work) {
    StringBuf *stringBuffer;
    WorldTournamentSystem **sys = GameData_GetWorldTournamentSystemPtr(GSYS_GetGameData(work->gsys));

    if (sys == NULL || *sys == NULL) {
        return;
    }

    stringBuffer = GFL_StringBufCreate(128, work->heapId);
    WorldTournamentSystem_LoadTournamentName(*sys, WorldTournamentSystem_GetTournament(*sys), stringBuffer);
    WorldTournamentSubscreen_PrintCentered(work, WINDOW_TOURNAMENT, 112, 0, stringBuffer);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_StringBufCreate(128, work->heapId);
    WorldTournamentStyle_LoadName(WorldTournamentSystem_GetStyle(*sys), stringBuffer);
    WorldTournamentSubscreen_PrintCentered(work, WINDOW_STYLE, 112, 0, stringBuffer);
    GFL_StringBufFree(stringBuffer);
}

static void WorldTournamentSubscreen_InitWirelessIcons(WorldTournamentSubscreen *work) {
    GFL_NetSetIconScreen(FALSE, work->heapId);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}
