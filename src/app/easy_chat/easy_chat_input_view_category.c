// The ROM names this file pmsiv_category.c.
#include "app/easy_chat/easy_chat_input_view_category.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input.h"
#include "app/easy_chat/easy_chat_input_data.h"
#include "app/easy_chat/easy_chat_input_initial_data.h"
#include "app/easy_chat/easy_chat_input_view.h"
#include "app/easy_chat/easy_chat_input_view_menu.h"
#include "app/easy_chat/easy_chat_input_view_tool.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"

// The phrase input's categories: the buttons of the word groups, three to a row, or of the initials, on BG1, the
// letters the player types for the search and the words it finds on BG6, and the cursor over them. The names are
// ours, guessed

// The message file of the groups' names
#define EASY_CHAT_INPUT_VIEW_CATEGORY_MESSAGE_FILE TEXT_BANK_PMS_CATEGORIES
// The name shown for a group with no word unlocked
#define EASY_CHAT_INPUT_VIEW_CATEGORY_MESSAGE_EMPTY 13

// The cursor's animations
enum {
    CURSOR_ANIM_GROUP = 4,
    CURSOR_ANIM_INITIAL = 6,
    CURSOR_ANIM_BUTTON = 16,
    CURSOR_ANIM_INITIAL_DECIDE = 30,
    CURSOR_ANIM_GROUP_DECIDE,
};

// How many results the list shows
#define EASY_CHAT_INPUT_VIEW_CATEGORY_RESULT_MAX 22

struct PMSIVCategory {
    PMSInputView *vwk;
    const PMSInputWork *mwk;
    const PMSInputData *dwk;
    // Zeroed in Create, never read
    u32 paddingC;
    int seq;
    // Zeroed in Create, never read
    u32 padding14;
    EasyChatInputViewToolBlendWork blend;
    EasyChatInputViewToolScrollWork scroll;
    CellActor *cursor;
    // Whether the cursor was shown before its animation of a category chosen
    BOOL cursorVisible;
    int *keyMode;
    BmpWin *groupWindow[EASY_CHAT_INPUT_CATEGORY_COUNT];
    BmpWin *initialWindow;
    BmpWin *searchWindow;
    BmpWin *resultWindow;
    PrintWindow resultPrint;
};

static u32 EasyChatInputViewCategory_SetupGroupWindow(PMSIVCategory *wk, u32 charPosition);
static u32 EasyChatInputViewCategory_SetupInitialWindow(PMSIVCategory *wk, u32 charPosition);
static u32 EasyChatInputViewCategory_SetupSearchWindow(PMSIVCategory *wk, u32 charPosition);
static void EasyChatInputViewCategory_SetupResultWindow(PMSIVCategory *wk);
static void EasyChatInputViewCategory_SetupActor(PMSIVCategory *wk);
static void EasyChatInputViewCategory_HideResultList(PMSIVCategory *wk);
static void EasyChatInputViewCategory_ShowResultList(PMSIVCategory *wk, u32 count);

const u32 EASY_CHAT_INPUT_VIEW_CATEGORY_UNK_7198[3] = { 0x1f, 0x3f, 0x3f };

// The message of each group's name
static const u8 sEasyChatInputViewCategoryGroupMsgs[EASY_CHAT_INPUT_CATEGORY_COUNT] = { 0,  1, 2, 3, 11, 5,
                                                                                        12, 6, 7, 8, 10, 9 };

PMSIVCategory *EasyChatInputViewCategory_Create(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk) {
    PMSIVCategory *wk = GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT, sizeof(PMSIVCategory), FALSE, "pmsiv_category.c", 222);

    wk->vwk = vwk;
    wk->mwk = mwk;
    wk->dwk = dwk;
    wk->paddingC = 0;
    wk->padding14 = 0;
    wk->cursor = NULL;
    wk->cursorVisible = FALSE;
    wk->keyMode = EasyChatInput_GetKeyModePtr(mwk);
    return wk;
}

void EasyChatInputViewCategory_Delete(PMSIVCategory *wk) {
    u8 i;

    if (wk->cursor) {
        CellActor_Delete(wk->cursor);
    }
    for (i = 0; i < EASY_CHAT_INPUT_CATEGORY_COUNT; i++) {
        if (wk->groupWindow[i]) {
            BmpWindow_Free(wk->groupWindow[i]);
        }
    }
    if (wk->initialWindow) {
        BmpWindow_Free(wk->initialWindow);
    }
    if (wk->searchWindow) {
        BmpWindow_Free(wk->searchWindow);
    }
    if (wk->resultWindow) {
        BmpWindow_Free(wk->resultWindow);
    }
    GFL_HeapFree(wk);
}

