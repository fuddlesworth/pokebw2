// The ROM names this file bg_sys.c.
#include "types.h"
#include "gfl/gfl_calculation_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/heap/heap_area_manager.h"
#include "gfl/net/net_gfl_net.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/mi.h"
#include "nitro/os.h"

// A BG of either engine
struct BGSystemBG {
    // The screen buffer, which is copied to VRAM at screenOffset map entries, or NULL
    void *screen;
    u32 screenSize;
    u32 screenOffset;
    int x;
    int y;
    u8 mode;
    u8 resolution;
    u8 colorMode;
    u8 tileSize;
    // The affine transform of an affine or extended BG
    u16 rotation;
    fx32 scaleX;
    fx32 scaleY;
    int centerX;
    int centerY;
};

struct BGSystem {
    HeapID heapId;
    u16 unused;
    // The BGs, as bits, whose transform or screen buffer is sent at the next update
    u16 transformRequests;
    u16 screenRequests;
    BGSystemBG bgs[BGSYS_BG_COUNT];
    // The characters allocated in each engine's BG VRAM, in blocks of 0x20 bytes, which hold the screens too
    AreaManager *charAreas[2];
    // Where each BG's characters and screen are in VRAM, in bytes, and the size of its characters
    u32 charBase[BGSYS_BG_COUNT];
    u32 screenBase[BGSYS_BG_COUNT];
    u32 charSize[BGSYS_BG_COUNT];
};

static u8 GFL_BGSystemCalculationScreenSizeMode(u8 resolution, u8 mode);
static void GFL_BGSystemGetTileDimensions(u8 resolution, u8 *width, u8 *height);
static void GFL_BGSystemAdjustBGMoveCoord(BGSystemBG *bg, u32 op, int value);
static void GFL_BGSystemSetBGTransformIdentity(u8 bg);
static void GFL_BGSystemTransferUncomp(const void *src, void *dest, u32 size);
static void GFL_BGSystemUploadScript(u8 bg, const void *src, u32 offset, u32 size);
static void GFL_BGSystemLoadCharCore(u8 bg, const void *src, u32 size, u32 offset);
static void GFL_BGSystemUploadChar(u8 bg, const void *src, u32 offset, u32 size);
static u16 GFL_BGSystemConvCoordsToTileIndex(u8 x, u8 y, u8 resolution);
static u16 GFL_BGSystemConvCoordsToTileIndexEx(u8 x, u8 y, u8 width, u8 height);
static void GFL_BGSystemLoadScriptArea_TEXT(BGSystemBG *bg, u8 x, u8 y, u8 width, u8 height, const u16 *src, u8 srcX,
                                            u8 srcY, u8 srcWidth, u8 srcHeight, u8 large);
static void GFL_BGSystemLoadScriptArea_AFFINE(BGSystemBG *bg, u8 x, u8 y, u8 width, u8 height, const u8 *src, u8 srcX,
                                              u8 srcY, u8 srcWidth, u8 srcHeight, u8 large);
static void GFL_BGSystemLoadScriptArea_EXTENDED(BGSystemBG *bg, u8 x, u8 y, u8 width, u8 height, const u16 *src,
                                                u8 srcX, u8 srcY, u8 srcWidth, u8 srcHeight, u8 large);
static void GFL_BGSystemFillScriptArea_TEXT(BGSystemBG *bg, u16 tile, u8 x, u8 y, u8 width, u8 height, u8 palette);
static void GFL_BGSystemFillScriptArea_AFFINE(BGSystemBG *bg, u8 tile, u8 x, u8 y, u8 width, u8 height);
static void GFL_BGSystemFillScriptArea_EXTENDED(BGSystemBG *bg, u16 tile, u8 x, u8 y, u8 width, u8 height, u8 palette);
static void GFL_BGSystemAllocScreen(u8 bg, u32 offset, u32 size);
static void GFL_BGSystemFreeScreenMemory(u8 bg, u32 offset, u32 size);
static void GFL_BGSystemFlipTile(u8 flip, u8 *tile, u32 heapId);
static void GFL_BGSystemAdjustBGRotateCoord(BGSystemBG *bg, u32 op, u16 value);
static void GFL_BGSystemAdjustBGScaleCoord(BGSystemBG *bg, u32 op, fx32 value);
static void GFL_BGSystemAdjustBGOriginCoord(BGSystemBG *bg, u32 op, int value);
static void GFL_BGSystemFlushTransform(void);
static void GFL_BGSystemLoadQueuedScreens(void);

static BGSystem *sBGSystem;

void GFL_BGSystemCreate(HeapID heapId) {
    int i;

    sBGSystem = GFL_HeapAllocate(heapId, sizeof(BGSystem), FALSE, "bg_sys.c", 134);
    MI_CpuFill8(sBGSystem, 0, sizeof(BGSystem));
    sBGSystem->heapId = heapId;
    sBGSystem->transformRequests = 0;
    sBGSystem->screenRequests = 0;
    sBGSystem->charAreas[BGSYS_ENGINE_MAIN] = GFL_AreaManagerCreate(0x1000, heapId);
    sBGSystem->charAreas[BGSYS_ENGINE_SUB] = GFL_AreaManagerCreate(0x1000, heapId);
    for (i = 0; i < BGSYS_BG_COUNT; i++) {
        sBGSystem->charBase[i] = 0;
        sBGSystem->screenBase[i] = 0;
        sBGSystem->charSize[i] = 0;
    }
}

void GFL_BGSystemFree(void) {
    u8 i;

    for (i = 0; i < BGSYS_BG_COUNT; i++) {
        GFL_BGSystemReleaseBG(i);
    }
    GFL_AreaManagerFree(sBGSystem->charAreas[BGSYS_ENGINE_MAIN]);
    GFL_AreaManagerFree(sBGSystem->charAreas[BGSYS_ENGINE_SUB]);
    GFL_HeapFree(sBGSystem);
    sBGSystem = NULL;
}

u32 GFL_BGSystemAllocChar(u32 bg, u32 size, u32 fromEnd) {
    int tileSize;
    u32 start;
    u32 count;
    u32 partial;
    u32 tiles;
    AreaManager *area;
    u32 pos;

    tileSize = GFL_BGSystemGetBGBytesPerTile(bg);
    start = sBGSystem->charBase[bg] / tileSize;
    count = sBGSystem->charSize[bg] / tileSize;
    partial = (size % tileSize) != 0 ? 1 : 0;
    tiles = size / tileSize;
    area = bg < BGSYS_BG_SUB ? sBGSystem->charAreas[BGSYS_ENGINE_MAIN] : sBGSystem->charAreas[BGSYS_ENGINE_SUB];
    if (fromEnd == FALSE) {
        pos = GFL_AreaManagerAllocHead(area, start, count, tiles + partial);
    } else {
        pos = GFL_AreaManagerAllocTail(area, start + count - 1, count, tiles + partial);
    }
    if (pos != AREA_MANAGER_FAIL) {
        return (pos * tileSize - sBGSystem->charBase[bg]) / tileSize;
    }
    return AREA_MANAGER_FAIL;
}

BOOL GFL_BGSystemAllocCharAt(u32 bg, u32 pos, u32 size) {
    u32 tileSize = GFL_BGSystemGetBGBytesPerTile(bg);
    u32 start = sBGSystem->charBase[bg] / tileSize;
    AreaManager *area =
        bg < BGSYS_BG_SUB ? sBGSystem->charAreas[BGSYS_ENGINE_MAIN] : sBGSystem->charAreas[BGSYS_ENGINE_SUB];

    return GFL_AreaManagerSetBits(area, start + pos, size);
}

void GFL_BGSystemFreeCharMemory(u32 bg, u32 pos, u32 size) {
    u32 tileSize = GFL_BGSystemGetBGBytesPerTile(bg);

    pos = (sBGSystem->charBase[bg] + pos * tileSize) / tileSize;
    switch (bg) {
    case 0:
    case 1:
    case 2:
    case 3:
        GFL_AreaManagerDeAlloc(sBGSystem->charAreas[BGSYS_ENGINE_MAIN], pos, size / tileSize + (size % tileSize != 0));
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        GFL_AreaManagerDeAlloc(sBGSystem->charAreas[BGSYS_ENGINE_SUB], pos, size / tileSize + (size % tileSize != 0));
        break;
    }
}

