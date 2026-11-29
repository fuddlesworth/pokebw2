#ifndef POKEBW2_GFL_GRAPHICS_GRAPHICS_BMP_WINDOW_H
#define POKEBW2_GFL_GRAPHICS_GRAPHICS_BMP_WINDOW_H

#include "types.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// Windows on a BG that are drawn to as bitmaps (bmp_win.c). A window has a bitmap of its own characters, which
// BmpWindow_FlushChar loads to the BG, and an area of the BG's screen buffer that BmpWindow_FlushMap points at them.
// The area is the size of the bitmap unless BmpWindow_SetHeight2 changes it

// The heap that windows are allocated from
void BmpWindow_InitAllocator(HeapID heapId);
void BmpWindow_FreeAllocator(void);
// A window of width by height tiles at x and y, whose characters are allocated in the BG's characters, from the end
// if fromEnd, or placed at charPosition
BmpWindow *BmpWindow_CreateDynamic(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette, u8 fromEnd);
BmpWindow *BmpWindow_CreateStatic(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette, u32 charPosition);
void BmpWindow_Free(BmpWindow *window);
void BmpWindow_FlushChar(BmpWindow *window);
void BmpWindow_FlushMap(BmpWindow *window);
// Draws a frame around the window on the BG's screen buffer, from the 8 characters from frameChar: the top left
// corner, top, top right corner, left, right, bottom left corner, bottom and bottom right corner
void BmpWindow_MakeFrameScreen(BmpWindow *window, u16 frameChar, u8 palette);
// Clears the window's area of its BG's screen
void BmpWindow_ClearScreen(BmpWindow *window);
u8 BmpWindow_GetBGIndex(BmpWindow *window);
// The size of the bitmap, and of the area of the screen, in tiles
u8 BmpWindow_GetSizeX(BmpWindow *window);
u8 BmpWindow_GetSizeY(BmpWindow *window);
u8 BmpWindow_GetWidth1(BmpWindow *window);
u8 BmpWindow_GetHeight2(BmpWindow *window);
u8 BmpWindow_GetPositionX(BmpWindow *window);
u8 BmpWindow_GetPositionY(BmpWindow *window);
u16 BmpWindow_GetCharPosition(BmpWindow *window);
GFLBitmap *BmpWindow_GetBitmap(BmpWindow *window);
u8 BmpWindow_GetPalette(BmpWindow *window);
void BmpWindow_SetPositionX(BmpWindow *window, u8 x);
void BmpWindow_SetPositionY(BmpWindow *window, u8 y);
void BmpWindow_SetHeight2(BmpWindow *window, u8 height);
void BmpWindow_SetPalette(BmpWindow *window, u8 palette);

// Copies the window's characters and screen, the screen at the next VBlank
static inline void BmpWindow_Transfer(BmpWindow *window) {
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

// BmpWindow_Transfer with the screen copied at once
static inline void BmpWindow_TransferNow(BmpWindow *window) {
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

// Clears the window's area of the screen, and copies the screen at once
static inline void BmpWindow_ClearScreenNow(BmpWindow *window) {
    BmpWindow_ClearScreen(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

#endif // POKEBW2_GFL_GRAPHICS_GRAPHICS_BMP_WINDOW_H
