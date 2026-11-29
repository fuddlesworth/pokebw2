// The ROM names this file app_taskmenu.c.
#include "types.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_print_system.h"

// The menus' task menus: a column of buttons, one window each, picked with the keys or the touch screen, and single
// buttons of the same look

#define DEFAULT_WIDTH 13
#define DEFAULT_HEIGHT 3

// BGs 0 to 3 are the main screen's
#define MAIN_BG_LAST 3

// The frame's characters and palettes in the menus' common archive
#define FRAME_CHAR_FILE 0x20
#define FRAME_PLTT_FILE 0x1f

// The frame's tiles: the corners and edges, then three tiles for the icon of each item type from 1
#define FRAME_TILE_SIZE 0x20
enum {
    FRAME_TILE_TOP_LEFT,
    FRAME_TILE_TOP,
    FRAME_TILE_TOP_RIGHT,
    FRAME_TILE_LEFT,
    FRAME_TILE_CENTER,
    FRAME_TILE_RIGHT,
    FRAME_TILE_BOTTOM_LEFT,
    FRAME_TILE_BOTTOM,
    FRAME_TILE_BOTTOM_RIGHT,
};
#define FRAME_TILE_ICON(type) (((type) - 1) * 3 + 9)

// The color of a button's palette that pulses
#define PULSE_COLOR_OFFSET (6 * sizeof(GXRgb))

// Where a button's text starts
#define TEXT_X 10
#define TEXT_Y 6

struct AppTaskMenuResource {
    u16 bg;
    u16 palette;
    NNSG2dCharacterData *character;
    void *characterFile;
    u32 paddingC;
    Font *font;
    PrintQueue *queue;
};

struct AppTaskMenu {
    u8 cursorPos;
    u8 flashCount;
    u16 pulseAngle;
    GXRgb pulseColor;
    BOOL isUpdatingText;
    BOOL isDecided;
    BOOL isLocked;
    u32 flashSpeed;
    BmpWindow **windows;
    AppTaskMenuItem *items;
    AppTaskMenuInit init;
    AppTaskMenuResource *res;
};

struct AppTaskMenuWindow {
    BmpWindow *window;
    u32 padding4;
    BOOL isFlashing;
    BOOL isUpdatingText;
    u16 flashCount;
    u16 flashSpeed;
    u16 pulseAngle;
    GXRgb pulseColor;
    AppTaskMenuResource *res;
    GXRgb color1;
    GXRgb color2;
};

static void AppTaskMenu_CreateWindows(AppTaskMenu *menu, AppTaskMenuResource *res);
static void AppTaskMenu_SetWindowActive(BmpWindow *window, AppTaskMenuResource *res, BOOL active);
static void AppTaskMenu_PulseCursorColor(u16 *angle, GXRgb *color, u8 bg, u8 palette);
static void AppTaskMenuWindow_PulseColor(u16 *angle, GXRgb *color, u8 bg, u8 palette, GXRgb color1, GXRgb color2);
static void AppTaskMenu_UpdateKeys(AppTaskMenu *menu);
static void AppTaskMenu_UpdateTouch(AppTaskMenu *menu);
static AppTaskMenuWindow *AppTaskMenuWindow_CreateCore(AppTaskMenuResource *res, const AppTaskMenuItem *item, u8 x,
                                                       u8 y, u8 width, u8 height, u32 fastFlash, BOOL centered,
                                                       HeapID heapId);
static void AppTaskMenuWindow_FreeCore(AppTaskMenuWindow *win);
static void AppTaskMenu_DrawFrame(BmpWindow *window, AppTaskMenuResource *res, u32 type);