void GFL_BGSystemSetLCDConfig(const BGSystemLCDConfig *config) {
    GX_SetGraphicsMode(config->displayMode, config->bgModeMain, config->bg0Is3D);
    GXS_SetGraphicsMode(config->bgModeSub);
    GX_SetBGScrOffset(GX_BGSCROFFSET_0x00000);
    GX_SetBGCharOffset(GX_BGCHAROFFSET_0x00000);
    GFL_BGSystemDisableBGsA();
    GFL_BGSystemDisableBGsB();
}

void GFL_BGSystemSetLCDConfigForEngine(const BGSystemLCDConfig *config, u32 engine) {
    if (engine == BGSYS_ENGINE_MAIN) {
        GX_SetGraphicsMode(config->displayMode, config->bgModeMain, config->bg0Is3D);
        GFL_BGSystemDisableAllA();
    } else {
        GXS_SetGraphicsMode(config->bgModeSub);
        GFL_BGSystemDisableAllB();
    }
}

void GFL_BGSystemCreateBG(u8 bg, const BGSetup *setup, u8 mode) {
    u8 screenSize = GFL_BGSystemCalculationScreenSizeMode(setup->resolution, mode);

    switch (bg) {
    case 0:
        G2_SetBG0Control(screenSize, setup->colorMode, setup->screenBase, setup->charBase, setup->extPaletteSlot);
        G2_SetBG0Priority(setup->priority);
        G2_BG0Mosaic(setup->mosaic);
        break;
    case 1:
        G2_SetBG1Control(screenSize, setup->colorMode, setup->screenBase, setup->charBase, setup->extPaletteSlot);
        G2_SetBG1Priority(setup->priority);
        G2_BG1Mosaic(setup->mosaic);
        break;
    case 2:
        switch (mode) {
        default:
        case BGMODE_TEXT:
            G2_SetBG2ControlText(screenSize, setup->colorMode, setup->screenBase, setup->charBase);
            break;
        case BGMODE_AFFINE:
            G2_SetBG2ControlAffine(screenSize, setup->areaOverflow, setup->screenBase, setup->charBase);
            break;
        case BGMODE_EXTENDED:
            G2_SetBG2Control256x16Pltt(screenSize, setup->areaOverflow, setup->screenBase, setup->charBase);
            break;
        }
        G2_SetBG2Priority(setup->priority);
        G2_BG2Mosaic(setup->mosaic);
        break;
    case 3:
        switch (mode) {
        default:
        case BGMODE_TEXT:
            G2_SetBG3ControlText(screenSize, setup->colorMode, setup->screenBase, setup->charBase);
            break;
        case BGMODE_AFFINE:
            G2_SetBG3ControlAffine(screenSize, setup->areaOverflow, setup->screenBase, setup->charBase);
            break;
        case BGMODE_EXTENDED:
            G2_SetBG3Control256x16Pltt(screenSize, setup->areaOverflow, setup->screenBase, setup->charBase);
            break;
        }
        G2_SetBG3Priority(setup->priority);
        G2_BG3Mosaic(setup->mosaic);
        break;
    case 4:
        G2S_SetBG0Control(screenSize, setup->colorMode, setup->screenBase, setup->charBase, setup->extPaletteSlot);
        G2S_SetBG0Priority(setup->priority);
        G2S_BG0Mosaic(setup->mosaic);
        break;
    case 5:
        G2S_SetBG1Control(screenSize, setup->colorMode, setup->screenBase, setup->charBase, setup->extPaletteSlot);
        G2S_SetBG1Priority(setup->priority);
        G2S_BG1Mosaic(setup->mosaic);
        break;
    case 6:
        switch (mode) {
        default:
        case BGMODE_TEXT:
            G2S_SetBG2ControlText(screenSize, setup->colorMode, setup->screenBase, setup->charBase);
            break;
        case BGMODE_AFFINE:
            G2S_SetBG2ControlAffine(screenSize, setup->areaOverflow, setup->screenBase, setup->charBase);
            break;
        case BGMODE_EXTENDED:
            G2S_SetBG2Control256x16Pltt(screenSize, setup->areaOverflow, setup->screenBase, setup->charBase);
            break;
        }
        G2S_SetBG2Priority(setup->priority);
        G2S_BG2Mosaic(setup->mosaic);
        break;
    case 7:
        switch (mode) {
        default:
        case BGMODE_TEXT:
            G2S_SetBG3ControlText(screenSize, setup->colorMode, setup->screenBase, setup->charBase);
            break;
        case BGMODE_AFFINE:
            G2S_SetBG3ControlAffine(screenSize, setup->areaOverflow, setup->screenBase, setup->charBase);
            break;
        case BGMODE_EXTENDED:
            G2S_SetBG3Control256x16Pltt(screenSize, setup->areaOverflow, setup->screenBase, setup->charBase);
            break;
        }
        G2S_SetBG3Priority(setup->priority);
        G2S_BG3Mosaic(setup->mosaic);
        break;
    }

    sBGSystem->bgs[bg].rotation = 0;
    sBGSystem->bgs[bg].scaleX = FX32_ONE;
    sBGSystem->bgs[bg].scaleY = FX32_ONE;
    sBGSystem->bgs[bg].centerX = 0;
    sBGSystem->bgs[bg].centerY = 0;

    if (setup->screenSize != 0) {
        sBGSystem->bgs[bg].screen = GFL_HeapAllocate(sBGSystem->heapId, setup->screenSize, FALSE, "bg_sys.c", 561);
        MIi_CpuClear16(0, sBGSystem->bgs[bg].screen, setup->screenSize);
        sBGSystem->bgs[bg].screenSize = setup->screenSize;
        sBGSystem->bgs[bg].screenOffset = setup->screenOffset;
    } else {
        sBGSystem->bgs[bg].screen = NULL;
        sBGSystem->bgs[bg].screenSize = 0;
        sBGSystem->bgs[bg].screenOffset = 0;
    }

    sBGSystem->bgs[bg].resolution = setup->resolution;
    sBGSystem->bgs[bg].mode = mode;
    sBGSystem->bgs[bg].colorMode = setup->colorMode;
    if (mode == BGMODE_TEXT && setup->colorMode == GX_BG_COLORMODE_16) {
        sBGSystem->bgs[bg].tileSize = BGSYS_TILE_SIZE_16;
    } else {
        sBGSystem->bgs[bg].tileSize = BGSYS_TILE_SIZE_256;
    }

    GFL_BGSystemMoveBG(bg, BG_MOVE_SET_X, setup->x);
    GFL_BGSystemMoveBG(bg, BG_MOVE_SET_Y, setup->y);
    GFL_BGSystemSetBGTransformIdentity(bg);

    sBGSystem->charBase[bg] = setup->charBase * 0x4000;
    sBGSystem->screenBase[bg] = setup->screenBase * 0x800;
    sBGSystem->charSize[bg] = setup->charSize;
    GFL_BGSystemAllocScreen(bg, 0, setup->screenSize);
}

void GFL_BGSystemReleaseBG(u8 bg) {
    if (sBGSystem->bgs[bg].screen != NULL) {
        GFL_BGSystemFreeScreenMemory(bg, 0, sBGSystem->bgs[bg].screenSize);
        GFL_HeapFree(sBGSystem->bgs[bg].screen);
        sBGSystem->bgs[bg].screen = NULL;
    }
}

void GFL_BGSystemSet3DBGPriority(u16 priority) {
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    G2_SetBG0Priority(priority);
}

void GFL_BGSystemSetBGPriority(u8 bg, u8 priority) {
    switch (bg) {
    case 0:
        G2_SetBG0Priority(priority);
        break;
    case 1:
        G2_SetBG1Priority(priority);
        break;
    case 2:
        G2_SetBG2Priority(priority);
        break;
    case 3:
        G2_SetBG3Priority(priority);
        break;
    case 4:
        G2S_SetBG0Priority(priority);
        break;
    case 5:
        G2S_SetBG1Priority(priority);
        break;
    case 6:
        G2S_SetBG2Priority(priority);
        break;
    case 7:
        G2S_SetBG3Priority(priority);
        break;
    }
}

void GFL_BGSystemSetBGEnabled(u8 bg, u8 enabled) {
    switch (bg) {
    case 0:
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, enabled);
        break;
    case 1:
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG1, enabled);
        break;
    case 2:
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG2, enabled);
        break;
    case 3:
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, enabled);
        break;
    case 4:
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0, enabled);
        break;
    case 5:
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG1, enabled);
        break;
    case 6:
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG2, enabled);
        break;
    case 7:
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG3, enabled);
        break;
    }
}

