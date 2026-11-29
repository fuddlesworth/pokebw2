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

static u32 EasyChatInputViewCategory_SetupGroupWindow(PMSIVCategory *wk, u32 charPos);
static u32 EasyChatInputViewCategory_SetupInitialWindow(PMSIVCategory *wk, u32 charPos);
static u32 EasyChatInputViewCategory_SetupSearchWindow(PMSIVCategory *wk, u32 charPos);
static void EasyChatInputViewCategory_SetupResultWindow(PMSIVCategory *wk);
static void EasyChatInputViewCategory_SetupActor(PMSIVCategory *wk);
static void EasyChatInputViewCategory_HideResultList(PMSIVCategory *wk);
static void EasyChatInputViewCategory_ShowResultList(PMSIVCategory *wk, u32 count);

const u32 EASY_CHAT_INPUT_VIEW_CATEGORY_UNK_7198[3] = { 0x1f, 0x3f, 0x3f };

// The message of each group's name
static const u8 sEasyChatInputViewCategoryGroupMsgs[EASY_CHAT_INPUT_CATEGORY_COUNT] = { 0,  1, 2, 3, 11, 5,
                                                                                        12, 6, 7, 8, 10, 9 };

PMSIVCategory *EasyChatInputViewCategory_Create(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk) {
    PMSIVCategory *wk = GFL_HeapAllocate(HEAPID_PMS_INPUT, sizeof(PMSIVCategory), FALSE, "pmsiv_category.c", 222);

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
        ClActor_Delete(wk->cursor);
    }
    for (i = 0; i < EASY_CHAT_INPUT_CATEGORY_COUNT; i++) {
        if (wk->groupWindow[i]) {
            BmpWin_Free(wk->groupWindow[i]);
        }
    }
    if (wk->initialWindow) {
        BmpWin_Free(wk->initialWindow);
    }
    if (wk->searchWindow) {
        BmpWin_Free(wk->searchWindow);
    }
    if (wk->resultWindow) {
        BmpWin_Free(wk->resultWindow);
    }
    GFL_HeapFree(wk);
}

void EasyChatInputViewCategory_SetupGraphicDatas(PMSIVCategory *wk, ArcTool *arc) {
    u32 charPos;

    loadBGScrToVramByFileNoReserveNegAlign(arc, 27, 1, 0, 0, FALSE, HEAPID_PMS_INPUT);
    charPos = GFL_BGSysLoadArcNCGRStatic(arc, 15, 1, 0, 0, FALSE, HEAPID_PMS_INPUT);
    charPos = EasyChatInputViewCategory_SetupGroupWindow(wk, charPos / 0x20);
    charPos = EasyChatInputViewCategory_SetupInitialWindow(wk, charPos);
    charPos = EasyChatInputViewCategory_SetupSearchWindow(wk, charPos);
    EasyChatInputViewCategory_SetupResultWindow(wk);
    GFL_BGSysMoveBG(1, BG_MOVE_SET_X, -4);
    GFL_BGSysMoveBG(1, BG_MOVE_SET_Y, 16);
    EasyChatInputViewCategory_SetupActor(wk);
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, -10);
    G2_SetWnd0InsidePlane(GX_PLANEMASK_ALL, TRUE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_ALL & ~GX_PLANEMASK_BG1, TRUE);
    G2_SetWnd0Position(0, 0, 255, 168);
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    GFL_BGSysLoadScr(1);
}

static u32 EasyChatInputViewCategory_SetupGroupWindow(PMSIVCategory *wk, u32 charPos) {
    int i;
    int x, y;
    MsgData *msgData;
    Font *font;

    font = EasyChatInputView_GetFont(wk->vwk);
    msgData =
        GFL_MsgSysLoadData(FALSE, ARCID_SYSTEM_MESSAGE, EASY_CHAT_INPUT_VIEW_CATEGORY_MESSAGE_FILE, HEAPID_PMS_INPUT);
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
            str = GFL_MsgDataLoadStrbufNew(msgData, sEasyChatInputViewCategoryGroupMsgs[i]);
            GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        } else {
            str = GFL_MsgDataLoadStrbufNew(msgData, EASY_CHAT_INPUT_VIEW_CATEGORY_MESSAGE_EMPTY);
            GFL_TextRndUpdateColorIndexLUT(3, 4, 15);
        }
        win = BmpWin_CreateDynamic(1, x, y, 9, 2, 12, TRUE);
        GFL_BitmapFill(BmpWin_GetBitmap(win), 15);
        width = 72 - GFL_FontGetBlockWidth(str, font, 0);
        GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(win), width / 2, 0, str, font);
        BmpWin_FlushMap(win);
        BmpWin_FlushChar(win);
        GFL_StrBufFree(str);
        wk->groupWindow[i] = win;
        charPos += 9 * 2;
        x += 10;
    }
    GFL_MsgDataFree(msgData);
    return charPos;
}

