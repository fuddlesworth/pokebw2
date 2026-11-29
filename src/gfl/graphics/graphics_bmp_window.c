// The ROM names this file bmp_win.c.
#include "types.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/heap/heap_area_manager.h"

// Marks a valid window
#define BMP_WINDOW_MAGIC 0x7fb2

struct BmpWindowSystem {
    HeapID heapId;
    u16 unused;
};

struct BmpWindow {
    u16 magic : 15;
    u16 colorMode : 1;
    u8 bg;
    u8 x;
    u8 y;
    // The size of the bitmap, and of the area of the screen, in tiles
    u8 sizeX;
    u8 sizeY;
    u8 width;
    u8 height;
    u8 palette;
    u16 charPosition;
    GFLBitmap *bitmap;
};

static BmpWindow *BmpWindow_CreateCore(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette, u32 charPosition,
                                       u8 colorMode);

static BmpWindowSystem *sBmpWindowSystem;

void BmpWindow_InitAllocator(HeapID heapId) {
    sBmpWindowSystem = GFL_HeapAllocate(heapId, sizeof(BmpWindowSystem), FALSE, "bmp_win.c", 79);
    sBmpWindowSystem->heapId = heapId;
}

void BmpWindow_FreeAllocator(void) {
    if (sBmpWindowSystem != NULL) {
        GFL_HeapFree(sBmpWindowSystem);
        sBmpWindowSystem = NULL;
    }
}

BmpWindow *BmpWindow_CreateDynamic(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette, u8 fromEnd) {
    u8 colorMode;
    u32 size;
    u32 pos;

    if (GFL_BGSystemGetBGColorPaletteMode(bg) == GX_BG_COLORMODE_16) {
        size = width * height;
        colorMode = GX_BG_COLORMODE_16;
    } else {
        size = width * height * 2;
        colorMode = GX_BG_COLORMODE_256;
    }
    pos = GFL_BGSystemAllocChar(bg, size * BGSYS_TILE_SIZE_16, fromEnd);
    if (pos != AREA_MANAGER_FAIL) {
        return BmpWindow_CreateCore(bg, x, y, width, height, palette, pos, colorMode);
    }
    return NULL;
}

BmpWindow *BmpWindow_CreateStatic(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette, u32 charPosition) {
    u8 colorMode;
    u32 size;

    if (GFL_BGSystemGetBGColorPaletteMode(bg) == GX_BG_COLORMODE_16) {
        size = width * height;
        colorMode = GX_BG_COLORMODE_16;
    } else {
        size = width * height * 2;
        colorMode = GX_BG_COLORMODE_256;
    }
    if (GFL_BGSystemAllocCharAt(bg, charPosition, size)) {
        return BmpWindow_CreateCore(bg, x, y, width, height, palette, charPosition, colorMode);
    }
    return NULL;
}

static BmpWindow *BmpWindow_CreateCore(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette, u32 charPosition,
                                       u8 colorMode) {
    u32 tileSize = BGSYS_TILE_SIZE_16;
    BmpWindow *window;

    if (colorMode != GX_BG_COLORMODE_16) {
        tileSize = BGSYS_TILE_SIZE_256;
    }
    window = GFL_HeapAllocate(sBmpWindowSystem->heapId, sizeof(BmpWindow), FALSE, "bmp_win.c", 213);

    window->magic = BMP_WINDOW_MAGIC;
    window->bg = bg;
    window->x = x;
    window->y = y;
    window->sizeX = width;
    window->sizeY = height;
    window->width = width;
    window->height = height;
    window->palette = palette;
    window->charPosition = charPosition;
    window->colorMode = colorMode;
    window->bitmap = GFL_BitmapCreate(width, height, tileSize, sBmpWindowSystem->heapId);
    return window;
}

void BmpWindow_Free(BmpWindow *window) {
    u32 size;

    if (window->colorMode == GX_BG_COLORMODE_16) {
        size = window->sizeX * window->sizeY;
    } else {
        size = window->sizeX * window->sizeY * 2;
    }
    GFL_BGSystemFreeCharMemory(window->bg, window->charPosition, size * BGSYS_TILE_SIZE_16);
    GFL_BitmapFree(window->bitmap);
    GFL_HeapFree(window);
}