void GFL_BGSystemMoveBG(u8 bg, u8 op, int value) {
    int x;
    int y;

    GFL_BGSystemAdjustBGMoveCoord(&sBGSystem->bgs[bg], op, value);
    x = sBGSystem->bgs[bg].x;
    y = sBGSystem->bgs[bg].y;

    switch (bg) {
    case 0:
        G2_SetBG0Offset(x, y);
        break;
    case 1:
        G2_SetBG1Offset(x, y);
        GFL_NetSetBG1Offset(x, y);
        break;
    case 2:
        if (sBGSystem->bgs[2].mode == BGMODE_TEXT) {
            G2_SetBG2Offset(x, y);
        } else {
            GFL_BGSystemSetBGTransformIdentity(2);
        }
        break;
    case 3:
        if (sBGSystem->bgs[3].mode == BGMODE_TEXT) {
            G2_SetBG3Offset(x, y);
        } else {
            GFL_BGSystemSetBGTransformIdentity(3);
        }
        break;
    case 4:
        G2S_SetBG0Offset(x, y);
        break;
    case 5:
        G2S_SetBG1Offset(x, y);
        break;
    case 6:
        if (sBGSystem->bgs[6].mode == BGMODE_TEXT) {
            G2S_SetBG2Offset(x, y);
        } else {
            GFL_BGSystemSetBGTransformIdentity(6);
        }
        break;
    case 7:
        if (sBGSystem->bgs[7].mode == BGMODE_TEXT) {
            G2S_SetBG3Offset(x, y);
        } else {
            GFL_BGSystemSetBGTransformIdentity(7);
        }
        break;
    }
}

int GFL_BGSystemGetBGOffsetX(u32 bg) {
    return sBGSystem->bgs[bg].x;
}

int GFL_BGSystemGetBGOffsetY(u32 bg) {
    return sBGSystem->bgs[bg].y;
}

void GFL_BGSystemSetBGTransformEx(u8 bg, u32 op, int value, const MtxFx22 *mtx, int centerX, int centerY) {
    GFL_BGSystemAdjustBGMoveCoord(&sBGSystem->bgs[bg], op, value);
    GFL_BGSystemSetBGTransform(bg, mtx, centerX, centerY);
}

void GFL_BGSystemSetBGTransform(u8 bg, const MtxFx22 *mtx, int centerX, int centerY) {
    switch (bg) {
    case 2:
        G2_SetBG2Affine(mtx, centerX, centerY, sBGSystem->bgs[bg].x, sBGSystem->bgs[bg].y);
        break;
    case 3:
        G2_SetBG3Affine(mtx, centerX, centerY, sBGSystem->bgs[bg].x, sBGSystem->bgs[bg].y);
        break;
    case 6:
        G2S_SetBG2Affine(mtx, centerX, centerY, sBGSystem->bgs[bg].x, sBGSystem->bgs[bg].y);
        break;
    case 7:
        G2S_SetBG3Affine(mtx, centerX, centerY, sBGSystem->bgs[bg].x, sBGSystem->bgs[bg].y);
        break;
    }
}

static void GFL_BGSystemTransferUncomp(const void *src, void *dest, u32 size) {
    if (size == 0) {
        MI_UncompressLZ8(src, dest);
        return;
    }
    if ((u32)src % 4 == 0 && (u32)dest % 4 == 0 && (u16)size % 4 == 0) {
        MIi_CpuCopy32(src, dest, size);
        return;
    }
    MIi_CpuCopy16(src, dest, size);
}

void GFL_BGSystemLoadScript(u8 bg) {
    GFL_BGSystemLoadScriptCore(bg, sBGSystem->bgs[bg].screen, sBGSystem->bgs[bg].screenSize,
                               sBGSystem->bgs[bg].screenOffset);
}

void GFL_BGSystemLoadScriptCore(u8 bg, const void *src, u32 size, u32 offset) {
    if (size == 0) {
        if (sBGSystem->bgs[bg].screen != NULL) {
            void *screen = sBGSystem->bgs[bg].screen;

            GFL_BGSystemTransferUncomp(src, screen, size);
            GFL_BGSystemUploadScript(bg, screen, sBGSystem->bgs[bg].screenOffset * 2, sBGSystem->bgs[bg].screenSize);
            return;
        } else {
            u32 uncompSize = MI_GetUncompressedSize(src);
            void *buf = GFL_HeapAllocate(HEAPID_TAIL(sBGSystem->heapId), uncompSize, FALSE, "bg_sys.c", 1252);

            GFL_BGSystemTransferUncomp(src, buf, size);
            GFL_BGSystemUploadScript(bg, buf, offset * 2, uncompSize);
            GFL_HeapFree(buf);
            return;
        }
    }
    GFL_BGSystemUploadScript(bg, src, offset * 2, size);
}

void GFL_BGSystemBufferScriptDefault(u8 bg, const void *src, u32 size) {
    GFL_BGSystemBufferScript(bg, src, size, 0);
}

void GFL_BGSystemBufferScript(u8 bg, const void *src, u32 size, u32 offset) {
    GFL_BGSystemTransferUncomp(src, (u16 *)sBGSystem->bgs[bg].screen + offset, size);
}

void GFL_BGSystemLoadChar(u8 bg, const void *src, u32 size, u32 offset) {
    if (sBGSystem->bgs[bg].colorMode == GX_BG_COLORMODE_16) {
        GFL_BGSystemLoadCharCore(bg, src, size, offset * BGSYS_TILE_SIZE_16);
    } else {
        GFL_BGSystemLoadCharCore(bg, src, size, offset * BGSYS_TILE_SIZE_256);
    }
}

u32 GFL_BGSystemLoadCharDynamic(u32 bg, const void *src, u32 size) {
    u32 pos = GFL_BGSystemAllocChar(bg, size, FALSE);

    GFL_BGSystemLoadCharCore(bg, src, size, pos * BGSYS_TILE_SIZE_16);
    return pos;
}

void GFL_BGSystemClearCharCore(u8 bg, u32 size, u32 offset, HeapID heapId) {
    void *buf = GFL_HeapAllocate(HEAPID_TAIL(heapId), size, FALSE, "bg_sys.c", 1362);

    MI_CpuFill8(buf, 0, size);
    GFL_BGSystemUploadChar(bg, buf, offset, size);
    GFL_HeapFree(buf);
}

void GFL_BGSystemFillChar(u32 bg, u32 fillIndex, u32 tileCount, u32 offset) {
    void *buf;
    u32 size;

    switch (bg) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (sBGSystem->bgs[bg].tileSize == BGSYS_TILE_SIZE_16) {
            GFL_AreaManagerSetBits(sBGSystem->charAreas[BGSYS_ENGINE_MAIN],
                                   (sBGSystem->charBase[bg] + offset * sBGSystem->bgs[bg].tileSize) / 0x20, tileCount);
        } else {
            GFL_AreaManagerSetBits(sBGSystem->charAreas[BGSYS_ENGINE_MAIN],
                                   (sBGSystem->charBase[bg] + offset * sBGSystem->bgs[bg].tileSize) / 0x20,
                                   tileCount * 2);
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        if (sBGSystem->bgs[bg].tileSize == BGSYS_TILE_SIZE_16) {
            GFL_AreaManagerSetBits(sBGSystem->charAreas[BGSYS_ENGINE_SUB],
                                   (sBGSystem->charBase[bg] + offset * sBGSystem->bgs[bg].tileSize) / 0x20, tileCount);
        } else {
            GFL_AreaManagerSetBits(sBGSystem->charAreas[BGSYS_ENGINE_SUB],
                                   (sBGSystem->charBase[bg] + offset * sBGSystem->bgs[bg].tileSize) / 0x20,
                                   tileCount * 2);
        }
        break;
    }

    size = sBGSystem->bgs[bg].tileSize * tileCount;
    buf = GFL_HeapAllocate(HEAPID_TAIL(sBGSystem->heapId), size, FALSE, "bg_sys.c", 1421);
    if (sBGSystem->bgs[bg].tileSize == BGSYS_TILE_SIZE_16) {
        fillIndex = (fillIndex << 12) | (fillIndex << 8) | (fillIndex << 4) | fillIndex;
        fillIndex |= fillIndex << 16;
    } else {
        fillIndex = (fillIndex << 24) | (fillIndex << 16) | (fillIndex << 8) | fillIndex;
    }
    MIi_CpuClearFast(fillIndex, buf, size);
    GFL_BGSystemUploadChar(bg, buf, offset * sBGSystem->bgs[bg].tileSize, size);
    GFL_HeapFree(buf);
}