AppTaskMenu *AppTaskMenu_Create(AppTaskMenuInit *init, AppTaskMenuResource *res) {
    AppTaskMenu *menu = GFL_HeapAllocate(init->heapId, sizeof(AppTaskMenu), FALSE, "app_taskmenu.c", 162);

    menu->init = *init;
    menu->res = res;
    menu->windows =
        GFL_HeapAllocate(menu->init.heapId, menu->init.itemCount * sizeof(BmpWindow *), FALSE, "app_taskmenu.c", 168);
    menu->items = GFL_HeapAllocate(menu->init.heapId, menu->init.itemCount * sizeof(AppTaskMenuItem), FALSE,
                                   "app_taskmenu.c", 169);
    MIi_CpuCopy16(menu->init.items, menu->items, menu->init.itemCount * sizeof(AppTaskMenuItem));
    menu->isDecided = FALSE;
    menu->isLocked = FALSE;
    menu->cursorPos = 0;
    menu->flashCount = 0;
    menu->pulseAngle = 0;
    menu->flashSpeed = 1;
    menu->init.width = init->width == 0 ? DEFAULT_WIDTH : init->width;
    menu->init.height = init->height == 0 ? DEFAULT_HEIGHT : init->height;

    AppTaskMenu_CreateWindows(menu, res);
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, TRUE);
    }
    menu->isUpdatingText = TRUE;
    return menu;
}

AppTaskMenu *AppTaskMenu_CreateFastFlash(AppTaskMenuInit *init, AppTaskMenuResource *res) {
    AppTaskMenu *menu = AppTaskMenu_Create(init, res);
    menu->flashSpeed = 2;
    return menu;
}

void AppTaskMenu_Free(AppTaskMenu *menu) {
    u8 bg = BmpWindow_GetBGIndex(menu->windows[0]);
    u8 i;

    for (i = 0; i < menu->init.itemCount; i++) {
        while (PrintQueue_IsBitmapPending(menu->res->queue, BmpWindow_GetBitmap(menu->windows[i]))) {
            PrintQueue_Main(menu->res->queue);
        }
    }
    for (i = 0; i < menu->init.itemCount; i++) {
        BmpWindow_ClearScreen(menu->windows[i]);
        BmpWindow_Free(menu->windows[i]);
    }
    GFL_BGSystemQueueScriptLoad(bg);
    GFL_HeapFree(menu->windows);
    GFL_HeapFree(menu->items);
    GFL_HeapFree(menu);
}

void AppTaskMenu_UpdateText(AppTaskMenu *menu) {
    if (menu->isUpdatingText == TRUE) {
        BOOL printed = TRUE;
        u8 i;

        for (i = 0; i < menu->init.itemCount; i++) {
            if (PrintQueue_IsBitmapPending(menu->res->queue, BmpWindow_GetBitmap(menu->windows[i])) == TRUE) {
                printed = FALSE;
            }
        }
        if (printed == TRUE) {
            for (i = 0; i < menu->init.itemCount; i++) {
                BmpWindow_Transfer(menu->windows[i]);
            }
            menu->isUpdatingText = FALSE;
        }
    }
}

void AppTaskMenu_Update(AppTaskMenu *menu) {
    AppTaskMenu_UpdateText(menu);
    if (menu->isDecided == FALSE) {
        AppTaskMenu_UpdateKeys(menu);
        if (menu->isDecided == FALSE) {
            AppTaskMenu_UpdateTouch(menu);
        }
    } else {
        if ((u8)(menu->flashCount / (4 / menu->flashSpeed) % 2) == 0) {
            AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, TRUE);
        } else {
            AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, FALSE);
        }
        menu->flashCount++;
    }
    AppTaskMenu_PulseCursorColor(&menu->pulseAngle, &menu->pulseColor, menu->res->bg, menu->res->palette);
}

BOOL AppTaskMenu_IsFlashFinished(AppTaskMenu *menu) {
    if (menu->flashCount >= 16 / menu->flashSpeed) {
        return TRUE;
    }
    return FALSE;
}

u8 AppTaskMenu_GetCursorPosition(AppTaskMenu *menu) {
    return menu->cursorPos;
}

void AppTaskMenu_SetCursorActive(AppTaskMenu *menu, BOOL active) {
    AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, active);
}

BOOL AppTaskMenu_IsDecided(AppTaskMenu *menu) {
    return menu->isDecided;
}

static void AppTaskMenu_CreateWindows(AppTaskMenu *menu, AppTaskMenuResource *res) {
    u8 i;
    u8 x;
    u8 y;

    if (menu->init.positionType == APP_TASKMENU_POSITION_TOP_LEFT) {
        x = menu->init.x;
        y = menu->init.y;
    } else {
        x = menu->init.x - menu->init.width;
        y = menu->init.y - menu->init.height * menu->init.itemCount;
    }

    for (i = 0; i < menu->init.itemCount; i++) {
        menu->windows[i] = BmpWindow_CreateDynamic(menu->res->bg, x, y + i * menu->init.height, menu->init.width,
                                                   menu->init.height, menu->res->palette + 1, TRUE);
        AppTaskMenu_DrawFrame(menu->windows[i], res, menu->items[i].type);
        PrintQueue_PrintColor(res->queue, BmpWindow_GetBitmap(menu->windows[i]), TEXT_X, TEXT_Y, menu->items[i].str,
                              res->font, menu->items[i].color);
        BmpWindow_Transfer(menu->windows[i]);
    }
}

