// The ROM names this file wf2dmap_scrdraw.c.
#include "types.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "nnsys/g2d.h"
#include "wifi/2d_map/2d_map_screen_draw.h"
#include "wifi/2d_map/2d_map_scroll.h"

// Draws the Wi-Fi Club's 2D map on a BG, named after the ROM's "wf2dmap_scrdraw.c"

// The part of the map that is written to the BG's screen, in characters: the display and one more row and column
#define WIFI_2D_MAP_SCREEN_DRAW_WIDTH 33
#define WIFI_2D_MAP_SCREEN_DRAW_HEIGHT 25

// A screen wider or taller than this is stored as blocks of this size
#define WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE 32

// Which sides of the map's screen are larger than a block
enum {
    WIFI_2D_MAP_SCREEN_DRAW_SCRN_SMALL,
    WIFI_2D_MAP_SCREEN_DRAW_SCRN_WIDE,
    WIFI_2D_MAP_SCREEN_DRAW_SCRN_TALL,
    WIFI_2D_MAP_SCREEN_DRAW_SCRN_LARGE,
};

struct Wifi2DMapScreenDraw {
    CellActorRenderer *renderer;
    void *unused;
    void *scrnBuffer;
    NNSG2dScreenData *scrn;
    u32 surface;
    u32 bg;
    // The character of the map at the BG's top left corner
    u16 scrnX;
    u16 scrnY;
};

typedef struct {
    s16 width;
    s16 height;
} Wifi2DMapScreenDrawSize;

static void Wifi2DMap_ScreenDrawSystemBGInit(void *unused, u32 bg, const Wifi2DMapScreenDrawInit *init);
static void Wifi2DMap_ScreenDrawSystemBGScroll(Wifi2DMapScreenDraw *sys, s16 x, s16 y);
static void Wifi2DMap_ScreenDrawSystemScrnWrite(void *unused, u32 bg, const NNSG2dScreenData *scrn, s16 x, s16 y);
static void Wifi2DMap_ScreenDrawSystemScrnAreaWrite(void *unused, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                                    const void *buff, u8 srcX, u8 srcY, u8 srcWidth, u8 srcHeight);
static u32 Wifi2DMap_ScreenDrawSystemScrnTypeGet(u32 width, u32 height);
static const void *Wifi2DMap_ScreenDrawSystemBlockBufferGet(const void *buff, u8 blockX, u8 blockY, u32 type, u8 width,
                                                            u8 height, Wifi2DMapScreenDrawSize *size);

Wifi2DMapScreenDraw *Wifi2DMap_ScreenDrawSystemInit(CellActorRenderer *renderer, void *unused,
                                                    const Wifi2DMapScreenDrawInit *init, u32 heapId) {
    Wifi2DMapScreenDraw *sys;

    sys = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapScreenDraw), TRUE, "wf2dmap_scrdraw.c", 104);
    sys->renderer = renderer;
    sys->unused = unused;
    sys->surface = init->surface;
    sys->bg = init->bg;
    Wifi2DMap_ScreenDrawSystemBGInit(unused, init->bg, init);
    sys->scrnBuffer = GFL_G2DIOReadNSCR(init->arcId, init->fileId, init->compressed, &sys->scrn, heapId);
    return sys;
}

void Wifi2DMap_ScreenDrawSystemExit(Wifi2DMapScreenDraw *sys) {
    GFL_HeapFree(sys->scrnBuffer);
    GFL_HeapFree(sys);
}

void Wifi2DMap_ScreenDrawSystemMain(Wifi2DMapScreenDraw *sys, const Wifi2DMapScroll *scroll) {
    s16 top;
    s16 left;
    CellActorPosition pos;

    top = Wifi2DMap_SCROLLSystemTopGet(scroll);
    left = Wifi2DMap_SCROLLSystemLeftGet(scroll);

    pos.x = left;
    pos.y = top;
    if (sys->surface == 0) {
        CellActorRenderer_SetSurfacePosition(sys->renderer, 0, &pos);
    } else {
        pos.y += 192;
        CellActorRenderer_SetSurfacePosition(sys->renderer, 1, &pos);
    }

    Wifi2DMap_ScreenDrawSystemBGScroll(sys, left, top);
}