void EasyChatInputViewCategory_SetupGraphicDatas(PMSIVCategory *wk, ArcTool *arc) {
    u32 charPosition;

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 27, 1, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    charPosition = GFL_BGSystemLoadArcNCGRStatic(arc, 15, 1, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    charPosition = EasyChatInputViewCategory_SetupGroupWindow(wk, charPosition / 0x20);
    charPosition = EasyChatInputViewCategory_SetupInitialWindow(wk, charPosition);
    charPosition = EasyChatInputViewCategory_SetupSearchWindow(wk, charPosition);
    EasyChatInputViewCategory_SetupResultWindow(wk);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, -4);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, 16);
    EasyChatInputViewCategory_SetupActor(wk);
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, -10);
    G2_SetWnd0InsidePlane(GX_PLANEMASK_ALL, TRUE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_ALL & ~GX_PLANEMASK_BG1, TRUE);
    G2_SetWnd0Position(0, 0, 255, 168);
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    GFL_BGSystemLoadScript(1);
}

static u32 EasyChatInputViewCategory_SetupGroupWindow(PMSIVCategory *wk, u32 charPosition) {
    int i;
    int x, y;
    MsgData *msgData;
    Font *font;

    font = EasyChatInputView_GetFont(wk->vwk);
    msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, EASY_CHAT_INPUT_VIEW_CATEGORY_MESSAGE_FILE,
                                        HEAPID_EASY_CHAT_INPUT);
    x = 1;
    y = 9;

    for (i = 0; i < EASY_CHAT_INPUT_CATEGORY_COUNT; i++) {
        BmpWin *win;
        StrBuf *str;
        u32 width;

        if (i != 0 && i % 3 == 0) {
            x = 1;
            y += 3;
        }
        if (EasyChatInputData_GetCategoryWordCount(wk->dwk, i)) {
            str = GFL_MessageDataLoadStringBufferNew(msgData, sEasyChatInputViewCategoryGroupMsgs[i]);
            GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(msgData, EASY_CHAT_INPUT_VIEW_CATEGORY_MESSAGE_EMPTY);
            GFL_TextRndUpdateColorIndexLUT(3, 4, 15);
        }
        win = BmpWindow_CreateDynamic(1, x, y, 9, 2, 12, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
        width = 72 - GFL_FontGetBlockWidth(str, font, 0);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), width / 2, 0, str, font);
        BmpWindow_FlushMap(win);
        BmpWindow_FlushChar(win);
        GFL_StringBufFree(str);
        wk->groupWindow[i] = win;
        charPosition += 9 * 2;
        x += 10;
    }
    GFL_MessageDataFree(msgData);
    return charPosition;
}

static u32 EasyChatInputViewCategory_SetupInitialWindow(PMSIVCategory *wk, u32 charPosition) {
    u32 count;
    Font *font = EasyChatInputView_GetFont(wk->vwk);
    BmpWin *win = BmpWindow_CreateDynamic(1, 1, 8, 30, 14, 12, TRUE);
    StrBuf *str = GFL_StringBufCreate(4, HEAPID_EASY_CHAT_INPUT);
    u32 i;
    u32 x, y;

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
    count = EasyChatInputInitial_GetCount();
    for (i = 0; i < count; i++) {
        EasyChatInputInitial_GetString(i, str);
        EasyChatInputInitial_GetPosition(i, &x, &y);
        GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), x + 5, y, str, font);
    }
    BmpWindow_FlushChar(win);
    GFL_StringBufFree(str);
    wk->initialWindow = win;
    return charPosition + 30 * 14;
}

static u32 EasyChatInputViewCategory_SetupSearchWindow(PMSIVCategory *wk, u32 charPosition) {
    BmpWin *win = BmpWindow_CreateDynamic(1, 10, 3, 11, 2, 12, TRUE);

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 1);
    BmpWindow_FlushChar(win);
    wk->searchWindow = win;
    return charPosition + 11 * 2;
}

