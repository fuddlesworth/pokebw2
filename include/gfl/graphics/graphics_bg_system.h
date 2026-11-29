#ifndef POKEBW2_GFL_GRAPHICS_GRAPHICS_BG_SYSTEM_H
#define POKEBW2_GFL_GRAPHICS_GRAPHICS_BG_SYSTEM_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "struct_decls.h"

// The BG system: the eight BGs of the two engines, their screen buffers, and the characters allocated in each
// engine's BG VRAM. BGs 0 to 3 are the main engine's and 4 to 7 the sub engine's. It grew out of Gen 4's BG code,
// pokeplatinum's bg_window.c, without the BgConfig that each function took.

// The BG system's setups. Names and layouts from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

// BG sizes in pixels
enum {
    BGRES_128x128,
    BGRES_256x256,
    BGRES_256x512,
    BGRES_512x256,
    BGRES_512x512,
    BGRES_1024x1024,
};

// A text BG has a screen of 16-bit map entries. An affine BG has 8-bit entries, and an extended BG is an affine BG
// with 16-bit entries
enum {
    BGMODE_TEXT,
    BGMODE_AFFINE,
    BGMODE_EXTENDED,
};

// Changes to a BG's offset: set x, add to it or subtract from it, and the same for y
enum {
    BG_MOVE_SET_X,
    BG_MOVE_RIGHT,
    BG_MOVE_LEFT,
    BG_MOVE_SET_Y,
    BG_MOVE_DOWN,
    BG_MOVE_UP,
};

typedef struct {
    u32 x;
    u32 y;
    u32 screenSize;
    u32 screenOffset;
    u8 resolution;
    u8 colorMode;
    u8 screenBase;
    u8 charBase;
    u32 charSize;
    u8 extPaletteSlot;
    u8 priority;
    u8 areaOverflow;
    u32 mosaic;
} BGSetup;

typedef struct {
    u32 displayMode;
    u32 bgModeMain;
    u32 bgModeSub;
    BOOL bg0Is3D;
} BGSystemLCDConfig;

enum {
    BGSYS_ENGINE_MAIN,
    BGSYS_ENGINE_SUB,
};

// The rest are ours

#define BGSYS_BG_COUNT 8
// The first BG of the sub engine
#define BGSYS_BG_SUB 4

// The size of a character in bytes
#define BGSYS_TILE_SIZE_16 0x20
#define BGSYS_TILE_SIZE_256 0x40

// Changes to an affine BG's transform, continuing the BG_MOVE_* values
enum {
    BG_ROTATE_SET,
    BG_ROTATE_ADD,
    BG_ROTATE_SUB,
    BG_SCALE_SET_X,
    BG_SCALE_ADD_X,
    BG_SCALE_SUB_X,
    BG_SCALE_SET_Y,
    BG_SCALE_ADD_Y,
    BG_SCALE_SUB_Y,
    BG_CENTER_SET_X,
    BG_CENTER_ADD_X,
    BG_CENTER_SUB_X,
    BG_CENTER_SET_Y,
    BG_CENTER_ADD_Y,
    BG_CENTER_SUB_Y,
};

// The palette argument of GFL_BGSystemFillScriptArea, other than a palette number: keep each entry's palette, or take
// it from the tile
#define BGSYS_FILL_KEEP_PALETTE 16
#define BGSYS_FILL_TILE_PALETTE 17