void GFL_BGSystemFreeFilledChar(u32 bg, u32 tileCount, u32 offset) {
    switch (bg) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (sBGSystem->bgs[bg].tileSize == BGSYS_TILE_SIZE_16) {
            GFL_AreaManagerDeAlloc(sBGSystem->charAreas[BGSYS_ENGINE_MAIN],
                                   (sBGSystem->charBase[bg] + sBGSystem->bgs[bg].tileSize * offset) / 0x20, tileCount);
        } else {
            GFL_AreaManagerDeAlloc(sBGSystem->charAreas[BGSYS_ENGINE_MAIN],
                                   (sBGSystem->charBase[bg] + sBGSystem->bgs[bg].tileSize * offset) / 0x20,
                                   tileCount * 2);
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        if (sBGSystem->bgs[bg].tileSize == BGSYS_TILE_SIZE_16) {
            GFL_AreaManagerDeAlloc(sBGSystem->charAreas[BGSYS_ENGINE_SUB],
                                   (sBGSystem->charBase[bg] + sBGSystem->bgs[bg].tileSize * offset) / 0x20, tileCount);
        } else {
            GFL_AreaManagerDeAlloc(sBGSystem->charAreas[BGSYS_ENGINE_SUB],
                                   (sBGSystem->charBase[bg] + sBGSystem->bgs[bg].tileSize * offset) / 0x20,
                                   tileCount * 2);
        }
        break;
    }
}

void GFL_BGSystemUploadStdPalette(u8 bg, const void *src, u16 size, u16 offset) {
    DC_FlushRange(src, size);
    if (bg < BGSYS_BG_SUB) {
        GX_LoadBGPltt(src, offset, size);
    } else {
        GXS_LoadBGPltt(src, offset, size);
    }
}

void GFL_BGSystemResetStdPalette(u8 bg, GXRgb color) {
    GFL_BGSystemUploadStdPalette(bg, &color, sizeof(GXRgb), 0);
}

static u16 GFL_BGSystemConvCoordsToTileIndex(u8 x, u8 y, u8 resolution) {
    u16 index;

    switch (resolution) {
    case BGRES_128x128:
        index = y * 16 + x;
        break;
    case BGRES_256x256:
    case BGRES_256x512:
        index = y * 32 + x;
        break;
    case BGRES_512x256:
        index = ((x >> 5) * 32 + y) * 32 + (x & 0x1f);
        break;
    case BGRES_512x512:
        index = (x >> 5) + (y >> 5) * 2;
        index *= 1024;
        index += (y & 0x1f) * 32 + (x & 0x1f);
        break;
    case BGRES_1024x1024:
        index = 0;
    }
    return index;
}

static u16 GFL_BGSystemConvCoordsToTileIndexEx(u8 x, u8 y, u8 width, u8 height) {
    u8 block = 0;
    u16 index = 0;
    s16 widthPast32 = width - 32;
    s16 heightPast32 = height - 32;

    if (x / 32) {
        block += 1;
    }
    if (y / 32) {
        block += 2;
    }

    switch (block) {
    case 0:
        if (widthPast32 >= 0) {
            index += y * 32 + x;
        } else {
            index += y * width + x;
        }
        break;
    case 1:
        if (heightPast32 >= 0) {
            index += 1024;
        } else {
            index += 32 * height;
        }
        index += y * widthPast32 + (x & 0x1f);
        break;
    case 2:
        index += width * 32;
        if (widthPast32 >= 0) {
            index += (y & 0x1f) * 32 + x;
        } else {
            index += (y & 0x1f) * width + x;
        }
        break;
    case 3:
        index += width * 32 + heightPast32 * 32;
        index += (y & 0x1f) * widthPast32 + (x & 0x1f);
        break;
    }
    return index;
}

void GFL_BGSystemLoadScriptAreaAll(u8 bg, const void *src, u8 x, u8 y, u8 width, u8 height) {
    GFL_BGSystemLoadScriptArea(bg, x, y, width, height, src, 0, 0, width, height);
}

void GFL_BGSystemLoadScriptArea(u8 bg, u8 x, u8 y, u8 width, u8 height, const void *src, u8 srcX, u8 srcY, u8 srcWidth,
                                u8 srcHeight) {
    if (sBGSystem->bgs[bg].mode == BGMODE_TEXT) {
        GFL_BGSystemLoadScriptArea_TEXT(&sBGSystem->bgs[bg], x, y, width, height, src, srcX, srcY, srcWidth, srcHeight,
                                        FALSE);
    } else if (sBGSystem->bgs[bg].mode == BGMODE_AFFINE) {
        GFL_BGSystemLoadScriptArea_AFFINE(&sBGSystem->bgs[bg], x, y, width, height, src, srcX, srcY, srcWidth,
                                          srcHeight, FALSE);
    } else {
        GFL_BGSystemLoadScriptArea_EXTENDED(&sBGSystem->bgs[bg], x, y, width, height, src, srcX, srcY, srcWidth,
                                            srcHeight, FALSE);
    }
}

void GFL_BGSystemLoadScriptAreaLarge(u8 bg, u8 x, u8 y, u8 width, u8 height, const void *src, u8 srcX, u8 srcY,
                                     u8 srcWidth, u8 srcHeight) {
    if (sBGSystem->bgs[bg].mode == BGMODE_TEXT) {
        GFL_BGSystemLoadScriptArea_TEXT(&sBGSystem->bgs[bg], x, y, width, height, src, srcX, srcY, srcWidth, srcHeight,
                                        TRUE);
    } else if (sBGSystem->bgs[bg].mode == BGMODE_AFFINE) {
        GFL_BGSystemLoadScriptArea_AFFINE(&sBGSystem->bgs[bg], x, y, width, height, src, srcX, srcY, srcWidth,
                                          srcHeight, TRUE);
    } else {
        GFL_BGSystemLoadScriptArea_EXTENDED(&sBGSystem->bgs[bg], x, y, width, height, src, srcX, srcY, srcWidth,
                                            srcHeight, TRUE);
    }
}

void GFL_BGSystemFillScriptArea(u8 bg, u16 tile, u8 x, u8 y, u8 width, u8 height, u8 palette) {
    if (sBGSystem->bgs[bg].mode == BGMODE_TEXT) {
        GFL_BGSystemFillScriptArea_TEXT(&sBGSystem->bgs[bg], tile, x, y, width, height, palette);
    } else if (sBGSystem->bgs[bg].mode == BGMODE_AFFINE) {
        GFL_BGSystemFillScriptArea_AFFINE(&sBGSystem->bgs[bg], tile, x, y, width, height);
    } else {
        GFL_BGSystemFillScriptArea_EXTENDED(&sBGSystem->bgs[bg], tile, x, y, width, height, palette);
    }
}

void GFL_BGSystemSetScriptPaletteNumber(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette) {
    u16 *screen = sBGSystem->bgs[bg].screen;
    u8 tilesX;
    u8 tilesY;
    u8 i;
    u8 j;
    u16 index;

    if (screen == NULL) {
        return;
    }
    GFL_BGSystemGetTileDimensions(sBGSystem->bgs[bg].resolution, &tilesX, &tilesY);
    for (i = y; i < y + height; i++) {
        if (i >= tilesY) {
            break;
        }
        for (j = x; j < x + width; j++) {
            if (j >= tilesX) {
                break;
            }
            index = GFL_BGSystemConvCoordsToTileIndex(j, i, sBGSystem->bgs[bg].resolution);
            screen[index] = (screen[index] & 0xfff) | (palette << 12);
        }
    }
}

void GFL_BGSystemClearBG(u8 bg) {
    GFL_BGSystemClearChar(bg);
    GFL_BGSystemClearScript(bg);
}

void GFL_BGSystemClearChar(u8 bg) {
    GFL_BGSystemClearCharCore(bg, sBGSystem->charSize[bg], 0, sBGSystem->heapId);
}

void GFL_BGSystemClearScript(u8 bg) {
    if (sBGSystem->bgs[bg].screen != NULL) {
        MIi_CpuClear16(0, sBGSystem->bgs[bg].screen, sBGSystem->bgs[bg].screenSize);
        GFL_BGSystemLoadScript(bg);
    }
}