static void EasyChatInputViewCategory_SetupResultWindow(PMSIVCategory *wk) {
    BmpWin *win = BmpWindow_CreateDynamic(6, 1, 1, 30, 22, 0, TRUE);

    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(6);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, -192);
    wk->resultWindow = win;
}

static void EasyChatInputViewCategory_SetupActor(PMSIVCategory *wk) {
    EasyChatInputViewObjResource res;

    EasyChatInputView_GetObjResource(wk->vwk, &res, 0, 0);
    wk->cursor = EasyChatInputView_AddActor(wk->vwk, &res, 48, 64, 3, NNS_G2D_VRAM_TYPE_2DMAIN);
    CellActor_SetSequence(wk->cursor, CURSOR_ANIM_GROUP);
    CellActor_SetVisible(wk->cursor, FALSE);
}

void EasyChatInputViewCategory_VisibleCursor(PMSIVCategory *wk, BOOL visible) {
    if (visible) {
        if (*wk->keyMode == KEY_MODE_KEY) {
            CellActor_SetVisible(wk->cursor, TRUE);
            if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
                CellActor_SetSequence(wk->cursor, CURSOR_ANIM_GROUP);
            } else {
                CellActor_SetSequence(wk->cursor, CURSOR_ANIM_INITIAL);
            }
        } else {
            CellActor_SetVisible(wk->cursor, FALSE);
        }
    } else {
        CellActor_SetVisible(wk->cursor, FALSE);
    }
}

void EasyChatInputViewCategory_MoveCursor(PMSIVCategory *wk, u32 pos) {
    CellActorPosition actorPosition = EASY_CHAT_INPUT_VIEW_CURSOR_HIDE_POSITION;
    u32 anim;

    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP &&
        pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
        actorPosition.x = (pos % 3) * 80 + 48;
        actorPosition.y = (pos / 3) * 24 + 64;
        anim = CURSOR_ANIM_GROUP;
    } else {
        PMSIVMenu *menu = EasyChatInputView_GetMenu(wk->vwk);

        anim = CURSOR_ANIM_BUTTON;
        if (pos == EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_0) {
            if (*wk->keyMode == KEY_MODE_KEY) {
                EasyChatInputViewMenu_SetCursor(menu, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT, TRUE);
            } else {
                EasyChatInputViewMenu_SetCursor(menu, 0, FALSE);
            }
        } else if (pos == EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_1) {
            if (*wk->keyMode == KEY_MODE_KEY) {
                EasyChatInputViewMenu_SetCursor(menu, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE, TRUE);
            } else {
                EasyChatInputViewMenu_SetCursor(menu, 0, FALSE);
            }
        } else if (pos == EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
            if (*wk->keyMode == KEY_MODE_KEY) {
                EasyChatInputViewMenu_SetCursor(menu, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK, TRUE);
            } else {
                EasyChatInputViewMenu_SetCursor(menu, 0, FALSE);
            }
        } else {
            u32 x, y;

            EasyChatInputViewMenu_SetCursor(menu, 0, FALSE);
            EasyChatInputInitial_GetPosition(pos, &x, &y);
            actorPosition.x = x + 18;
            actorPosition.y = y + 56;
            anim = CURSOR_ANIM_INITIAL;
        }
    }
    CellActor_SetSurfacePosition(wk->cursor, &actorPosition, CELL_ACTOR_SURFACE_MAIN);
    CellActor_SetSequence(wk->cursor, anim);
}

void EasyChatInputViewCategory_StartEnableBG(PMSIVCategory *wk) {
    wk->seq = 0;
    EasyChatInputViewTool_SetupBrightWork(&wk->blend, GX_BLEND_PLANEMASK_BG1, -10, 0, 16);
}