static void Wifi2DMap_ScreenDrawSystemBGInit(void *unused, u32 bg, const Wifi2DMapScreenDrawInit *init) {
    BGSetup setup = { 0, 0, 0x1000, 0, BGRES_512x256, 0, 0, 0, 0, 0, 0, 0, 0 };

    setup.colorMode = init->colorMode;
    setup.screenBase = init->screenBase;
    setup.charBase = init->charBase;
    setup.extPaletteSlot = init->extPaletteSlot;
    setup.priority = init->priority;
    setup.areaOverflow = 0;
    setup.mosaic = init->mosaic;

    GFL_BGSystemReleaseBG(bg);
    GFL_BGSystemCreateBG(bg, &setup, BGMODE_TEXT);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
}

// Scrolls the BG within a character, and writes its screen again when the map moves by a character
static void Wifi2DMap_ScreenDrawSystemBGScroll(Wifi2DMapScreenDraw *sys, s16 x, s16 y) {
    s16 scrnX;
    s16 scrnY;
    s16 offsetX;
    s16 offsetY;

    scrnX = x / 8;
    scrnY = y / 8;
    offsetX = x % 8;
    offsetY = y % 8;

    if (scrnX != sys->scrnX || scrnY != sys->scrnY) {
        sys->scrnX = scrnX;
        sys->scrnY = scrnY;
        Wifi2DMap_ScreenDrawSystemScrnWrite(sys->unused, sys->bg, sys->scrn, -scrnX, -scrnY);
        GFL_BGSystemQueueScriptLoad(sys->bg);
    }

    GFL_BGSystemMoveBGRequest(sys->bg, BG_MOVE_SET_X, offsetX);
    GFL_BGSystemMoveBGRequest(sys->bg, BG_MOVE_SET_Y, offsetY);
}

// Writes the map with its top left corner at character (x, y) of the BG, which is negative when the map is scrolled
static void Wifi2DMap_ScreenDrawSystemScrnWrite(void *unused, u32 bg, const NNSG2dScreenData *scrn, s16 x, s16 y) {
    s16 scrnWidth;
    s16 scrnHeight;
    s16 srcX;
    s16 srcY;
    s16 width;
    s16 height;

    scrnWidth = scrn->screenWidth / 8;
    scrnHeight = scrn->screenHeight / 8;

    if (x < 0) {
        srcX = -x;
    } else {
        srcX = 0;
    }
    if (y < 0) {
        srcY = -y;
    } else {
        srcY = 0;
    }
    if (x <= 0) {
        x = 0;
    }
    if (y <= 0) {
        y = 0;
    }

    width = WIFI_2D_MAP_SCREEN_DRAW_WIDTH - x;
    height = WIFI_2D_MAP_SCREEN_DRAW_HEIGHT - y;
    if (scrnWidth < srcX + width) {
        width -= (s16)(srcX + width - scrnWidth);
    }
    if (scrnHeight < srcY + height) {
        height -= (s16)(srcY + height - scrnHeight);
    }

    GFL_BGSystemFillScriptArea(bg, 0, 0, 0, WIFI_2D_MAP_SCREEN_DRAW_WIDTH, WIFI_2D_MAP_SCREEN_DRAW_HEIGHT, 17);
    Wifi2DMap_ScreenDrawSystemScrnAreaWrite(unused, bg, x, y, width, height, scrn->rawData, srcX, srcY, scrnWidth,
                                            scrnHeight);
}