static void AppTaskMenu_SetWindowActive(BmpWindow *window, AppTaskMenuResource *res, BOOL active) {
    if (active == TRUE) {
        BmpWindow_SetPalette(window, res->palette);
    } else if (active == FALSE) {
        BmpWindow_SetPalette(window, res->palette + 1);
    }
    BmpWindow_FlushMap(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

static void AppTaskMenu_PulseCursorColor(u16 *angle, GXRgb *color, u8 bg, u8 palette) {
    fx16 t;
    u8 r;
    u8 g;
    u8 b;

    if (*angle + 0x400 >= 0x10000) {
        *angle = *angle - 0x10000 + 0x400;
    } else {
        *angle += 0x400;
    }

    t = (FX_CosIdx(*angle) + FX16_ONE) / 2;
    r = 5 + (t * 7 >> FX32_SHIFT);
    g = 10 + (t * 15 >> FX32_SHIFT);
    b = 13 + (t * 17 >> FX32_SHIFT);
    *color = GX_RGB(r, g, b);

    if (bg <= MAIN_BG_LAST) {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, palette * 0x20 + PULSE_COLOR_OFFSET, color,
                                           sizeof(GXRgb));
    } else {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, palette * 0x20 + PULSE_COLOR_OFFSET, color,
                                           sizeof(GXRgb));
    }
}