BOOL EasyChatInputViewCategory_WaitEnableBG(PMSIVCategory *wk) {
    if (wk->seq == 0 && EasyChatInputViewTool_WaitBright(&wk->blend)) {
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewCategory_StartDisableBG(PMSIVCategory *wk) {
    wk->seq = 0;
    EasyChatInputViewTool_SetupScrollWork(&wk->scroll, 1, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, 0, 6);
}

enum {
    STEP_SCROLL,
    STEP_BRIGHT,
};

BOOL EasyChatInputViewCategory_WaitDisableBG(PMSIVCategory *wk) {
    switch (wk->seq) {
    case STEP_SCROLL:
        if (EasyChatInputViewTool_WaitScroll(&wk->scroll)) {
            EasyChatInputViewTool_SetupBrightWork(&wk->blend, GX_BLEND_PLANEMASK_BG1, 0, -10, 16);
            wk->seq++;
        }
        break;
    case STEP_BRIGHT:
        return EasyChatInputViewTool_WaitBright(&wk->blend);
    }
    return FALSE;
}

void EasyChatInputViewCategory_SetDisableBG(PMSIVCategory *wk) {
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, 16);
}

void EasyChatInputViewCategory_StartBrightDown(PMSIVCategory *wk) {
    EasyChatInputViewTool_SetupBrightWork(&wk->blend, GX_BLEND_PLANEMASK_BG1, 0, -10, 16);
}

BOOL EasyChatInputViewCategory_WaitBrightDown(PMSIVCategory *wk) {
    return EasyChatInputViewTool_WaitBright(&wk->blend);
}

void EasyChatInputViewCategory_StartFadeOut(PMSIVCategory *wk) {
    EasyChatInputViewTool_SetupBlendWork(&wk->blend, GX_BLEND_PLANEMASK_BG1, 0x3f, EASY_CHAT_INPUT_VIEW_BLEND_MAX, 0,
                                         12);
}

BOOL EasyChatInputViewCategory_WaitFadeOut(PMSIVCategory *wk) {
    if (EasyChatInputViewTool_WaitBlend(&wk->blend)) {
        GFL_BGSystemSetBGEnabled(1, FALSE);
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewCategory_StartFadeIn(PMSIVCategory *wk) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, 0x3f, 0, 16);
    GFL_BGSystemSetBGEnabled(1, TRUE);
    EasyChatInputViewTool_SetupBlendWork(&wk->blend, GX_BLEND_PLANEMASK_BG1, 0x3f, 0, EASY_CHAT_INPUT_VIEW_BLEND_MAX,
                                         12);
}

BOOL EasyChatInputViewCategory_WaitFadeIn(PMSIVCategory *wk) {
    return EasyChatInputViewTool_WaitBlend(&wk->blend);
}

void EasyChatInputViewCategory_ChangeModeBG(PMSIVCategory *wk) {
    int x;

    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        x = -4;
    } else {
        x = 0;
    }
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_X, x);
}

void EasyChatInputViewCategory_ChangeModeScreen(PMSIVCategory *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, HEAPID_EASY_CHAT_INPUT);

    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        int i;

        GFL_G2DIOLoadNSCRAsync(arc, 27, 1, 0, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
        for (i = 0; i < EASY_CHAT_INPUT_CATEGORY_COUNT; i++) {
            BmpWindow_FlushMap(wk->groupWindow[i]);
        }
    } else {
        GFL_G2DIOLoadNSCRAsync(arc, 26, 1, 0, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
        BmpWindow_FlushMap(wk->initialWindow);
        BmpWindow_FlushMap(wk->searchWindow);
    }
    GFL_ArcToolFree(arc);
    GFL_BGSystemQueueScriptLoad(1);
}

BOOL EasyChatInputViewCategory_WaitModeChange(PMSIVCategory *wk) {
    return TRUE;
}

void EasyChatInputViewCategory_PrintSearchInput(PMSIVCategory *wk) {
    Font *font = EasyChatInputView_GetFont(wk->vwk);
    BmpWin *win = wk->searchWindow;
    StrBuf *str = GFL_StringBufCreate(14, HEAPID_EASY_CHAT_INPUT);

    EasyChatInput_GetSearchInputString(wk->mwk, str);
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 1);
    GFL_TextRndUpdateColorIndexLUT(15, 14, 1);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, str, font);
    GFL_StringBufFree(str);
    BmpWindow_FlushMap(win);
    BmpWindow_FlushChar(win);
    GFL_BGSystemQueueScriptLoad(1);
}

void EasyChatInputViewCategory_StartResultList(PMSIVCategory *wk, BOOL show) {
    u32 count = EasyChatInput_GetSearchResultCount(wk->mwk);

    if (count > EASY_CHAT_INPUT_VIEW_CATEGORY_RESULT_MAX) {
        count = EASY_CHAT_INPUT_VIEW_CATEGORY_RESULT_MAX;
    }
    if (show) {
        EasyChatInputViewCategory_ShowResultList(wk, count);
    } else {
        EasyChatInputViewCategory_HideResultList(wk);
    }
}

