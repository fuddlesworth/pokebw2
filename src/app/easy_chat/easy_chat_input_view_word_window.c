// The ROM names this file pmsiv_wordwin.c.
#include "app/easy_chat/easy_chat_input_view_word_window.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input.h"
#include "app/easy_chat/easy_chat_input_view.h"
#include "app/easy_chat/easy_chat_input_view_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

// The phrase input's word window: a category's words two to a row on BG2, drawn into a window that scrolls around
// as the list scrolls, with a cursor, a scroll bar and the number words as actors. The names are ours, guessed

// How many number words there are, shown as actors
#define WORD_WINDOW_NUMBER_COUNT 10
// How many words the window draws at a time, and its rows' height
#define WORD_WINDOW_DRAW_WORDS 16
#define WORD_WINDOW_LINE_HEIGHT 24

// The group of the number words
#define GROUP_NUMBERS 11

// The scroll bar's range
#define SCROLL_BAR_TOP 18
#define SCROLL_BAR_BOTTOM 149
#define SCROLL_BAR_HEIGHT 132

// The cursor's animations
enum {
    CURSOR_ANIM = 8,
    CURSOR_ANIM_DECIDE = 28,
};

struct EasyChatInputViewWordWindow {
    EasyChatInputView *vwk;
    const EasyChatInputWork *mwk;
    const EasyChatInputData *dwk;
    BmpWindow *win;
    // A word that crosses the bottom of the window is drawn here first
    BmpWindow *tmpWindow;
    CellActor *cursor;
    BOOL cursorVisible;
    CellActor *scrollBar;
    CellActor *numberActor[WORD_WINDOW_NUMBER_COUNT];
    StringBuf *str;
    EasyChatInputViewToolBlendWork blend;
    EasyChatInputViewToolScrollWork scroll;
    int seq;
    GXWndPlane savedOutside;
    int savedWindow;
    // Where the next words go in the window, and the first word drawn
    u32 y;
    u32 top;
    int *keyMode;
};

static void EasyChatInputViewWordWindow_SetupActors(EasyChatInputViewWordWindow *work);
static void EasyChatInputViewWordWindow_ClearScrollArea(EasyChatInputViewWordWindow *work, int vector);
static void EasyChatInputViewWordWindow_ResetScroll(EasyChatInputViewWordWindow *work);
static void EasyChatInputViewWordWindow_PrintWord(EasyChatInputViewWordWindow *work, unsigned int index, u32 y);

EasyChatInputViewWordWindow *EasyChatInputViewWordWindow_Create(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                                                const EasyChatInputData *dwk) {
    EasyChatInputViewWordWindow *work =
        GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT, sizeof(EasyChatInputViewWordWindow), FALSE, "pmsiv_wordwin.c", 154);

    work->vwk = vwk;
    work->mwk = mwk;
    work->dwk = dwk;
    work->str = GFL_StringBufCreate(32, HEAPID_EASY_CHAT_INPUT);
    work->win = BmpWindow_CreateDynamic(2, 3, 0, 26, 32, 13, TRUE);
    work->tmpWindow = BmpWindow_CreateDynamic(2, 0, 0, 12, 4, 13, TRUE);
    work->cursor = NULL;
    work->cursorVisible = FALSE;
    work->keyMode = EasyChatInput_GetKeyModePtr(work->mwk);
    return work;
}

void EasyChatInputViewWordWindow_Delete(EasyChatInputViewWordWindow *work) {
    if (work->cursor) {
        CellActor_Delete(work->cursor);
    }
    if (work->scrollBar) {
        CellActor_Delete(work->scrollBar);
    }
    if (work->str) {
        GFL_StringBufFree(work->str);
    }
    BmpWindow_Free(work->tmpWindow);
    BmpWindow_Free(work->win);
    GFL_HeapFree(work);
}

