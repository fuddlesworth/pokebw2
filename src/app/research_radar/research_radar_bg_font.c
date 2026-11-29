// The ROM names this file bg_font.c.
#include "types.h"
#include "app/research_radar/research_radar_bg_font.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "system/ui/ui_print_system.h"

struct BGFont {
    BGFontSetup setup;
    Font *font;
    MessageData *messageData;
    BmpWindow *window;
    BOOL visible;
};

static int BGFont_GetCenteredX(BGFont *bgFont, const StringBuf *str);

BGFont *BGFont_Create(const BGFontSetup *setup, Font *font, MessageData *messageData, HeapID heapId) {
    BGFont *bgFont = GFL_HeapAllocate(heapId, sizeof(BGFont), FALSE, "bg_font.c", 55);

    bgFont->setup = *setup;
    bgFont->font = font;
    bgFont->messageData = messageData;
    bgFont->window = BmpWindow_CreateDynamic(setup->window.bg, setup->window.x, setup->window.y, setup->window.width,
                                             setup->window.height, setup->window.palette, FALSE);
    bgFont->visible = TRUE;
    return bgFont;
}

void BGFont_Delete(BGFont *bgFont) {
    BmpWindow_Free(bgFont->window);
    GFL_HeapFree(bgFont);
}

void BGFont_PrintMessage(BGFont *bgFont, u32 stringId) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(bgFont->messageData, stringId);

    BGFont_PrintString(bgFont, str);
    GFL_HeapFree(str);
}

void BGFont_PrintString(BGFont *bgFont, const StringBuf *str) {
    u16 color = ((bgFont->setup.window.letterColor & 0x1f) << 10) | ((bgFont->setup.window.shadowColor & 0x1f) << 5) |
                (bgFont->setup.window.backColor & 0x1f);
    GFLBitmap *bitmap = BmpWindow_GetBitmap(bgFont->window);
    int x;
    int y;

    GFL_BitmapFill(bitmap, bgFont->setup.window.backColor);
    if (bgFont->setup.centered) {
        x = bgFont->setup.window.textX + BGFont_GetCenteredX(bgFont, str);
        y = bgFont->setup.window.textY;
    } else {
        x = bgFont->setup.window.textX;
        y = bgFont->setup.window.textY;
    }
    GFL_TextRendererDrawToBitmapEx(bitmap, x, y, str, bgFont->font, color);
    if (bgFont->visible) {
        BmpWindow_Transfer(bgFont->window);
    }
}

void BGFont_SetVisible(BGFont *bgFont, BOOL visible) {
    if (!bgFont->visible && visible) {
        BmpWindow_Transfer(bgFont->window);
    } else if (bgFont->visible && !visible) {
        BmpWindow *window = bgFont->window;

        BmpWindow_ClearScreen(window);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
    }
    bgFont->visible = visible;
}

void BGFont_SetPalette(BGFont *bgFont, u8 palette) {
    BmpWindow_SetPalette(bgFont->window, palette);
    GFL_BGSystemSetScriptPaletteNumber(BmpWindow_GetBGIndex(bgFont->window), BmpWindow_GetPositionX(bgFont->window),
                                       BmpWindow_GetPositionY(bgFont->window), BmpWindow_GetWidth1(bgFont->window),
                                       BmpWindow_GetHeight2(bgFont->window), palette);
    if (bgFont->visible) {
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(bgFont->window));
    }
}

static int BGFont_GetCenteredX(BGFont *bgFont, const StringBuf *str) {
    int width = BmpWindow_GetSizeX(bgFont->window) * 8;
    int x = (width - (int)GFL_FontGetBlockWidth(str, bgFont->font, 0)) * 0.5f;

    if (x < 0) {
        x = 0;
    }
    return x;
}
