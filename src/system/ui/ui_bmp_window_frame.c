#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "system/ui/ui_bmp_window_frame.h"

// The system's window frames: loading them from the window frame archive and drawing them around windows. The file's
// name is a guess: the ROM has no string for it

static u32 GetSystemMessageBoxCharDataID(u8 type);
static void BmpWindow_DrawFrameCore(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette, u16 frameChar);

// The window frame archive's files for each frame type
static const u8 SYSTEM_MSGBOX_DATIDS_CHAR[] = { 8, 10 };
static const u8 SYSTEM_MSGBOX_DATIDS_PALETTE[] = { 3, 0 };

static u32 GetSystemMessageBoxCharDataID(u8 type) {
    return SYSTEM_MSGBOX_DATIDS_CHAR[type];
}

u32 GetSystemMessageBoxPaletteDataID(u8 type) {
    return SYSTEM_MSGBOX_DATIDS_PALETTE[type];
}

void LoadSystemMessageBoxBGChar(u8 bg, u16 frameChar, u8 type, HeapID heapId) {
    GFL_BGSystemLoadNCGRStatic(ARCID_WINFRAME, GetSystemMessageBoxCharDataID(type), bg, frameChar, 0, FALSE, heapId);
}

void LoadSystemMessageBoxPalette(u8 bg, u8 framePalette, u8 type, HeapID heapId) {
    u32 fileId = GetSystemMessageBoxPaletteDataID(type);

    if (bg < BGSYS_BG_SUB) {
        GFL_BGSystemLoadNCLRDefault(ARCID_WINFRAME, fileId, PALTYPE_MAIN_BG, framePalette * 0x20, 0x20, heapId);
    } else {
        GFL_BGSystemLoadNCLRDefault(ARCID_WINFRAME, fileId, PALTYPE_SUB_BG, framePalette * 0x20, 0x20, heapId);
    }
}

void LoadSystemMessageBox(u8 bg, u16 frameChar, u8 framePalette, u8 type, HeapID heapId) {
    LoadSystemMessageBoxBGChar(bg, frameChar, type, heapId);
    LoadSystemMessageBoxPalette(bg, framePalette, type, heapId);
}

u32 LoadCursorImageEndOfHeap(u8 bg, u8 framePalette, u8 type, HeapID heapId) {
    u32 chars = GFL_BGSystemLoadNCGRDynamic(ARCID_WINFRAME, GetSystemMessageBoxCharDataID(type), bg, 0, FALSE, heapId);

    LoadSystemMessageBoxPalette(bg, framePalette, type, heapId);
    return chars;
}

void FreeCursorImageEndOfHeap(u32 bg, u32 chars) {
    GFL_BGSystemFreeCharMemory(bg, CHAR_POSITION(chars), CHAR_SIZE(chars));
}

static void BmpWindow_DrawFrameCore(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette, u16 frameChar) {
    GFL_BGSystemFillScriptArea(bg, frameChar, x - 1, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, frameChar + 1, x, y - 1, width, 1, palette);
    GFL_BGSystemFillScriptArea(bg, frameChar + 2, x + width, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, frameChar + 3, x - 1, y, 1, height, palette);
    GFL_BGSystemFillScriptArea(bg, frameChar + 5, x + width, y, 1, height, palette);
    GFL_BGSystemFillScriptArea(bg, frameChar + 6, x - 1, y + height, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, frameChar + 7, x, y + height, width, 1, palette);
    GFL_BGSystemFillScriptArea(bg, frameChar + 8, x + width, y + height, 1, 1, palette);
}

void BmpWindow_DrawFrame(BmpWindow *window, u8 transfer, u16 frameChar, u8 framePalette) {
    u8 bg = BmpWindow_GetBGIndex(window);

    BmpWindow_DrawFrameCore(bg, BmpWindow_GetPositionX(window), BmpWindow_GetPositionY(window),
                            BmpWindow_GetWidth1(window), BmpWindow_GetHeight2(window), framePalette, frameChar);
    if (transfer == WINDOW_FRAME_TRANSFER_NOW) {
        GFL_BGSystemLoadScript(bg);
    } else if (transfer == WINDOW_FRAME_TRANSFER_VBLANK) {
        GFL_BGSystemQueueScriptLoad(bg);
    }
}

void BmpWindow_DrawFrameEndOfHeap(BmpWindow *window, u8 transfer, u32 chars, u8 framePalette) {
    BmpWindow_DrawFrame(window, transfer, CHAR_POSITION(chars), framePalette);
}

void BmpWindow_ClearFrame(BmpWindow *window, u8 transfer) {
    u8 bg = BmpWindow_GetBGIndex(window);

    GFL_BGSystemFillScriptArea(bg, 0, BmpWindow_GetPositionX(window) - 1, BmpWindow_GetPositionY(window) - 1,
                               BmpWindow_GetWidth1(window) + 2, BmpWindow_GetHeight2(window) + 2, 0);
    if (transfer == WINDOW_FRAME_TRANSFER_NOW) {
        GFL_BGSystemLoadScript(bg);
    } else if (transfer == WINDOW_FRAME_TRANSFER_VBLANK) {
        GFL_BGSystemQueueScriptLoad(bg);
    }
}