void EasyChatInputViewWordWindow_SetupGraphicDatas(EasyChatInputViewWordWindow *work) {
    GFL_BGSystemClearCharCore(2, 0x20, 0, HEAPID_EASY_CHAT_INPUT);
    GFL_BGSystemFillScriptArea(2, 0, 0, 0, 32, 32, 13);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->win), 0);
    BmpWindow_FlushMap(work->win);
    BmpWindow_FlushChar(work->win);
    GFL_BGSystemLoadScript(2);
    EasyChatInputViewWordWindow_SetupActors(work);
    GFL_BGSystemSetBGEnabled(2, FALSE);
}

static void EasyChatInputViewWordWindow_SetupActors(EasyChatInputViewWordWindow *work) {
    EasyChatInputViewObjResource res;
    EasyChatInputViewObjResource numberResource;
    int i;

    EasyChatInputView_GetObjResource(work->vwk, &res, 0, 0);
    work->cursor = EasyChatInputView_AddActor(work->vwk, &res, 62, 24, 4, NNS_G2D_VRAM_TYPE_2DMAIN);
    CellActor_SetSequence(work->cursor, CURSOR_ANIM);
    CellActor_SetVisible(work->cursor, FALSE);
    work->scrollBar = EasyChatInputView_AddActor(work->vwk, &res, 244, SCROLL_BAR_TOP, 5, NNS_G2D_VRAM_TYPE_2DMAIN);
    CellActor_SetSequence(work->scrollBar, 18);
    CellActor_SetVisible(work->scrollBar, FALSE);
    for (i = 0; i < WORD_WINDOW_NUMBER_COUNT; i++) {
        EasyChatInputView_GetObjResource2(work->vwk, &numberResource, 0);
        work->numberActor[i] =
            EasyChatInputView_AddActor(work->vwk, &numberResource, 0, 0, 0, NNS_G2D_VRAM_TYPE_2DMAIN);
        CellActor_SetSequence(work->numberActor[i], i);
        CellActor_SetVisible(work->numberActor[i], FALSE);
        CellActor_SetBgPriority(work->numberActor[i], 1);
    }
}

void EasyChatInputViewWordWindow_SetupWords(EasyChatInputViewWordWindow *work) {
    u32 count, y, i;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->win), 0);
    EasyChatInputViewWordWindow_ResetScroll(work);
    count = EasyChatInput_GetCategoryWordMax(work->mwk);
    if (count > WORD_WINDOW_DRAW_WORDS) {
        count = WORD_WINDOW_DRAW_WORDS;
    }
    y = work->y;
    for (i = 0; i < count; i++) {
        EasyChatInputViewWordWindow_PrintWord(work, i, y);
        if (i & 1) {
            y += WORD_WINDOW_LINE_HEIGHT;
        }
    }
    BmpWindow_FlushChar(work->win);
}

void EasyChatInputViewWordWindow_RedrawWords(EasyChatInputViewWordWindow *work, u32 top) {
    u32 count, y, i;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->win), 0);
    EasyChatInputViewWordWindow_ResetScroll(work);
    work->top = top * 2;
    count = EasyChatInput_GetCategoryWordMax(work->mwk);
    if (count > WORD_WINDOW_DRAW_WORDS) {
        count = WORD_WINDOW_DRAW_WORDS;
    }
    y = work->y;
    for (i = 0; i < count; i++) {
        EasyChatInputViewWordWindow_PrintWord(work, work->top + i, y);
        if (i & 1) {
            y += WORD_WINDOW_LINE_HEIGHT;
        }
    }
    BmpWindow_FlushChar(work->win);
}

void EasyChatInputViewWordWindow_StartFadeIn(EasyChatInputViewWordWindow *work) {
    EasyChatInputView_SetLowerScreen(work->vwk, TRUE);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, 0x3f, 0, 16);
    GFL_BGSystemSetBGEnabled(2, TRUE);
    G2_SetWnd1InsidePlane(GX_PLANEMASK_ALL, TRUE);
    work->savedOutside = G2_GetWndOutsidePlane();
    work->savedWindow = GX_GetVisibleWnd();
    G2_SetWndOutsidePlane(GX_PLANEMASK_ALL & ~GX_PLANEMASK_BG2, TRUE);
    G2_SetWnd1Position(0, 0, 255, 168);
    GX_SetVisibleWnd(GX_WNDMASK_W1);
    work->seq = 0;
    EasyChatInputViewTool_SetupBlendWork(&work->blend, GX_BLEND_PLANEMASK_BG2, 0x3f, 0, EASY_CHAT_INPUT_VIEW_BLEND_MAX,
                                         12);
}