static void EasyChatInputViewCategory_HideResultList(PMSIVCategory *wk) {
    int y = -192 - GFL_BGSystemGetBGOffsetY(6);

    EasyChatInputViewTool_SetupScrollWork(&wk->scroll, 6, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, y, 8);
}

static void EasyChatInputViewCategory_ShowResultList(PMSIVCategory *wk, u32 count) {
    PrintQueue *queue = EasyChatInputView_GetPrintQueue(wk->vwk);
    Font *font = EasyChatInputView_GetFont(wk->vwk);
    StrBuf *str = GFL_StringBufCreate(15, HEAPID_EASY_CHAT_INPUT);
    int i;
    int height, offset;

    GFL_BitmapFill(BmpWindow_GetBitmap(wk->resultWindow), 15);
    PrintWindow_Init(&wk->resultPrint, wk->resultWindow);
    for (i = 0; i < count; i++) {
        int x;

        if (i % 2 == 0) {
            x = 8;
        } else {
            x = 128;
        }
        EasyChatInput_GetSearchResultString(wk->mwk, i, str);
        PrintWindow_Print(&wk->resultPrint, queue, x, (i / 2) * 16, str, font, PRINT_COLOR(1, 2, 15));
    }
    GFL_StringBufFree(str);
    offset = GFL_BGSystemGetBGOffsetY(6) + 192;
    height = ((count + 1) / 2) * 16 + 8;
    if (height > 192) {
        height = 192;
    } else if (height < 48) {
        height = 48;
    }
    EasyChatInputViewTool_SetupScrollWork(&wk->scroll, 6, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, height - offset, 8);
    BmpWindow_FlushMap(wk->resultWindow);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_BGSystemSetBGEnabled(6, TRUE);
}

BOOL EasyChatInputViewCategory_WaitResultList(PMSIVCategory *wk, BOOL show) {
    PrintQueue *queue = EasyChatInputView_GetPrintQueue(wk->vwk);
    BOOL printed = TRUE;
    BOOL scrolled;

    if (show) {
        PrintWindow_Flush(&wk->resultPrint, queue);
        printed = TRUE;
        if (wk->resultPrint.flushPending) {
            printed = FALSE;
        }
    }
    scrolled = EasyChatInputViewTool_WaitScroll(&wk->scroll);
    if (printed && scrolled) {
        if (!show) {
            GFL_BGSystemSetBGEnabled(6, FALSE);
        }
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewCategory_StartCursorDecide(PMSIVCategory *wk, u32 pos) {
    CellActorPosition actorPosition;
    u32 anim;

    wk->cursorVisible = CellActor_IsVisible(wk->cursor);
    CellActor_SetVisible(wk->cursor, TRUE);
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP &&
        pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
        actorPosition.x = (pos % 3) * 80 + 48;
        actorPosition.y = (pos / 3) * 24 + 64;
        anim = CURSOR_ANIM_GROUP_DECIDE;
    } else {
        anim = CURSOR_ANIM_BUTTON;
        if (pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_0 &&
            pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_1 &&
            pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
            u32 x, y;

            EasyChatInputInitial_GetPosition(pos, &x, &y);
            actorPosition.x = x + 18;
            actorPosition.y = y + 56;
            anim = CURSOR_ANIM_INITIAL_DECIDE;
        }
    }
    CellActor_SetSurfacePosition(wk->cursor, &actorPosition, CELL_ACTOR_SURFACE_MAIN);
    CellActor_SetSequence(wk->cursor, anim);
}

BOOL EasyChatInputViewCategory_WaitCursorDecide(PMSIVCategory *wk) {
    u16 anim = CellActor_GetSequence(wk->cursor);

    if (anim != CURSOR_ANIM_GROUP_DECIDE && anim != CURSOR_ANIM_INITIAL_DECIDE) {
        return TRUE;
    }
    if (!CellActor_IsAnimActive(wk->cursor)) {
        CellActor_SetVisible(wk->cursor, wk->cursorVisible);
        CellActor_SetSequence(wk->cursor, EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP
                                              ? CURSOR_ANIM_GROUP
                                              : CURSOR_ANIM_INITIAL);
        wk->cursorVisible = FALSE;
        return TRUE;
    }
    return FALSE;
}