// GFL_BGSystemLoadScriptArea for a source of any size: a source stored as blocks is written block by block
static void Wifi2DMap_ScreenDrawSystemScrnAreaWrite(void *unused, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                                    const void *buff, u8 srcX, u8 srcY, u8 srcWidth, u8 srcHeight) {
    s8 restHeight;
    s8 writeHeight;
    u32 type;
    s8 restWidth;
    s8 writeWidth;
    s8 blockX;
    s8 blockY;
    s8 readX;
    s8 writeX;
    s32 offsetX;
    s32 offsetY;
    const void *blockBuffer;
    Wifi2DMapScreenDrawSize size;

    type = Wifi2DMap_ScreenDrawSystemScrnTypeGet(srcWidth, srcHeight);
    if (type == WIFI_2D_MAP_SCREEN_DRAW_SCRN_SMALL) {
        GFL_BGSystemLoadScriptArea(bg, x, y, width, height, buff, srcX, srcY, srcWidth, srcHeight);
        return;
    }

    restHeight = height;
    while (restHeight > 0) {
        offsetY = srcY % WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        if (offsetY + restHeight <= WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE) {
            writeHeight = restHeight;
            restHeight = 0;
        } else {
            writeHeight = WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE - offsetY;
            restHeight -= writeHeight;
        }
        blockY = srcY / WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;

        restWidth = width;
        readX = srcX;
        writeX = x;
        while (restWidth > 0) {
            offsetX = readX % WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
            if (offsetX + restWidth <= WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE) {
                writeWidth = restWidth;
                restWidth = 0;
            } else {
                writeWidth = WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE - offsetX;
                restWidth -= writeWidth;
            }
            blockX = readX / WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;

            blockBuffer =
                Wifi2DMap_ScreenDrawSystemBlockBufferGet(buff, blockX, blockY, type, srcWidth, srcHeight, &size);
            GFL_BGSystemLoadScriptArea(bg, writeX, y, writeWidth, writeHeight, blockBuffer, offsetX, offsetY,
                                       size.width, size.height);

            readX += writeWidth;
            writeX += writeWidth;
        }

        srcY += (u8)writeHeight;
        y += (u8)writeHeight;
    }
}

static u32 Wifi2DMap_ScreenDrawSystemScrnTypeGet(u32 width, u32 height) {
    u32 type;

    if (width <= WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE) {
        type = WIFI_2D_MAP_SCREEN_DRAW_SCRN_SMALL;
        if (height > WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE) {
            type = WIFI_2D_MAP_SCREEN_DRAW_SCRN_TALL;
        }
    } else {
        type = WIFI_2D_MAP_SCREEN_DRAW_SCRN_WIDE;
        if (height > WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE) {
            type = WIFI_2D_MAP_SCREEN_DRAW_SCRN_LARGE;
        }
    }
    return type;
}

// The screen of a block of the source, and the block's size in size
static const void *Wifi2DMap_ScreenDrawSystemBlockBufferGet(const void *buff, u8 blockX, u8 blockY, u32 type, u8 width,
                                                            u8 height, Wifi2DMapScreenDrawSize *size) {
    u16 offset;

    switch (type) {
    case WIFI_2D_MAP_SCREEN_DRAW_SCRN_SMALL:
        size->width = width;
        size->height = height;
        return buff;

    case WIFI_2D_MAP_SCREEN_DRAW_SCRN_WIDE:
        if ((blockX + 1) * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE <= width) {
            size->width = WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        } else {
            size->width = width - blockX * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        }
        size->height = height;
        return (const u8 *)buff + (s16)(height * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE * 2) * blockX;

    case WIFI_2D_MAP_SCREEN_DRAW_SCRN_TALL:
        size->width = width;
        if ((blockY + 1) * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE <= height) {
            size->height = WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        } else {
            size->height = height - blockY * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        }
        return (const u8 *)buff + (s16)(width * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE * 2) * blockY;

    case WIFI_2D_MAP_SCREEN_DRAW_SCRN_LARGE:
        if ((blockX + 1) * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE <= width) {
            size->width = WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        } else {
            size->width = width - blockX * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        }
        if ((blockY + 1) * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE <= height) {
            size->height = WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        } else {
            size->height = height - blockY * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE;
        }
        if (blockY == 0) {
            offset = 0;
            if (blockX != 0) {
                offset += WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE * 2;
            }
        } else {
            offset = width * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE * 2;
            if (blockX != 0) {
                offset += height * WIFI_2D_MAP_SCREEN_DRAW_BLOCK_SIZE * 2;
            }
        }
        return (const u8 *)buff + offset;
    }
    return NULL;
}