static void AppTaskMenuWindow_PulseColor(u16 *angle, GXRgb *color, u8 bg, u8 palette, GXRgb color1, GXRgb color2) {
    fx16 t;
    u8 r1 = (color1 & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
    u8 g1 = (color1 & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
    u8 b1 = (color1 & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
    u8 r2 = (color2 & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
    u8 g2 = (color2 & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
    u8 b2 = (color2 & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
    u8 r;
    u8 g;
    u8 b;

    if (*angle + 0x400 >= 0x10000) {
        *angle = *angle - 0x10000 + 0x400;
    } else {
        *angle += 0x400;
    }

    t = (FX_CosIdx(*angle) + FX16_ONE) / 2;
    r = r1 + ((r2 - r1) * t >> FX32_SHIFT);
    g = g1 + ((g2 - g1) * t >> FX32_SHIFT);
    b = b1 + ((b2 - b1) * t >> FX32_SHIFT);
    *color = GX_RGB(r, g, b);

    if (bg <= MAIN_BG_LAST) {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, palette * 0x20 + PULSE_COLOR_OFFSET, color,
                                           sizeof(GXRgb));
    } else {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, palette * 0x20 + PULSE_COLOR_OFFSET, color,
                                           sizeof(GXRgb));
    }
}

void AppTaskMenu_SetLocked(AppTaskMenu *menu, BOOL locked) {
    menu->isLocked = locked;
    if (locked == TRUE) {
        GCTX_HIDSetUsingTouch(TRUE);
        AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, FALSE);
    }
}

void AppTaskMenu_SetCursorPosition(AppTaskMenu *menu, u32 pos) {
    int i;

    menu->cursorPos = pos;
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        for (i = 0; i < menu->init.itemCount; i++) {
            if (i == pos) {
                AppTaskMenu_SetWindowActive(menu->windows[i], menu->res, TRUE);
            } else {
                AppTaskMenu_SetWindowActive(menu->windows[i], menu->res, FALSE);
            }
        }
    }
}

static void AppTaskMenu_UpdateKeys(AppTaskMenu *menu) {
    u32 pressed = GCTX_HIDGetPressedKeys();
    u32 typed = GCTX_HIDGetTypedKeys();
    u8 oldPosition;

    if (menu->isLocked == TRUE) {
        return;
    }

    // In touch mode the first key, other than B, only brings the cursor back
    if (GCTX_HIDIsUsingTouch() == TRUE && (pressed & PAD_BUTTON_B) == 0) {
        if (pressed & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_KEY_UP | PAD_KEY_DOWN)) {
            AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, TRUE);
            GCTX_HIDSetUsingTouch(FALSE);
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        return;
    }

    oldPosition = menu->cursorPos;
    if (typed & PAD_KEY_UP) {
        menu->cursorPos = oldPosition == 0 ? menu->init.itemCount - 1 : oldPosition - 1;
        menu->pulseAngle = 0;
        if (menu->init.itemCount > 1) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (typed & PAD_KEY_DOWN) {
        menu->cursorPos = oldPosition >= menu->init.itemCount - 1 ? 0 : oldPosition + 1;
        menu->pulseAngle = 0;
        if (menu->init.itemCount > 1) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
    } else if (pressed & PAD_BUTTON_A) {
        menu->isDecided = TRUE;
        if (menu->items[oldPosition].type == APP_TASKMENU_ITEM_RETURN) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
    } else if (pressed & PAD_BUTTON_B) {
        // B picks the last item
        menu->cursorPos = menu->init.itemCount - 1;
        menu->isDecided = TRUE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        GCTX_HIDSetUsingTouch(FALSE);
    }

    if (oldPosition != menu->cursorPos) {
        AppTaskMenu_SetWindowActive(menu->windows[oldPosition], menu->res, FALSE);
        AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, TRUE);
    }
}

static void AppTaskMenu_UpdateTouch(AppTaskMenu *menu) {
    u8 x;
    u8 y;
    u8 i;
    TouchRect rects[APP_TASKMENU_ITEM_MAX + 1];
    s32 hit;

    if (menu->init.positionType == APP_TASKMENU_POSITION_TOP_LEFT) {
        x = menu->init.x;
        y = menu->init.y;
    } else {
        x = menu->init.x - menu->init.width;
        y = menu->init.y - menu->init.height * menu->init.itemCount;
    }

    for (i = 0; i < menu->init.itemCount; i++) {
        rects[i].top = y * 8 + i * (menu->init.height * 8);
        rects[i].bottom = y * 8 + (i + 1) * (menu->init.height * 8);
        rects[i].left = x * 8;
        rects[i].right = (x + menu->init.width) * 8 - 1;
    }
    rects[i].top = TOUCH_RECT_END;

    hit = GFL_HIDGetTouchPressedRect(rects);
    if (hit != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
        AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, FALSE);
        menu->cursorPos = hit;
        menu->isDecided = TRUE;
        AppTaskMenu_SetWindowActive(menu->windows[menu->cursorPos], menu->res, TRUE);
        if (menu->items[menu->cursorPos].type == APP_TASKMENU_ITEM_RETURN) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        } else {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
    }
}

AppTaskMenuResource *AppTaskMenuResource_Create(u8 bg, u8 palette, Font *font, PrintQueue *queue, HeapID heapId) {
    AppTaskMenuResource *res = GFL_HeapAllocate(heapId, sizeof(AppTaskMenuResource), FALSE, "app_taskmenu.c", 716);
    u32 paletteType = PALTYPE_MAIN_BG;

    MI_CpuFill8(res, 0, sizeof(AppTaskMenuResource));
    res->bg = bg;
    res->palette = palette;
    res->font = font;
    res->queue = queue;
    if (bg > MAIN_BG_LAST) {
        paletteType = PALTYPE_SUB_BG;
    }

    res->characterFile = GFL_G2DIOReadBGNCGR(getUINarcIdx(), FRAME_CHAR_FILE, FALSE, &res->character, heapId);
    GFL_BGSystemLoadNCLRDefault(getUINarcIdx(), FRAME_PLTT_FILE, paletteType, palette * 0x20, 2 * 0x20, heapId);
    return res;
}

void AppTaskMenuResource_Free(AppTaskMenuResource *res) {
    GFL_HeapFree(res->characterFile);
    GFL_HeapFree(res);
}

AppTaskMenuWindow *AppTaskMenuWindow_Create(AppTaskMenuResource *res, const AppTaskMenuItem *item, u8 x, u8 y, u8 width,
                                            HeapID heapId) {
    return AppTaskMenuWindow_CreateEx(res, item, x, y, width, DEFAULT_HEIGHT, FALSE, FALSE, heapId);
}