BOOL EasyChatInputViewWordWindow_WaitFadeIn(EasyChatInputViewWordWindow *work) {
    if (work->seq == 0) {
        if (EasyChatInputViewTool_WaitBlend(&work->blend)) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

void EasyChatInputViewWordWindow_StartFadeOut(EasyChatInputViewWordWindow *work) {
    work->seq = 0;
    EasyChatInputViewTool_SetupBlendWork(&work->blend, GX_BLEND_PLANEMASK_BG2, 0x3f, EASY_CHAT_INPUT_VIEW_BLEND_MAX, 0,
                                         12);
}

BOOL EasyChatInputViewWordWindow_WaitFadeOut(EasyChatInputViewWordWindow *work) {
    int i;

    if (work->seq == 0) {
        if (EasyChatInputViewTool_WaitBlend(&work->blend)) {
            for (i = 0; i < WORD_WINDOW_NUMBER_COUNT; i++) {
                CellActor_SetVisible(work->numberActor[i], FALSE);
            }
            GFL_BGSystemSetBGEnabled(2, FALSE);
            G2_SetWndOutsidePlane(work->savedOutside.planeMask, work->savedOutside.effect);
            GX_SetVisibleWnd(work->savedWindow);
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewWordWindow_VisibleCursor(EasyChatInputViewWordWindow *work, BOOL visible) {
    if (visible) {
        if (*work->keyMode == KEY_MODE_KEY) {
            CellActor_SetVisible(work->cursor, TRUE);
        } else {
            CellActor_SetVisible(work->cursor, FALSE);
        }
        CellActor_SetVisible(work->scrollBar, EasyChatInput_GetCategoryWordMax(work->mwk) > 14 ? TRUE : FALSE);
    } else {
        CellActor_SetVisible(work->cursor, visible);
        CellActor_SetVisible(work->scrollBar, FALSE);
    }
}

void EasyChatInputViewWordWindow_MoveCursor(EasyChatInputViewWordWindow *work, u32 pos) {
    CellActorPosition actorPosition;

    if (pos != -1) {
        actorPosition.x = (pos & 1) * 112 + 62;
        actorPosition.y = (pos / 2 + 1) * WORD_WINDOW_LINE_HEIGHT;
        CellActor_SetSurfacePosition(work->cursor, &actorPosition, CELL_ACTOR_SURFACE_MAIN);
        CellActor_SetSequence(work->cursor, CURSOR_ANIM);
    }
}

void EasyChatInputViewWordWindow_StartScroll(EasyChatInputViewWordWindow *work, int vector) {
    int count, i;
    u8 y;
    u8 newY;
    u32 newTop;
    u32 start;
    int dy;

    EasyChatInputViewWordWindow_ClearScrollArea(work, vector);
    count = vector * 2;
    start = work->top;
    newTop = start + count;
    dy = vector * WORD_WINDOW_LINE_HEIGHT;
    newY = work->y + dy;
    if (vector < 0) {
        start = newTop;
        y = newY;
        count = -count;
        vector = -vector;
    } else {
        y = work->y + 192;
        start += WORD_WINDOW_DRAW_WORDS;
        if (count + start > EasyChatInput_GetCategoryWordMax(work->mwk)) {
            count--;
        }
    }
    for (i = 0; i < count; i++) {
        EasyChatInputViewWordWindow_PrintWord(work, start + i, y);
        if (i & 1) {
            y += WORD_WINDOW_LINE_HEIGHT;
        }
    }
    work->y = newY;
    work->top = newTop;
    BmpWindow_FlushChar(work->win);
    BmpWindow_FlushMap(work->win);
    EasyChatInputViewTool_SetupScrollWork(&work->scroll, 2, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, dy, vector);
}

BOOL EasyChatInputViewWordWindow_WaitScroll(EasyChatInputViewWordWindow *work) {
    u16 top, scrollMax;

    if (EasyChatInputViewTool_WaitScroll(&work->scroll)) {
        EasyChatInput_GetWordWindowScroll(work->mwk, &top, &scrollMax);
        EasyChatInputViewWordWindow_SetScrollBar(work, top, scrollMax);
        return TRUE;
    }
    return FALSE;
}

BOOL EasyChatInputViewWordWindow_GetScrollBarPosition(EasyChatInputViewWordWindow *work, CellActorPosition *pos) {
    BOOL visible = CellActor_IsVisible(work->scrollBar);

    CellActor_GetSurfacePosition(work->scrollBar, pos, CELL_ACTOR_SURFACE_MAIN);
    return visible;
}

void EasyChatInputViewWordWindow_SetScrollBar(EasyChatInputViewWordWindow *work, u32 top, u32 scrollMax) {
    CellActorPosition pos;

    pos.x = 244;
    if (top == 0) {
        pos.y = SCROLL_BAR_TOP;
    } else if (top == scrollMax) {
        pos.y = SCROLL_BAR_BOTTOM;
    } else if (scrollMax != 0) {
        s16 start = top * SCROLL_BAR_HEIGHT / (scrollMax + 1) + SCROLL_BAR_TOP;
        s16 end = (top + 1) * SCROLL_BAR_HEIGHT / (scrollMax + 1) + SCROLL_BAR_TOP - 1;

        pos.y = (start + end) / 2;
        if (pos.y < SCROLL_BAR_TOP) {
            pos.y = SCROLL_BAR_TOP;
        } else if (pos.y > SCROLL_BAR_BOTTOM) {
            pos.y = SCROLL_BAR_BOTTOM;
        }
    } else {
        pos.y = SCROLL_BAR_TOP;
    }
    CellActor_SetSurfacePosition(work->scrollBar, &pos, CELL_ACTOR_SURFACE_MAIN);
}

void EasyChatInputViewWordWindow_SetScrollBarY(EasyChatInputViewWordWindow *work, u32 y) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(work->scrollBar, &pos, CELL_ACTOR_SURFACE_MAIN);
    pos.y = y;
    if (pos.y < SCROLL_BAR_TOP) {
        pos.y = SCROLL_BAR_TOP;
    }
    if (pos.y > SCROLL_BAR_BOTTOM) {
        pos.y = SCROLL_BAR_BOTTOM;
    }
    CellActor_SetSurfacePosition(work->scrollBar, &pos, CELL_ACTOR_SURFACE_MAIN);
}

u32 EasyChatInputViewWordWindow_GetScrollBarLine(EasyChatInputViewWordWindow *work, u32 scrollMax) {
    CellActorPosition pos;
    u32 line;
    s16 y, i;

    EasyChatInputViewWordWindow_GetScrollBarPosition(work, &pos);
    if (scrollMax != 0) {
        y = pos.y;
        if (y == SCROLL_BAR_TOP) {
            line = 0;
        } else if (y == SCROLL_BAR_BOTTOM) {
            line = scrollMax;
        } else {
            for (i = 0; i <= scrollMax; i++) {
                s16 start = i * SCROLL_BAR_HEIGHT / (scrollMax + 1) + SCROLL_BAR_TOP;
                s16 end = (i + 1) * SCROLL_BAR_HEIGHT / (scrollMax + 1) + SCROLL_BAR_TOP - 1;

                if (start > end) {
                    end = start;
                }
                if (start <= y && y <= end) {
                    line = i;
                    break;
                }
            }
        }
    } else {
        line = 0;
    }
    return line;
}

static void EasyChatInputViewWordWindow_ClearScrollArea(EasyChatInputViewWordWindow *work, int vector) {
    int start, end;

    if (vector > 0) {
        start = (work->y + 192) & 0xff;
        end = (start + vector * WORD_WINDOW_LINE_HEIGHT) & 0xff;
    } else {
        end = work->y;
        start = (end + vector * WORD_WINDOW_LINE_HEIGHT) & 0xff;
    }
    if (start < end) {
        GFL_BitmapFillArea(BmpWindow_GetBitmap(work->win), 0, start, 208, end - start, 0);
    } else {
        GFL_BitmapFillArea(BmpWindow_GetBitmap(work->win), 0, start, 208, 256 - start, 0);
        GFL_BitmapFillArea(BmpWindow_GetBitmap(work->win), 0, 0, 208, end, 0);
    }
}

static void EasyChatInputViewWordWindow_ResetScroll(EasyChatInputViewWordWindow *work) {
    work->y = 0;
    work->top = 0;
    GFL_BGSystemMoveBG(2, BG_MOVE_SET_Y, 8);
}

static void EasyChatInputViewWordWindow_PrintWord(EasyChatInputViewWordWindow *work, unsigned int index, u32 y) {
    Font *font = EasyChatInputView_GetFont(work->vwk);
    int height;
    u32 x;

    if (index < 2 || index >= EasyChatInput_GetCategoryWordMax(work->mwk)) {
        return;
    }
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP &&
        EasyChatInput_GetCategoryCursorPosition(work->mwk) == GROUP_NUMBERS) {
        CellActorPosition pos;

        pos.x = ((index - 2) & 1) * 112 + 24;
        pos.y = y - 8;
        CellActor_SetPosition(work->numberActor[index - 2], &pos);
        CellActor_SetVisible(work->numberActor[index - 2], TRUE);
        return;
    }
    EasyChatInput_GetCategoryWord(work->mwk, index - 2, work->str);
    GFL_TextRndResetColorIndexLUT();
    if (y <= 240) {
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->win), ((index - 2) & 1) * 112, y, work->str, font);
        return;
    }
    height = 256 - y;
    GFL_BitmapFill(BmpWindow_GetBitmap(work->tmpWindow), 0);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(work->tmpWindow), 0, 0, work->str, font);
    x = ((index - 2) & 1) * 112;
    GFL_BitmapCopyArea(BmpWindow_GetBitmap(work->tmpWindow), BmpWindow_GetBitmap(work->win), 0, 0, x, y, 96, height,
                       0xffff);
    GFL_BitmapCopyArea(BmpWindow_GetBitmap(work->tmpWindow), BmpWindow_GetBitmap(work->win), 0, height, x, 0, 96,
                       16 - height, 0xffff);
}

void EasyChatInputViewWordWindow_StartCursorDecide(EasyChatInputViewWordWindow *work, u32 pos) {
    CellActorPosition actorPosition;

    work->cursorVisible = CellActor_IsVisible(work->cursor);
    CellActor_SetVisible(work->cursor, TRUE);
    if (pos != -1) {
        actorPosition.x = (pos & 1) * 112 + 62;
        actorPosition.y = (pos / 2 + 1) * WORD_WINDOW_LINE_HEIGHT;
        CellActor_SetSurfacePosition(work->cursor, &actorPosition, CELL_ACTOR_SURFACE_MAIN);
        CellActor_SetSequence(work->cursor, CURSOR_ANIM_DECIDE);
    }
}

BOOL EasyChatInputViewWordWindow_WaitCursorDecide(EasyChatInputViewWordWindow *work) {
    if (CellActor_GetSequence(work->cursor) != CURSOR_ANIM_DECIDE) {
        return TRUE;
    }
    if (!CellActor_IsAnimActive(work->cursor)) {
        CellActor_SetVisible(work->cursor, work->cursorVisible);
        CellActor_SetSequence(work->cursor, CURSOR_ANIM);
        work->cursorVisible = FALSE;
        return TRUE;
    }
    return FALSE;
}