void GFL_BGSystemFillScript(u8 bg, u16 map) {
    if (sBGSystem->bgs[bg].screen != NULL) {
        MIi_CpuClear16(map, sBGSystem->bgs[bg].screen, sBGSystem->bgs[bg].screenSize);
        GFL_BGSystemLoadScript(bg);
    }
}

void GFL_BGSystemFillScriptAsync(u8 bg, u16 map) {
    if (sBGSystem->bgs[bg].screen != NULL) {
        MIi_CpuClear16(map, sBGSystem->bgs[bg].screen, sBGSystem->bgs[bg].screenSize);
        GFL_BGSystemQueueScriptLoad(bg);
    }
}

void *GFL_BGSystemGetBGCharAddress(u8 bg) {
    switch (bg) {
    case 0:
        return G2_GetBG0CharPtr();
    case 1:
        return G2_GetBG1CharPtr();
    case 2:
        return G2_GetBG2CharPtr();
    case 3:
        return G2_GetBG3CharPtr();
    case 4:
        return G2S_GetBG0CharPtr();
    case 5:
        return G2S_GetBG1CharPtr();
    case 6:
        return G2S_GetBG2CharPtr();
    case 7:
        return G2S_GetBG3CharPtr();
    }
    return NULL;
}

void *GFL_BGSystemIsScriptHeapExists(u8 bg) {
    return sBGSystem->bgs[bg].screen;
}

int GFL_BGSystemGetBGOffsetX2(u8 bg) {
    return sBGSystem->bgs[bg].x;
}

int GFL_BGSystemGetBGOffsetY2(u8 bg) {
    return sBGSystem->bgs[bg].y;
}

u8 GFL_BGSystemGetBGMode(u8 bg) {
    return sBGSystem->bgs[bg].mode;
}

u8 GFL_BGSystemGetBGColorPaletteMode(u8 bg) {
    return sBGSystem->bgs[bg].colorMode;
}

u8 GFL_BGSystemGetBGBytesPerTile(u8 bg) {
    return sBGSystem->bgs[bg].tileSize;
}

u8 GFL_BGSystemGetBGPriority(u8 bg) {
    switch (bg) {
    case 0: {
        GXBg01Control control = G2_GetBG0Control();
        return control.priority;
    }
    case 1: {
        GXBg01Control control = G2_GetBG1Control();
        return control.priority;
    }
    case 2:
        switch (sBGSystem->bgs[bg].mode) {
        default:
        case BGMODE_TEXT: {
            GXBg23ControlText control = G2_GetBG2ControlText();
            return control.priority;
        }
        case BGMODE_AFFINE: {
            GXBg23ControlAffine control = G2_GetBG2ControlAffine();
            return control.priority;
        }
        case BGMODE_EXTENDED: {
            GXBg23Control256x16Pltt control = G2_GetBG2Control256x16Pltt();
            return control.priority;
        }
        }
    case 3:
        switch (sBGSystem->bgs[bg].mode) {
        default:
        case BGMODE_TEXT: {
            GXBg23ControlText control = G2_GetBG3ControlText();
            return control.priority;
        }
        case BGMODE_AFFINE: {
            GXBg23ControlAffine control = G2_GetBG3ControlAffine();
            return control.priority;
        }
        case BGMODE_EXTENDED: {
            GXBg23Control256x16Pltt control = G2_GetBG3Control256x16Pltt();
            return control.priority;
        }
        }
    case 4: {
        GXBg01Control control = G2S_GetBG0Control();
        return control.priority;
    }
    case 5: {
        GXBg01Control control = G2S_GetBG1Control();
        return control.priority;
    }
    case 6:
        switch (sBGSystem->bgs[bg].mode) {
        default:
        case BGMODE_TEXT: {
            GXBg23ControlText control = G2S_GetBG2ControlText();
            return control.priority;
        }
        case BGMODE_AFFINE: {
            GXBg23ControlAffine control = G2S_GetBG2ControlAffine();
            return control.priority;
        }
        case BGMODE_EXTENDED: {
            GXBg23Control256x16Pltt control = G2S_GetBG2Control256x16Pltt();
            return control.priority;
        }
        }
    case 7:
        switch (sBGSystem->bgs[bg].mode) {
        default:
        case BGMODE_TEXT: {
            GXBg23ControlText control = G2S_GetBG3ControlText();
            return control.priority;
        }
        case BGMODE_AFFINE: {
            GXBg23ControlAffine control = G2S_GetBG3ControlAffine();
            return control.priority;
        }
        case BGMODE_EXTENDED: {
            GXBg23Control256x16Pltt control = G2S_GetBG3Control256x16Pltt();
            return control.priority;
        }
        }
    }
    return 0;
}

void GFL_BGSystemUpdate(void) {
    if (sBGSystem != NULL) {
        GFL_BGSystemFlushTransform();
        GFL_BGSystemLoadQueuedScreens();
        sBGSystem->transformRequests = 0;
        sBGSystem->screenRequests = 0;
    }
}

static void GFL_BGSystemLoadQueuedScreens(void) {
    if ((sBGSystem->screenRequests & (1 << 0)) != 0) {
        GFL_BGSystemUploadScript(0, sBGSystem->bgs[0].screen, sBGSystem->bgs[0].screenOffset * 2,
                                 sBGSystem->bgs[0].screenSize);
    }
    if ((sBGSystem->screenRequests & (1 << 1)) != 0) {
        GFL_BGSystemUploadScript(1, sBGSystem->bgs[1].screen, sBGSystem->bgs[1].screenOffset * 2,
                                 sBGSystem->bgs[1].screenSize);
    }
    if ((sBGSystem->screenRequests & (1 << 2)) != 0) {
        GFL_BGSystemUploadScript(2, sBGSystem->bgs[2].screen, sBGSystem->bgs[2].screenOffset * 2,
                                 sBGSystem->bgs[2].screenSize);
    }
    if ((sBGSystem->screenRequests & (1 << 3)) != 0) {
        GFL_BGSystemUploadScript(3, sBGSystem->bgs[3].screen, sBGSystem->bgs[3].screenOffset * 2,
                                 sBGSystem->bgs[3].screenSize);
    }
    if ((sBGSystem->screenRequests & (1 << 4)) != 0) {
        GFL_BGSystemUploadScript(4, sBGSystem->bgs[4].screen, sBGSystem->bgs[4].screenOffset * 2,
                                 sBGSystem->bgs[4].screenSize);
    }
    if ((sBGSystem->screenRequests & (1 << 5)) != 0) {
        GFL_BGSystemUploadScript(5, sBGSystem->bgs[5].screen, sBGSystem->bgs[5].screenOffset * 2,
                                 sBGSystem->bgs[5].screenSize);
    }
    if ((sBGSystem->screenRequests & (1 << 6)) != 0) {
        GFL_BGSystemUploadScript(6, sBGSystem->bgs[6].screen, sBGSystem->bgs[6].screenOffset * 2,
                                 sBGSystem->bgs[6].screenSize);
    }
    if ((sBGSystem->screenRequests & (1 << 7)) != 0) {
        GFL_BGSystemUploadScript(7, sBGSystem->bgs[7].screen, sBGSystem->bgs[7].screenOffset * 2,
                                 sBGSystem->bgs[7].screenSize);
    }
}

void GFL_BGSystemQueueScriptLoad(u8 bg) {
    sBGSystem->screenRequests |= 1 << bg;
}