AppTaskMenuWindow *AppTaskMenuWindow_CreateEx(AppTaskMenuResource *res, const AppTaskMenuItem *item, u8 x, u8 y,
                                              u8 width, u8 height, u32 fastFlash, BOOL centered, HeapID heapId) {
    AppTaskMenuWindow *win = AppTaskMenuWindow_CreateCore(res, item, x, y, width, height, fastFlash, centered, heapId);
    BmpWindow_Transfer(win->window);
    return win;
}

AppTaskMenuWindow *AppTaskMenuWindow_CreateExNoChar(AppTaskMenuResource *res, const AppTaskMenuItem *item, u8 x, u8 y,
                                                    u8 width, u8 height, u32 fastFlash, BOOL centered, HeapID heapId) {
    AppTaskMenuWindow *win = AppTaskMenuWindow_CreateCore(res, item, x, y, width, height, fastFlash, centered, heapId);
    BmpWindow_FlushMap(win->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win->window));
    return win;
}

static AppTaskMenuWindow *AppTaskMenuWindow_CreateCore(AppTaskMenuResource *res, const AppTaskMenuItem *item, u8 x,
                                                       u8 y, u8 width, u8 height, u32 fastFlash, BOOL centered,
                                                       HeapID heapId) {
    u8 textX = 2;
    AppTaskMenuWindow *win = GFL_HeapAllocate(heapId, sizeof(AppTaskMenuWindow), FALSE, "app_taskmenu.c", 829);

    MI_CpuFill8(win, 0, sizeof(AppTaskMenuWindow));
    win->res = res;
    win->isUpdatingText = TRUE;
    win->flashSpeed = fastFlash + 1;
    win->window = BmpWindow_CreateDynamic(res->bg, x, y, width, height, res->palette + 1, TRUE);
    AppTaskMenu_DrawFrame(win->window, res, item->type);
    if (centered == TRUE) {
        textX = (width * 8 - GFL_FontGetBlockWidth(item->str, res->font, 0) - 16) / 2;
    }
    PrintQueue_PrintColor(res->queue, BmpWindow_GetBitmap(win->window), textX + 8, TEXT_Y, item->str, res->font,
                          item->color);
    win->color1 = GX_RGB(5, 10, 13);
    win->color2 = GX_RGB(12, 25, 30);
    return win;
}

void AppTaskMenuWindow_Free(AppTaskMenuWindow *win) {
    BmpWindow_ClearScreen(win->window);
    AppTaskMenuWindow_FreeCore(win);
}

void AppTaskMenuWindow_FreeKeepScreen(AppTaskMenuWindow *win) {
    AppTaskMenuWindow_FreeCore(win);
}

static void AppTaskMenuWindow_FreeCore(AppTaskMenuWindow *win) {
    BmpWindow_Free(win->window);
    GFL_HeapFree(win);
}

void AppTaskMenuWindow_Update(AppTaskMenuWindow *win) {
    if (win->isUpdatingText) {
        if (PrintQueue_IsBitmapPending(win->res->queue, BmpWindow_GetBitmap(win->window)) == FALSE) {
            BmpWindow_Transfer(win->window);
            win->isUpdatingText = FALSE;
        }
    }
    if (win->isFlashing) {
        if ((u8)(win->flashCount / (4 / win->flashSpeed) % 2) == 0) {
            AppTaskMenu_SetWindowActive(win->window, win->res, TRUE);
        } else {
            AppTaskMenu_SetWindowActive(win->window, win->res, FALSE);
        }
        win->flashCount++;
    }
    AppTaskMenuWindow_PulseColor(&win->pulseAngle, &win->pulseColor, win->res->bg, win->res->palette, win->color1,
                                 win->color2);
}

void AppTaskMenuWindow_SetActive(AppTaskMenuWindow *win, BOOL active) {
    win->pulseAngle = 0;
    AppTaskMenu_SetWindowActive(win->window, win->res, active);
}

void AppTaskMenuWindow_SetFlashing(AppTaskMenuWindow *win, BOOL flashing) {
    win->isFlashing = flashing;
}

BOOL AppTaskMenuWindow_IsFlashing(AppTaskMenuWindow *win) {
    return win->isFlashing;
}