static u32 EasyChatInputViewCategory_SetupInitialWindow(PMSIVCategory *wk, u32 charPos) {
    u32 count;
    Font *font = EasyChatInputView_GetFont(wk->vwk);
    BmpWin *win = BmpWin_CreateDynamic(1, 1, 8, 30, 14, 12, TRUE);
    StrBuf *str = GFL_StrBufCreate(4, HEAPID_PMS_INPUT);
    u32 i;
    u32 x, y;

    GFL_BitmapFill(BmpWin_GetBitmap(win), 15);
    count = EasyChatInputInitial_GetCount();
    for (i = 0; i < count; i++) {
        EasyChatInputInitial_GetString(i, str);
        EasyChatInputInitial_GetPosition(i, &x, &y);
        GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(win), x + 5, y, str, font);
    }
    BmpWin_FlushChar(win);
    GFL_StrBufFree(str);
    wk->initialWindow = win;
    return charPos + 30 * 14;
}

static u32 EasyChatInputViewCategory_SetupSearchWindow(PMSIVCategory *wk, u32 charPos) {
    BmpWin *win = BmpWin_CreateDynamic(1, 10, 3, 11, 2, 12, TRUE);

    GFL_BitmapFill(BmpWin_GetBitmap(win), 1);
    BmpWin_FlushChar(win);
    wk->searchWindow = win;
    return charPos + 11 * 2;
}

static void EasyChatInputViewCategory_SetupResultWindow(PMSIVCategory *wk) {
    BmpWin *win = BmpWin_CreateDynamic(6, 1, 1, 30, 22, 0, TRUE);

    BmpWin_FlushMap(win);
    GFL_BGSysLoadScr(6);
    GFL_BGSysMoveBG(6, BG_MOVE_SET_Y, -192);
    wk->resultWindow = win;
}

static void EasyChatInputViewCategory_SetupActor(PMSIVCategory *wk) {
    EasyChatInputViewObjResource res;

    EasyChatInputView_GetObjResource(wk->vwk, &res, 0, 0);
    wk->cursor = EasyChatInputView_AddActor(wk->vwk, &res, 48, 64, 3, NNS_G2D_VRAM_TYPE_2DMAIN);
    ClActor_SetSequence(wk->cursor, CURSOR_ANIM_GROUP);
    ClActor_SetVisible(wk->cursor, FALSE);
}

void EasyChatInputViewCategory_VisibleCursor(PMSIVCategory *wk, BOOL visible) {
    if (visible) {
        if (*wk->keyMode == KEY_MODE_KEY) {
            ClActor_SetVisible(wk->cursor, TRUE);
            if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
                ClActor_SetSequence(wk->cursor, CURSOR_ANIM_GROUP);
            } else {
                ClActor_SetSequence(wk->cursor, CURSOR_ANIM_INITIAL);
            }
        } else {
            ClActor_SetVisible(wk->cursor, FALSE);
        }
    } else {
        ClActor_SetVisible(wk->cursor, FALSE);
    }
}

void EasyChatInputViewCategory_MoveCursor(PMSIVCategory *wk, u32 pos) {
    ClActorPos actPos = EASY_CHAT_INPUT_VIEW_CURSOR_HIDE_POSITION;
    u32 anim;

    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP &&
        pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
        actPos.x = (pos % 3) * 80 + 48;
        actPos.y = (pos / 3) * 24 + 64;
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
            actPos.x = x + 18;
            actPos.y = y + 56;
            anim = CURSOR_ANIM_INITIAL;
        }
    }
    ClActor_SetSurfacePos(wk->cursor, &actPos, CLACT_SURFACE_MAIN);
    ClActor_SetSequence(wk->cursor, anim);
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
    GFL_BGSysMoveBG(1, BG_MOVE_SET_Y, 16);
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
        GFL_BGSysSetBGEnabled(1, FALSE);
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewCategory_StartFadeIn(PMSIVCategory *wk) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, 0x3f, 0, 16);
    GFL_BGSysSetBGEnabled(1, TRUE);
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
    GFL_BGSysMoveBGReq(1, BG_MOVE_SET_X, x);
}