static void GFL_BGSystemFlushTransform(void) {
    if ((sBGSystem->transformRequests & (1 << 0)) != 0) {
        G2_SetBG0Offset(sBGSystem->bgs[0].x, sBGSystem->bgs[0].y);
    }
    if ((sBGSystem->transformRequests & (1 << 1)) != 0) {
        G2_SetBG1Offset(sBGSystem->bgs[1].x, sBGSystem->bgs[1].y);
        GFL_NetSetBG1Offset(sBGSystem->bgs[1].x, sBGSystem->bgs[1].y);
    }
    if ((sBGSystem->transformRequests & (1 << 2)) != 0) {
        if (sBGSystem->bgs[2].mode == BGMODE_TEXT) {
            G2_SetBG2Offset(sBGSystem->bgs[2].x, sBGSystem->bgs[2].y);
        } else {
            MtxFx22 mtx;
            MAT2_SetScaleRot(&mtx, sBGSystem->bgs[2].rotation, sBGSystem->bgs[2].scaleX, sBGSystem->bgs[2].scaleY,
                             MAT2_ROT_DEG);
            G2_SetBG2Affine(&mtx, sBGSystem->bgs[2].centerX, sBGSystem->bgs[2].centerY, sBGSystem->bgs[2].x,
                            sBGSystem->bgs[2].y);
        }
    }
    if ((sBGSystem->transformRequests & (1 << 3)) != 0) {
        if (sBGSystem->bgs[3].mode == BGMODE_TEXT) {
            G2_SetBG3Offset(sBGSystem->bgs[3].x, sBGSystem->bgs[3].y);
        } else {
            MtxFx22 mtx;
            MAT2_SetScaleRot(&mtx, sBGSystem->bgs[3].rotation, sBGSystem->bgs[3].scaleX, sBGSystem->bgs[3].scaleY,
                             MAT2_ROT_DEG);
            G2_SetBG3Affine(&mtx, sBGSystem->bgs[3].centerX, sBGSystem->bgs[3].centerY, sBGSystem->bgs[3].x,
                            sBGSystem->bgs[3].y);
        }
    }
    if ((sBGSystem->transformRequests & (1 << 4)) != 0) {
        G2S_SetBG0Offset(sBGSystem->bgs[4].x, sBGSystem->bgs[4].y);
    }
    if ((sBGSystem->transformRequests & (1 << 5)) != 0) {
        G2S_SetBG1Offset(sBGSystem->bgs[5].x, sBGSystem->bgs[5].y);
    }
    if ((sBGSystem->transformRequests & (1 << 6)) != 0) {
        if (sBGSystem->bgs[6].mode == BGMODE_TEXT) {
            G2S_SetBG2Offset(sBGSystem->bgs[6].x, sBGSystem->bgs[6].y);
        } else {
            MtxFx22 mtx;
            MAT2_SetScaleRot(&mtx, sBGSystem->bgs[6].rotation, sBGSystem->bgs[6].scaleX, sBGSystem->bgs[6].scaleY,
                             MAT2_ROT_DEG);
            G2S_SetBG2Affine(&mtx, sBGSystem->bgs[6].centerX, sBGSystem->bgs[6].centerY, sBGSystem->bgs[6].x,
                             sBGSystem->bgs[6].y);
        }
    }
    if ((sBGSystem->transformRequests & (1 << 7)) != 0) {
        if (sBGSystem->bgs[7].mode == BGMODE_TEXT) {
            G2S_SetBG3Offset(sBGSystem->bgs[7].x, sBGSystem->bgs[7].y);
        } else {
            MtxFx22 mtx;
            MAT2_SetScaleRot(&mtx, sBGSystem->bgs[7].rotation, sBGSystem->bgs[7].scaleX, sBGSystem->bgs[7].scaleY,
                             MAT2_ROT_DEG);
            G2S_SetBG3Affine(&mtx, sBGSystem->bgs[7].centerX, sBGSystem->bgs[7].centerY, sBGSystem->bgs[7].x,
                             sBGSystem->bgs[7].y);
        }
    }
}

void GFL_BGSystemMoveBGRequest(u8 bg, u32 op, int value) {
    GFL_BGSystemAdjustBGMoveCoord(&sBGSystem->bgs[bg], op, value);
    sBGSystem->transformRequests |= 1 << bg;
}

void GFL_BGSystemRotateBGRequest(u8 bg, u32 op, u16 value) {
    GFL_BGSystemAdjustBGRotateCoord(&sBGSystem->bgs[bg], op, value);
    sBGSystem->transformRequests |= 1 << bg;
}

void GFL_BGSystemScaleBGRequest(u8 bg, u32 op, fx32 value) {
    GFL_BGSystemAdjustBGScaleCoord(&sBGSystem->bgs[bg], op, value);
    sBGSystem->transformRequests |= 1 << bg;
}

void GFL_BGSystemAdjustBGOriginRequest(u8 bg, u32 op, int value) {
    GFL_BGSystemAdjustBGOriginCoord(&sBGSystem->bgs[bg], op, value);
    sBGSystem->transformRequests |= 1 << bg;
}

BOOL GFL_BGSystemIsPixelOfColor(u8 bg, u16 x, u16 y, const u16 *colors) {
    u8 *chars;
    u16 index;
    u8 pixelX;
    u8 pixelY;
    u8 color;
    u8 i;

    if (sBGSystem->bgs[bg].screen == NULL) {
        return FALSE;
    }

    index = GFL_BGSystemConvCoordsToTileIndex(x / 8, y / 8, sBGSystem->bgs[bg].resolution);
    chars = GFL_BGSystemGetBGCharAddress(bg);
    pixelX = x & 7;
    pixelY = y & 7;

    if (sBGSystem->bgs[bg].colorMode == GX_BG_COLORMODE_16) {
        u16 *screen = sBGSystem->bgs[bg].screen;
        u8 *tile = GFL_HeapAllocate(HEAPID_TAIL(sBGSystem->heapId), 64, FALSE, "bg_sys.c", 2679);

        chars += (screen[index] & 0x3ff) * BGSYS_TILE_SIZE_16;
        for (i = 0; i < BGSYS_TILE_SIZE_16; i++) {
            tile[i * 2] = chars[i] & 0xf;
            tile[i * 2 + 1] = chars[i] >> 4;
        }
        GFL_BGSystemFlipTile((screen[index] >> 10) & 3, tile, sBGSystem->heapId);
        color = tile[pixelX + pixelY * 8];
        GFL_HeapFree(tile);

        if ((*colors & (1 << color)) != 0) {
            return TRUE;
        }
    } else {
        if (sBGSystem->bgs[bg].mode != BGMODE_AFFINE) {
            u16 *screen = sBGSystem->bgs[bg].screen;
            u8 *tile = GFL_HeapAllocate(HEAPID_TAIL(sBGSystem->heapId), 64, FALSE, "bg_sys.c", 2703);

            // BUG: MI_CpuCopy8 takes the source first, so this copies the uninitialized buffer over the tile in VRAM
#ifdef BUGFIX
            MI_CpuCopy8(&chars[(screen[index] & 0x3ff) * BGSYS_TILE_SIZE_256], tile, 64);
#else
            MI_CpuCopy8(tile, &chars[(screen[index] & 0x3ff) * BGSYS_TILE_SIZE_256], 64);
#endif
            GFL_BGSystemFlipTile((screen[index] >> 10) & 3, tile, sBGSystem->heapId);
            color = tile[pixelX + pixelY * 8];
            GFL_HeapFree(tile);
        } else {
            u8 *screen = sBGSystem->bgs[bg].screen;
            color = chars[screen[index] * BGSYS_TILE_SIZE_256 + pixelX + pixelY * 8];
        }

        // BUG: The list is never advanced, so this loops forever unless the first color matches
        while (TRUE) {
            if (*colors == 0xffff) {
                break;
            }
            if (color == (u8)*colors) {
                return TRUE;
            }
#ifdef BUGFIX
            colors++;
#endif
        }
    }
    return FALSE;
}

static u8 GFL_BGSystemCalculationScreenSizeMode(u8 resolution, u8 mode) {
    switch (mode) {
    case BGMODE_TEXT:
        if (resolution == BGRES_256x256) {
            return GX_BG_SCRSIZE_TEXT_256x256;
        }
        if (resolution == BGRES_256x512) {
            return GX_BG_SCRSIZE_TEXT_256x512;
        }
        if (resolution == BGRES_512x256) {
            return GX_BG_SCRSIZE_TEXT_512x256;
        }
        if (resolution == BGRES_512x512) {
            return GX_BG_SCRSIZE_TEXT_512x512;
        }
        break;
    case BGMODE_AFFINE:
        if (resolution == BGRES_128x128) {
            return GX_BG_SCRSIZE_AFFINE_128x128;
        }
        if (resolution == BGRES_256x256) {
            return GX_BG_SCRSIZE_AFFINE_256x256;
        }
        if (resolution == BGRES_512x512) {
            return GX_BG_SCRSIZE_AFFINE_512x512;
        }
        if (resolution == BGRES_1024x1024) {
            return GX_BG_SCRSIZE_AFFINE_1024x1024;
        }
        break;
    case BGMODE_EXTENDED:
        if (resolution == BGRES_128x128) {
            return GX_BG_SCRSIZE_256x16PLTT_128x128;
        }
        if (resolution == BGRES_256x256) {
            return GX_BG_SCRSIZE_256x16PLTT_256x256;
        }
        if (resolution == BGRES_512x512) {
            return GX_BG_SCRSIZE_256x16PLTT_512x512;
        }
        if (resolution == BGRES_1024x1024) {
            return GX_BG_SCRSIZE_256x16PLTT_1024x1024;
        }
        break;
    }
    return 0;
}