BOOL AppTaskMenuWindow_IsFlashFinished(AppTaskMenuWindow *win) {
    if (win->flashCount >= 16 / win->flashSpeed) {
        return TRUE;
    }
    return FALSE;
}

BOOL AppTaskMenuWindow_IsTouched(AppTaskMenuWindow *win) {
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y)) {
        u32 left = BmpWindow_GetPositionX(win->window) * 8;
        u32 top = BmpWindow_GetPositionY(win->window) * 8;
        u32 right = left + BmpWindow_GetSizeX(win->window) * 8;
        // BUG: The bottom is found from the width, so a button wider than it is tall can be touched below it
#ifdef BUGFIX
        u32 bottom = top + BmpWindow_GetSizeY(win->window) * 8;
#else
        u32 bottom = top + BmpWindow_GetSizeX(win->window) * 8;
#endif
        // Unsigned, so a point left of or above the button is out of range too
        if (x - left <= right - left && y - top <= bottom - top) {
            return TRUE;
        }
    }
    return FALSE;
}

void AppTaskMenuWindow_ResetFlash(AppTaskMenuWindow *win) {
    win->isFlashing = FALSE;
    win->flashCount = 0;
}

void AppTaskMenuWindow_SetPalette(AppTaskMenuWindow *win, AppTaskMenuResource *res, u16 palette, u16 color1,
                                  u16 color2) {
    res->palette = palette;
    win->color1 = color1;
    win->color2 = color2;
    BmpWindow_SetPalette(win->window, palette + 1);
    BmpWindow_FlushMap(win->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win->window));
}

static void AppTaskMenu_DrawFrame(BmpWindow *window, AppTaskMenuResource *res, u32 type) {
    u8 x;
    u8 y;
    u32 offset;
    u8 *pixels;
    u8 *tile;

    for (y = 0; y < BmpWindow_GetSizeY(window); y++) {
        for (x = 0; x < BmpWindow_GetSizeX(window); x++) {
            pixels = GFL_BitmapGetPixelData(BmpWindow_GetBitmap(window));
            offset = (x + BmpWindow_GetSizeX(window) * y) * FRAME_TILE_SIZE;

            if (y == 0 && x == 0) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_TOP_LEFT * FRAME_TILE_SIZE;
            } else if (y == 0 && x == BmpWindow_GetSizeX(window) - 1) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_TOP_RIGHT * FRAME_TILE_SIZE;
            } else if (y == 0) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_TOP * FRAME_TILE_SIZE;
            } else if (y == BmpWindow_GetSizeY(window) - 1 && x == 0) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_BOTTOM_LEFT * FRAME_TILE_SIZE;
            } else if (y == BmpWindow_GetSizeY(window) - 1 && x == BmpWindow_GetSizeX(window) - 1) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_BOTTOM_RIGHT * FRAME_TILE_SIZE;
            } else if (y == BmpWindow_GetSizeY(window) - 1) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_BOTTOM * FRAME_TILE_SIZE;
            } else if (type != 0 && x == BmpWindow_GetSizeX(window) - 3) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_ICON(type) * FRAME_TILE_SIZE;
            } else if (type != 0 && x == BmpWindow_GetSizeX(window) - 2) {
                tile = (u8 *)res->character->pRawData + (FRAME_TILE_ICON(type) + 1) * FRAME_TILE_SIZE;
            } else if (x == 0) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_LEFT * FRAME_TILE_SIZE;
            } else if (x == BmpWindow_GetSizeX(window) - 1) {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_RIGHT * FRAME_TILE_SIZE;
            } else {
                tile = (u8 *)res->character->pRawData + FRAME_TILE_CENTER * FRAME_TILE_SIZE;
            }
            MIi_CpuCopy32(tile, pixels + offset, FRAME_TILE_SIZE);
        }
    }
}

void AppTaskMenuWindow_ClearScreen(AppTaskMenuWindow *win) {
    BmpWindow_ClearScreen(win->window);
    GFL_BGSystemQueueScriptLoad(win->res->bg);
}

void AppTaskMenuWindow_FlushMap(AppTaskMenuWindow *win) {
    BmpWindow_FlushMap(win->window);
    GFL_BGSystemQueueScriptLoad(win->res->bg);
}

BOOL AppTaskMenuWindow_IsUpdatingText(AppTaskMenuWindow *win) {
    return win->isUpdatingText;
}