void EasyChatInputViewCategory_ChangeModeScreen(PMSIVCategory *wk) {
    ArcTool *arc = GFL_ArcSysCreateFileHandle(ARCID_PMSI, HEAPID_PMS_INPUT);

    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        int i;

        GFL_G2DIOLoadNSCRAsync(arc, 27, 1, 0, 0, 0, FALSE, HEAPID_PMS_INPUT);
        for (i = 0; i < EASY_CHAT_INPUT_CATEGORY_COUNT; i++) {
            BmpWin_FlushMap(wk->groupWindow[i]);
        }
    } else {
        GFL_G2DIOLoadNSCRAsync(arc, 26, 1, 0, 0, 0, FALSE, HEAPID_PMS_INPUT);
        BmpWin_FlushMap(wk->initialWindow);
        BmpWin_FlushMap(wk->searchWindow);
    }
    GFL_ArcToolFree(arc);
    GFL_BGSysQueueScrLoad(1);
}

BOOL EasyChatInputViewCategory_WaitModeChange(PMSIVCategory *wk) {
    return TRUE;
}

void EasyChatInputViewCategory_PrintSearchInput(PMSIVCategory *wk) {
    Font *font = EasyChatInputView_GetFont(wk->vwk);
    BmpWin *win = wk->searchWindow;
    StrBuf *str = GFL_StrBufCreate(14, HEAPID_PMS_INPUT);

    EasyChatInput_GetSearchInputString(wk->mwk, str);
    GFL_BitmapFill(BmpWin_GetBitmap(win), 1);
    GFL_TextRndUpdateColorIndexLUT(15, 14, 1);
    GFL_TextRendererDrawToBitmap(BmpWin_GetBitmap(win), 0, 0, str, font);
    GFL_StrBufFree(str);
    BmpWin_FlushMap(win);
    BmpWin_FlushChar(win);
    GFL_BGSysQueueScrLoad(1);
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
    int y = -192 - GFL_BGSysGetBGOffsetY(6);

    EasyChatInputViewTool_SetupScrollWork(&wk->scroll, 6, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, y, 8);
}

static void EasyChatInputViewCategory_ShowResultList(PMSIVCategory *wk, u32 count) {
    PrintQueue *queue = EasyChatInputView_GetPrintQueue(wk->vwk);
    Font *font = EasyChatInputView_GetFont(wk->vwk);
    StrBuf *str = GFL_StrBufCreate(15, HEAPID_PMS_INPUT);
    int i;
    int height, offset;

    GFL_BitmapFill(BmpWin_GetBitmap(wk->resultWindow), 15);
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
    GFL_StrBufFree(str);
    offset = GFL_BGSysGetBGOffsetY(6) + 192;
    height = ((count + 1) / 2) * 16 + 8;
    if (height > 192) {
        height = 192;
    } else if (height < 48) {
        height = 48;
    }
    EasyChatInputViewTool_SetupScrollWork(&wk->scroll, 6, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, height - offset, 8);
    BmpWin_FlushMap(wk->resultWindow);
    GFL_BGSysQueueScrLoad(6);
    GFL_BGSysSetBGEnabled(6, TRUE);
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
            GFL_BGSysSetBGEnabled(6, FALSE);
        }
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewCategory_StartCursorDecide(PMSIVCategory *wk, u32 pos) {
    ClActorPos actPos;
    u32 anim;

    wk->cursorVisible = ClActor_IsVisible(wk->cursor);
    ClActor_SetVisible(wk->cursor, TRUE);
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP &&
        pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
        actPos.x = (pos % 3) * 80 + 48;
        actPos.y = (pos / 3) * 24 + 64;
        anim = CURSOR_ANIM_GROUP_DECIDE;
    } else {
        anim = CURSOR_ANIM_BUTTON;
        if (pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_0 &&
            pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_1 &&
            pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
            u32 x, y;

            EasyChatInputInitial_GetPosition(pos, &x, &y);
            actPos.x = x + 18;
            actPos.y = y + 56;
            anim = CURSOR_ANIM_INITIAL_DECIDE;
        }
    }
    ClActor_SetSurfacePos(wk->cursor, &actPos, CLACT_SURFACE_MAIN);
    ClActor_SetSequence(wk->cursor, anim);
}

BOOL EasyChatInputViewCategory_WaitCursorDecide(PMSIVCategory *wk) {
    u16 anim = ClActor_GetSequence(wk->cursor);

    if (anim != CURSOR_ANIM_GROUP_DECIDE && anim != CURSOR_ANIM_INITIAL_DECIDE) {
        return TRUE;
    }
    if (!ClActor_IsAnimActive(wk->cursor)) {
        ClActor_SetVisible(wk->cursor, wk->cursorVisible);
        ClActor_SetSequence(wk->cursor, EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP
                                            ? CURSOR_ANIM_GROUP
                                            : CURSOR_ANIM_INITIAL);
        wk->cursorVisible = FALSE;
        return TRUE;
    }
    return FALSE;
}