void GFL_BGSystemCreate(HeapID heapId);
void GFL_BGSystemFree(void);
// Allocates characters of a BG for size bytes, searching from the start or the end of its characters, and returns
// the first character, or AREA_MANAGER_FAIL. GFL_BGSystemAllocCharAt marks characters as allocated
u32 GFL_BGSystemAllocChar(u32 bg, u32 size, u32 fromEnd);
BOOL GFL_BGSystemAllocCharAt(u32 bg, u32 pos, u32 size);
void GFL_BGSystemFreeCharMemory(u32 bg, u32 pos, u32 size);
void GFL_BGSystemSetLCDConfig(const BGSystemLCDConfig *config);
// Sets only the modes of one engine from a config: the display mode, main BG mode and BG 0 of the main engine, or the
// BG mode of the sub engine
void GFL_BGSystemSetLCDConfigForEngine(const BGSystemLCDConfig *config, u32 engine);
void GFL_BGSystemCreateBG(u8 bg, const BGSetup *setup, u8 mode);
void GFL_BGSystemReleaseBG(u8 bg);
// Enables BG 0 of the main engine, where the 3D is drawn, and sets its priority
void GFL_BGSystemSet3DBGPriority(u16 priority);
void GFL_BGSystemSetBGPriority(u8 bg, u8 priority);
void GFL_BGSystemSetBGEnabled(u8 bg, u8 enabled);
// Moves a BG now, with a BG_MOVE_* change, or at the next update
void GFL_BGSystemMoveBG(u8 bg, u8 op, int value);
void GFL_BGSystemMoveBGRequest(u8 bg, u32 op, int value);
int GFL_BGSystemGetBGOffsetX(u32 bg);
int GFL_BGSystemGetBGOffsetY(u32 bg);
// Sets the matrix and center of an affine BG, after moving it
void GFL_BGSystemSetBGTransformEx(u8 bg, u32 op, int value, const MtxFx22 *mtx, int centerX, int centerY);
void GFL_BGSystemSetBGTransform(u8 bg, const MtxFx22 *mtx, int centerX, int centerY);
// Change an affine BG's transform at the next update, with a BG_ROTATE_*, BG_SCALE_* or BG_CENTER_* change
void GFL_BGSystemRotateBGRequest(u8 bg, u32 op, u16 value);
void GFL_BGSystemScaleBGRequest(u8 bg, u32 op, fx32 value);
void GFL_BGSystemAdjustBGOriginRequest(u8 bg, u32 op, int value);
// Loads a BG's screen buffer to VRAM now, or at the next update
void GFL_BGSystemLoadScript(u8 bg);
void GFL_BGSystemQueueScriptLoad(u8 bg);
// Loads a screen to VRAM at offset map entries. A size of 0 means the data is compressed, and then it goes through
// the BG's screen buffer if it has one
void GFL_BGSystemLoadScriptCore(u8 bg, const void *src, u32 size, u32 offset);
// Copy a screen to a BG's screen buffer, at offset map entries. A size of 0 means the data is compressed
void GFL_BGSystemBufferScriptDefault(u8 bg, const void *src, u32 size);
void GFL_BGSystemBufferScript(u8 bg, const void *src, u32 size, u32 offset);
// Loads characters to a BG at a character offset, or to characters it allocates, returning the first. A size of 0
// means the data is compressed
void GFL_BGSystemLoadChar(u8 bg, const void *src, u32 size, u32 offset);
u32 GFL_BGSystemLoadCharDynamic(u32 bg, const void *src, u32 size);
// Clears size bytes of a BG's characters from a byte offset
void GFL_BGSystemClearCharCore(u8 bg, u32 size, u32 offset, HeapID heapId);
// Fills tileCount characters from offset of a BG with a color index, and allocates them, or frees them
void GFL_BGSystemFillChar(u32 bg, u32 fillIndex, u32 tileCount, u32 offset);
void GFL_BGSystemFreeFilledChar(u32 bg, u32 tileCount, u32 offset);
// Loads colors to the standard BG palette of a BG's engine
void GFL_BGSystemUploadStdPalette(u8 bg, const void *src, u16 size, u16 offset);
// Sets the backdrop color, the first of a BG's engine's palette
void GFL_BGSystemResetStdPalette(u8 bg, GXRgb color);
// Copy a rectangle of map entries to a BG's screen buffer. The source is width by height entries, or srcWidth by
// srcHeight entries from which GFL_BGSystemLoadScriptArea takes the rectangle at srcX and srcY.
// GFL_BGSystemLoadScriptAreaLarge takes it from a source of 32x32 blocks, as a screen of a size above 256x256 is stored
void GFL_BGSystemLoadScriptAreaAll(u8 bg, const void *src, u8 x, u8 y, u8 width, u8 height);
void GFL_BGSystemLoadScriptArea(u8 bg, u8 x, u8 y, u8 width, u8 height, const void *src, u8 srcX, u8 srcY, u8 srcWidth,
                                u8 srcHeight);
void GFL_BGSystemLoadScriptAreaLarge(u8 bg, u8 x, u8 y, u8 width, u8 height, const void *src, u8 srcX, u8 srcY,
                                     u8 srcWidth, u8 srcHeight);
// Fills a rectangle of a BG's screen buffer with a tile, with a palette or BGSYS_FILL_*
void GFL_BGSystemFillScriptArea(u8 bg, u16 tile, u8 x, u8 y, u8 width, u8 height, u8 palette);
void GFL_BGSystemSetScriptPaletteNumber(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette);
void GFL_BGSystemClearBG(u8 bg);
void GFL_BGSystemClearChar(u8 bg);
void GFL_BGSystemClearScript(u8 bg);
// Fills a BG's whole screen with a map entry, loaded now or at the next update
void GFL_BGSystemFillScript(u8 bg, u16 map);
void GFL_BGSystemFillScriptAsync(u8 bg, u16 map);
void *GFL_BGSystemGetBGCharAddress(u8 bg);
// Returns the BG's screen buffer, or NULL
void *GFL_BGSystemIsScriptHeapExists(u8 bg);
int GFL_BGSystemGetBGOffsetX2(u8 bg);
int GFL_BGSystemGetBGOffsetY2(u8 bg);
u8 GFL_BGSystemGetBGMode(u8 bg);
u8 GFL_BGSystemGetBGColorPaletteMode(u8 bg);
u8 GFL_BGSystemGetBGBytesPerTile(u8 bg);
u8 GFL_BGSystemGetBGPriority(u8 bg);
// Sends the moves and screen loads requested since the last update
void GFL_BGSystemUpdate(void);
// Whether the pixel at x and y of a BG has one of the colors of a list: a bit mask of color indexes for 16 colors,
// or a list of indexes that ends with 0xffff for 256 colors, which loops forever unless the first is a match
BOOL GFL_BGSystemIsPixelOfColor(u8 bg, u16 x, u16 y, const u16 *colors);
// Sets the map entry of a tile of a BG's screen buffer
void GFL_BGSystemSetScriptTile(u32 bg, u32 x, u32 y, u16 map);

#endif // POKEBW2_GFL_GRAPHICS_GRAPHICS_BG_SYSTEM_H