static void GFL_BGSystemGetTileDimensions(u8 resolution, u8 *width, u8 *height) {
    switch (resolution) {
    case BGRES_128x128:
        *width = 16;
        *height = 16;
        break;
    case BGRES_256x256:
        *width = 32;
        *height = 32;
        break;
    case BGRES_256x512:
        *width = 32;
        *height = 64;
        break;
    case BGRES_512x256:
        *width = 64;
        *height = 32;
        break;
    case BGRES_512x512:
        *width = 64;
        *height = 64;
        break;
    case BGRES_1024x1024:
        *width = 128;
        *height = 128;
        break;
    }
}

static void GFL_BGSystemAdjustBGMoveCoord(BGSystemBG *bg, u32 op, int value) {
    switch (op) {
    case BG_MOVE_SET_X:
        bg->x = value;
        break;
    case BG_MOVE_RIGHT:
        bg->x += value;
        break;
    case BG_MOVE_LEFT:
        bg->x -= value;
        break;
    case BG_MOVE_SET_Y:
        bg->y = value;
        break;
    case BG_MOVE_DOWN:
        bg->y += value;
        break;
    case BG_MOVE_UP:
        bg->y -= value;
        break;
    }
}

static void GFL_BGSystemSetBGTransformIdentity(u8 bg) {
    MtxFx22 mtx;

    MAT2_SetScaleRot(&mtx, 0, FX32_ONE, FX32_ONE, MAT2_ROT_IDX);
    GFL_BGSystemSetBGTransform(bg, &mtx, 0, 0);
}

static void GFL_BGSystemUploadScript(u8 bg, const void *src, u32 offset, u32 size) {
    DC_FlushRange(src, size);
    switch (bg) {
    case 0:
        GX_LoadBG0Scr(src, offset, size);
        break;
    case 1:
        GX_LoadBG1Scr(src, offset, size);
        break;
    case 2:
        GX_LoadBG2Scr(src, offset, size);
        break;
    case 3:
        GX_LoadBG3Scr(src, offset, size);
        break;
    case 4:
        GXS_LoadBG0Scr(src, offset, size);
        break;
    case 5:
        GXS_LoadBG1Scr(src, offset, size);
        break;
    case 6:
        GXS_LoadBG2Scr(src, offset, size);
        break;
    case 7:
        GXS_LoadBG3Scr(src, offset, size);
        break;
    }
}

static void GFL_BGSystemLoadCharCore(u8 bg, const void *src, u32 size, u32 offset) {
    if (size == 0) {
        u32 uncompSize = MI_GetUncompressedSize(src);
        void *buf = GFL_HeapAllocate(HEAPID_TAIL(sBGSystem->heapId), uncompSize, FALSE, "bg_sys.c", 2963);

        GFL_BGSystemTransferUncomp(src, buf, size);
        GFL_BGSystemUploadChar(bg, buf, offset, uncompSize);
        GFL_HeapFree(buf);
        return;
    }
    GFL_BGSystemUploadChar(bg, src, offset, size);
}

static void GFL_BGSystemUploadChar(u8 bg, const void *src, u32 offset, u32 size) {
    DC_FlushRange(src, size);
    switch (bg) {
    case 0:
        GX_LoadBG0Char(src, offset, size);
        break;
    case 1:
        GX_LoadBG1Char(src, offset, size);
        break;
    case 2:
        GX_LoadBG2Char(src, offset, size);
        break;
    case 3:
        GX_LoadBG3Char(src, offset, size);
        break;
    case 4:
        GXS_LoadBG0Char(src, offset, size);
        break;
    case 5:
        GXS_LoadBG1Char(src, offset, size);
        break;
    case 6:
        GXS_LoadBG2Char(src, offset, size);
        break;
    case 7:
        GXS_LoadBG3Char(src, offset, size);
        break;
    }
}

static void GFL_BGSystemLoadScriptArea_TEXT(BGSystemBG *bg, u8 x, u8 y, u8 width, u8 height, const u16 *src, u8 srcX,
                                            u8 srcY, u8 srcWidth, u8 srcHeight, u8 large) {
    u16 *screen = bg->screen;
    u8 tilesX;
    u8 tilesY;
    u8 i;
    u8 j;

    if (screen == NULL) {
        return;
    }
    GFL_BGSystemGetTileDimensions(bg->resolution, &tilesX, &tilesY);
    if (large == FALSE) {
        for (i = 0; i < height; i++) {
            if ((u8)(y + i) < tilesY && (u8)(srcY + i) < srcHeight) {
                for (j = 0; j < width; j++) {
                    if ((u8)(x + j) < tilesX && (u8)(srcX + j) < srcWidth) {
                        screen[GFL_BGSystemConvCoordsToTileIndex(x + j, y + i, bg->resolution)] =
                            src[(srcY + i) * srcWidth + srcX + j];
                    }
                }
            }
        }
    } else {
        for (i = 0; i < height; i++) {
            if (y + i >= tilesY || srcY + i >= srcHeight) {
                break;
            }
            for (j = 0; j < width; j++) {
                if (x + j >= tilesX || srcX + j >= srcWidth) {
                    break;
                }
                screen[GFL_BGSystemConvCoordsToTileIndex(x + j, y + i, bg->resolution)] =
                    src[GFL_BGSystemConvCoordsToTileIndexEx(srcX + j, srcY + i, srcWidth, srcHeight)];
            }
        }
    }
}

static void GFL_BGSystemLoadScriptArea_AFFINE(BGSystemBG *bg, u8 x, u8 y, u8 width, u8 height, const u8 *src, u8 srcX,
                                              u8 srcY, u8 srcWidth, u8 srcHeight, u8 large) {
    u8 *screen = bg->screen;
    u8 tilesX;
    u8 tilesY;
    u8 i;
    u8 j;

    if (screen == NULL) {
        return;
    }
    GFL_BGSystemGetTileDimensions(bg->resolution, &tilesX, &tilesY);
    if (large == FALSE) {
        for (i = 0; i < height; i++) {
            if (y + i >= tilesY || srcY + i >= srcHeight) {
                break;
            }
            for (j = 0; j < width; j++) {
                if (x + j >= tilesX || srcX + j >= srcWidth) {
                    break;
                }
                screen[GFL_BGSystemConvCoordsToTileIndex(x + j, y + i, bg->resolution)] =
                    src[(srcY + i) * srcWidth + srcX + j];
            }
        }
    } else {
        for (i = 0; i < height; i++) {
            if (y + i >= tilesY || srcY + i >= srcHeight) {
                break;
            }
            for (j = 0; j < width; j++) {
                if (x + j >= tilesX || srcX + j >= srcWidth) {
                    break;
                }
                screen[GFL_BGSystemConvCoordsToTileIndex(x + j, y + i, bg->resolution)] =
                    src[GFL_BGSystemConvCoordsToTileIndexEx(srcX + j, srcY + i, srcWidth, srcHeight)];
            }
        }
    }
}

static void GFL_BGSystemLoadScriptArea_EXTENDED(BGSystemBG *bg, u8 x, u8 y, u8 width, u8 height, const u16 *src,
                                                u8 srcX, u8 srcY, u8 srcWidth, u8 srcHeight, u8 large) {
    u16 *screen = bg->screen;
    u8 tilesX;
    u8 tilesY;
    u8 i;
    u8 j;

    if (screen == NULL) {
        return;
    }
    GFL_BGSystemGetTileDimensions(bg->resolution, &tilesX, &tilesY);
    if (large == FALSE) {
        for (i = 0; i < height; i++) {
            if ((u8)(y + i) < tilesY && (u8)(srcY + i) < srcHeight) {
                for (j = 0; j < width; j++) {
                    if ((u8)(x + j) < tilesX && (u8)(srcX + j) < srcWidth) {
                        screen[(y + i) * tilesX + x + j] = src[(srcY + i) * srcWidth + srcX + j];
                    }
                }
            }
        }
    } else {
        for (i = 0; i < height; i++) {
            if (y + i >= tilesY || srcY + i >= srcHeight) {
                break;
            }
            for (j = 0; j < width; j++) {
                if (x + j >= tilesX || srcX + j >= srcWidth) {
                    break;
                }
                screen[(y + i) * tilesX + x + j] =
                    src[GFL_BGSystemConvCoordsToTileIndexEx(srcX + j, srcY + i, srcWidth, srcHeight)];
            }
        }
    }
}