void BmpWindow_FlushChar(BmpWindow *window) {
    u32 size = window->sizeX * window->sizeY * GFL_BGSystemGetBGBytesPerTile(window->bg);

    GFL_BGSystemLoadChar(window->bg, GFL_BitmapGetPixelData(window->bitmap), size, window->charPosition);
}

void BmpWindow_FlushMap(BmpWindow *window) {
    u16 count = window->sizeX * window->sizeY;
    u16 tile = window->charPosition;
    u16 palette = window->palette << 12;
    void *screen;
    int i;

    if (GFL_BGSystemGetBGMode(window->bg) != BGMODE_AFFINE) {
        u16 *map = GFL_HeapAllocate(HEAPID_TAIL(sBmpWindowSystem->heapId), count * 2, FALSE, "bmp_win.c", 307);

        for (i = 0; i < count; i++) {
            map[i] = tile | palette;
            tile++;
        }
        screen = map;
    } else {
        u8 *map = GFL_HeapAllocate(HEAPID_TAIL(sBmpWindowSystem->heapId), count, FALSE, "bmp_win.c", 318);

        for (i = 0; i < count; i++) {
            map[i] = tile;
            tile++;
        }
        screen = map;
    }
    GFL_BGSystemLoadScriptArea(window->bg, window->x, window->y, window->width, window->height, screen, 0, 0,
                               window->sizeX, window->sizeY);
    GFL_HeapFree(screen);
}

void BmpWindow_MakeFrameScreen(BmpWindow *window, u16 frameChar, u8 palette) {
    u16 paletteBits;

    if (GFL_BGSystemGetBGMode(window->bg) != BGMODE_AFFINE) {
        paletteBits = palette << 12;
    } else {
        paletteBits = 0;
    }
    GFL_BGSystemFillScriptArea(window->bg, paletteBits | frameChar, window->x - 1, window->y - 1, 1, 1,
                               BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(window->bg, paletteBits | (frameChar + 1), window->x, window->y - 1, window->width, 1,
                               BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(window->bg, paletteBits | (frameChar + 2), window->x + window->width, window->y - 1, 1,
                               1, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(window->bg, paletteBits | (frameChar + 3), window->x - 1, window->y, 1, window->height,
                               BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(window->bg, paletteBits | (frameChar + 4), window->x + window->width, window->y, 1,
                               window->height, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(window->bg, paletteBits | (frameChar + 5), window->x - 1, window->y + window->height, 1,
                               1, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(window->bg, paletteBits | (frameChar + 6), window->x, window->y + window->height,
                               window->width, 1, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(window->bg, paletteBits | (frameChar + 7), window->x + window->width,
                               window->y + window->height, 1, 1, BGSYS_FILL_TILE_PALETTE);
}

void BmpWindow_ClearScreen(BmpWindow *window) {
    GFL_BGSystemFillScriptArea(window->bg, 0, window->x, window->y, window->sizeX, window->sizeY, 0);
}

u8 BmpWindow_GetBGIndex(BmpWindow *window) {
    return window->bg;
}

u8 BmpWindow_GetSizeX(BmpWindow *window) {
    return window->sizeX;
}

u8 BmpWindow_GetSizeY(BmpWindow *window) {
    return window->sizeY;
}

u8 BmpWindow_GetWidth1(BmpWindow *window) {
    return window->width;
}

u8 BmpWindow_GetHeight2(BmpWindow *window) {
    return window->height;
}

u8 BmpWindow_GetPositionX(BmpWindow *window) {
    return window->x;
}

u8 BmpWindow_GetPositionY(BmpWindow *window) {
    return window->y;
}

u16 BmpWindow_GetCharPosition(BmpWindow *window) {
    return window->charPosition;
}

GFLBitmap *BmpWindow_GetBitmap(BmpWindow *window) {
    return window->bitmap;
}

u8 BmpWindow_GetPalette(BmpWindow *window) {
    return window->palette;
}

void BmpWindow_SetPositionX(BmpWindow *window, u8 x) {
    window->x = x;
}

void BmpWindow_SetPositionY(BmpWindow *window, u8 y) {
    window->y = y;
}

void BmpWindow_SetHeight2(BmpWindow *window, u8 height) {
    window->height = height;
}

void BmpWindow_SetPalette(BmpWindow *window, u8 palette) {
    window->palette = palette;
}