static void GFL_BGSystemFillScriptArea_TEXT(BGSystemBG *bg, u16 tile, u8 x, u8 y, u8 width, u8 height, u8 palette) {
    u16 *screen = bg->screen;
    u8 tilesX;
    u8 tilesY;
    u8 i;
    u8 j;
    u16 index;

    if (screen == NULL) {
        return;
    }
    GFL_BGSystemGetTileDimensions(bg->resolution, &tilesX, &tilesY);
    for (i = y; i < y + height; i++) {
        if (i >= tilesY) {
            break;
        }
        for (j = x; j < x + width; j++) {
            if (j >= tilesX) {
                break;
            }
            index = GFL_BGSystemConvCoordsToTileIndex(j, i, bg->resolution);
            if (palette == BGSYS_FILL_TILE_PALETTE) {
                screen[index] = tile;
            } else if (palette == BGSYS_FILL_KEEP_PALETTE) {
                screen[index] = (screen[index] & 0xf000) + tile;
            } else {
                screen[index] = (palette << 12) + tile;
            }
        }
    }
}

static void GFL_BGSystemFillScriptArea_AFFINE(BGSystemBG *bg, u8 tile, u8 x, u8 y, u8 width, u8 height) {
    u8 *screen = bg->screen;
    u8 tilesX;
    u8 tilesY;
    u8 i;
    u8 j;

    if (screen == NULL) {
        return;
    }
    GFL_BGSystemGetTileDimensions(bg->resolution, &tilesX, &tilesY);
    for (i = y; i < y + height; i++) {
        if (i >= tilesY) {
            break;
        }
        for (j = x; j < x + width; j++) {
            if (j >= tilesX) {
                break;
            }
            screen[GFL_BGSystemConvCoordsToTileIndex(j, i, bg->resolution)] = tile;
        }
    }
}

static void GFL_BGSystemFillScriptArea_EXTENDED(BGSystemBG *bg, u16 tile, u8 x, u8 y, u8 width, u8 height, u8 palette) {
    u16 *screen = bg->screen;
    u8 tilesX;
    u8 tilesY;
    u8 i;
    u8 j;

    if (screen == NULL) {
        return;
    }
    GFL_BGSystemGetTileDimensions(bg->resolution, &tilesX, &tilesY);
    for (i = y; i < y + height; i++) {
        if (i >= tilesY) {
            break;
        }
        for (j = x; j < x + width; j++) {
            if (j >= tilesX) {
                break;
            }
            if (palette == BGSYS_FILL_TILE_PALETTE) {
                screen[tilesX * i + j] = tile;
            } else if (palette == BGSYS_FILL_KEEP_PALETTE) {
                screen[tilesX * i + j] = (screen[tilesX * i + j] & 0xf000) + tile;
            } else {
                screen[tilesX * i + j] = (palette << 12) + tile;
            }
        }
    }
}

void GFL_BGSystemSetScriptTile(u32 bg, u32 x, u32 y, u16 map) {
    u16 *screen = sBGSystem->bgs[bg].screen;
    u32 resolution = sBGSystem->bgs[bg].resolution;

    if (screen != NULL) {
        screen[GFL_BGSystemConvCoordsToTileIndex(x, y, resolution)] = map;
    }
}

static void GFL_BGSystemAllocScreen(u8 bg, u32 offset, u32 size) {
    u32 partial;

    switch (bg) {
    case 0:
    case 1:
    case 2:
    case 3:
        partial = (size % 0x20) != 0 ? 1 : 0;
        GFL_AreaManagerSetBits(sBGSystem->charAreas[BGSYS_ENGINE_MAIN], (offset + sBGSystem->screenBase[bg]) / 0x20,
                               size / 0x20 + partial);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        partial = (size % 0x20) != 0 ? 1 : 0;
        GFL_AreaManagerSetBits(sBGSystem->charAreas[BGSYS_ENGINE_SUB], (offset + sBGSystem->screenBase[bg]) / 0x20,
                               size / 0x20 + partial);
        break;
    }
}

static void GFL_BGSystemFreeScreenMemory(u8 bg, u32 offset, u32 size) {
    u32 partial;

    switch (bg) {
    case 0:
    case 1:
    case 2:
    case 3:
        partial = (size % 0x20) != 0 ? 1 : 0;
        GFL_AreaManagerDeAlloc(sBGSystem->charAreas[BGSYS_ENGINE_MAIN], (offset + sBGSystem->screenBase[bg]) / 0x20,
                               size / 0x20 + partial);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        partial = (size % 0x20) != 0 ? 1 : 0;
        GFL_AreaManagerDeAlloc(sBGSystem->charAreas[BGSYS_ENGINE_SUB], (offset + sBGSystem->screenBase[bg]) / 0x20,
                               size / 0x20 + partial);
        break;
    }
}

static void GFL_BGSystemFlipTile(u8 flip, u8 *tile, u32 heapId) {
    u8 *buf;
    u8 i;
    u8 j;

    if (flip == 0) {
        return;
    }
    buf = GFL_HeapAllocate(HEAPID_TAIL((HeapID)heapId), 64, FALSE, "bg_sys.c", 3400);
    if (flip & 1) {
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 8; j++) {
                buf[i * 8 + j] = tile[i * 8 + (7 - j)];
            }
        }
        // BUG: MI_CpuCopy8 takes the source first, so this copies the tile over the flipped one, and the tile is left
        // as it was
#ifdef BUGFIX
        MI_CpuCopy8(buf, tile, 64);
#else
        MI_CpuCopy8(tile, buf, 64);
#endif
    }
    if (flip & 2) {
        // BUG: The same, so the buffer's rows are copied over the tile upside down. After the horizontal flip above the
        // buffer holds the unflipped tile, and the tile is only flipped vertically; otherwise the buffer is
        // uninitialized, and the tile gets its contents
#ifdef BUGFIX
        for (i = 0; i < 8; i++) {
            MI_CpuCopy8(&tile[(7 - i) * 8], &buf[i * 8], 8);
        }
        MI_CpuCopy8(buf, tile, 64);
#else
        for (i = 0; i < 8; i++) {
            MI_CpuCopy8(&buf[i * 8], &tile[(7 - i) * 8], 8);
        }
        MI_CpuCopy8(tile, buf, 64);
#endif
    }
    GFL_HeapFree(buf);
}

static void GFL_BGSystemAdjustBGRotateCoord(BGSystemBG *bg, u32 op, u16 value) {
    switch (op) {
    case BG_ROTATE_SET:
        bg->rotation = value;
        break;
    case BG_ROTATE_ADD:
        bg->rotation += value;
        break;
    case BG_ROTATE_SUB:
        bg->rotation -= value;
        break;
    }
}

static void GFL_BGSystemAdjustBGScaleCoord(BGSystemBG *bg, u32 op, fx32 value) {
    switch (op) {
    case BG_SCALE_SET_X:
        bg->scaleX = value;
        break;
    case BG_SCALE_ADD_X:
        bg->scaleX += value;
        break;
    case BG_SCALE_SUB_X:
        bg->scaleX -= value;
        break;
    case BG_SCALE_SET_Y:
        bg->scaleY = value;
        break;
    case BG_SCALE_ADD_Y:
        bg->scaleY += value;
        break;
    case BG_SCALE_SUB_Y:
        bg->scaleY -= value;
        break;
    }
}

static void GFL_BGSystemAdjustBGOriginCoord(BGSystemBG *bg, u32 op, int value) {
    switch (op) {
    case BG_CENTER_SET_X:
        bg->centerX = value;
        break;
    case BG_CENTER_ADD_X:
        bg->centerX += value;
        break;
    case BG_CENTER_SUB_X:
        bg->centerX -= value;
        break;
    case BG_CENTER_SET_Y:
        bg->centerY = value;
        break;
    case BG_CENTER_ADD_Y:
        bg->centerY += value;
        break;
    case BG_CENTER_SUB_Y:
        bg->centerY -= value;
        break;
    }
}
