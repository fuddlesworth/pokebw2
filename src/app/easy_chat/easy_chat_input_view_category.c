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

struct EasyChatInputViewCategory {
    EasyChatInputView *vwk;
    const EasyChatInputWork *mwk;
    const EasyChatInputData *dwk;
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
    BmpWindow *groupWindow[EASY_CHAT_INPUT_CATEGORY_COUNT];
    BmpWindow *initialWindow;
    BmpWindow *searchWindow;
    BmpWindow *resultWindow;
    PrintWindow resultPrint;
};

static u32 EasyChatInputViewCategory_SetupGroupWindow(EasyChatInputViewCategory *work, u32 charPosition);
static u32 EasyChatInputViewCategory_SetupInitialWindow(EasyChatInputViewCategory *work, u32 charPosition);
static u32 EasyChatInputViewCategory_SetupSearchWindow(EasyChatInputViewCategory *work, u32 charPosition);
static void EasyChatInputViewCategory_SetupResultWindow(EasyChatInputViewCategory *work);
static void EasyChatInputViewCategory_SetupActor(EasyChatInputViewCategory *work);
static void EasyChatInputViewCategory_HideResultList(EasyChatInputViewCategory *work);
static void EasyChatInputViewCategory_ShowResultList(EasyChatInputViewCategory *work, u32 count);

const u32 EASY_CHAT_INPUT_VIEW_CATEGORY_UNK_7198[3] = { 0x1f, 0x3f, 0x3f };

// The message of each group's name
static const u8 sEasyChatInputViewCategoryGroupMsgs[EASY_CHAT_INPUT_CATEGORY_COUNT] = { 0,  1, 2, 3, 11, 5,
                                                                                        12, 6, 7, 8, 10, 9 };

EasyChatInputViewCategory *EasyChatInputViewCategory_Create(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                                            const EasyChatInputData *dwk) {
    EasyChatInputViewCategory *work =
        GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT, sizeof(EasyChatInputViewCategory), FALSE, "pmsiv_category.c", 222);

    work->vwk = vwk;
    work->mwk = mwk;
    work->dwk = dwk;
    work->paddingC = 0;
    work->padding14 = 0;
    work->cursor = NULL;
    work->cursorVisible = FALSE;
    work->keyMode = EasyChatInput_GetKeyModePtr(mwk);
    return work;
}

void EasyChatInputViewCategory_Delete(EasyChatInputViewCategory *work) {
    u8 i;

    if (work->cursor) {
        CellActor_Delete(work->cursor);
    }
    for (i = 0; i < EASY_CHAT_INPUT_CATEGORY_COUNT; i++) {
        if (work->groupWindow[i]) {
            BmpWindow_Free(work->groupWindow[i]);
        }
    }
    if (work->initialWindow) {
        BmpWindow_Free(work->initialWindow);
    }
    if (work->searchWindow) {
        BmpWindow_Free(work->searchWindow);
    }
    if (work->resultWindow) {
        BmpWindow_Free(work->resultWindow);
    }
    GFL_HeapFree(work);
}

void EasyChatInputViewCategory_SetupGraphicDatas(EasyChatInputViewCategory *work, ArcTool *arc) {
    u32 charPosition;

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 27, 1, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    charPosition = GFL_BGSystemLoadArcNCGRStatic(arc, 15, 1, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
    charPosition = EasyChatInputViewCategory_SetupGroupWindow(work, charPosition / 0x20);
    charPosition = EasyChatInputViewCategory_SetupInitialWindow(work, charPosition);
    charPosition = EasyChatInputViewCategory_SetupSearchWindow(work, charPosition);
    EasyChatInputViewCategory_SetupResultWindow(work);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_X, -4);
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, 16);
    EasyChatInputViewCategory_SetupActor(work);
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, -10);
    G2_SetWnd0InsidePlane(GX_PLANEMASK_ALL, TRUE);
    G2_SetWndOutsidePlane(GX_PLANEMASK_ALL & ~GX_PLANEMASK_BG1, TRUE);
    G2_SetWnd0Position(0, 0, 255, 168);
    GX_SetVisibleWnd(GX_WNDMASK_W0);
    GFL_BGSystemLoadScript(1);
}

static u32 EasyChatInputViewCategory_SetupGroupWindow(EasyChatInputViewCategory *work, u32 charPosition) {
    int i;
    int x, y;
    MessageData *messageData;
    Font *font;

    font = EasyChatInputView_GetFont(work->vwk);
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, EASY_CHAT_INPUT_VIEW_CATEGORY_MESSAGE_FILE,
                                            HEAPID_EASY_CHAT_INPUT);
    x = 1;
    y = 9;

    for (i = 0; i < EASY_CHAT_INPUT_CATEGORY_COUNT; i++) {
        BmpWindow *win;
        StringBuf *str;
        u32 width;

        if (i != 0 && i % 3 == 0) {
            x = 1;
            y += 3;
        }
        if (EasyChatInputData_GetCategoryWordCount(work->dwk, i)) {
            str = GFL_MessageDataLoadStringBufferNew(messageData, sEasyChatInputViewCategoryGroupMsgs[i]);
            GFL_TextRndUpdateColorIndexLUT(1, 2, 15);
        } else {
            str = GFL_MessageDataLoadStringBufferNew(messageData, EASY_CHAT_INPUT_VIEW_CATEGORY_MESSAGE_EMPTY);
            GFL_TextRndUpdateColorIndexLUT(3, 4, 15);
        }
        win = BmpWindow_CreateDynamic(1, x, y, 9, 2, 12, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(win), 15);
        width = 72 - GFL_FontGetBlockWidth(str, font, 0);
        GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), width / 2, 0, str, font);
        BmpWindow_FlushMap(win);
        BmpWindow_FlushChar(win);
        GFL_StringBufFree(str);
        work->groupWindow[i] = win;
        charPosition += 9 * 2;
        x += 10;
    }
    GFL_MessageDataFree(messageData);
    return charPosition;
}

static u32 EasyChatInputViewCategory_SetupInitialWindow(EasyChatInputViewCategory *work, u32 charPosition) {
    u32 count;
    Font *font = EasyChatInputView_GetFont(work->vwk);
    BmpWindow *win = BmpWindow_CreateDynamic(1, 1, 8, 30, 14, 12, TRUE);
    StringBuf *str = GFL_StringBufCreate(4, HEAPID_EASY_CHAT_INPUT);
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
    work->initialWindow = win;
    return charPosition + 30 * 14;
}

static u32 EasyChatInputViewCategory_SetupSearchWindow(EasyChatInputViewCategory *work, u32 charPosition) {
    BmpWindow *win = BmpWindow_CreateDynamic(1, 10, 3, 11, 2, 12, TRUE);

    GFL_BitmapFill(BmpWindow_GetBitmap(win), 1);
    BmpWindow_FlushChar(win);
    work->searchWindow = win;
    return charPosition + 11 * 2;
}

static void EasyChatInputViewCategory_SetupResultWindow(EasyChatInputViewCategory *work) {
    BmpWindow *win = BmpWindow_CreateDynamic(6, 1, 1, 30, 22, 0, TRUE);

    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(6);
    GFL_BGSystemMoveBG(6, BG_MOVE_SET_Y, -192);
    work->resultWindow = win;
}

static void EasyChatInputViewCategory_SetupActor(EasyChatInputViewCategory *work) {
    EasyChatInputViewObjResource res;

    EasyChatInputView_GetObjResource(work->vwk, &res, 0, 0);
    work->cursor = EasyChatInputView_AddActor(work->vwk, &res, 48, 64, 3, NNS_G2D_VRAM_TYPE_2DMAIN);
    CellActor_SetSequence(work->cursor, CURSOR_ANIM_GROUP);
    CellActor_SetVisible(work->cursor, FALSE);
}

void EasyChatInputViewCategory_VisibleCursor(EasyChatInputViewCategory *work, BOOL visible) {
    if (visible) {
        if (*work->keyMode == KEY_MODE_KEY) {
            CellActor_SetVisible(work->cursor, TRUE);
            if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
                CellActor_SetSequence(work->cursor, CURSOR_ANIM_GROUP);
            } else {
                CellActor_SetSequence(work->cursor, CURSOR_ANIM_INITIAL);
            }
        } else {
            CellActor_SetVisible(work->cursor, FALSE);
        }
    } else {
        CellActor_SetVisible(work->cursor, FALSE);
    }
}

void EasyChatInputViewCategory_MoveCursor(EasyChatInputViewCategory *work, u32 pos) {
    CellActorPosition actorPosition = EASY_CHAT_INPUT_VIEW_CURSOR_HIDE_POSITION;
    u32 anim;

    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP &&
        pos != EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
        actorPosition.x = (pos % 3) * 80 + 48;
        actorPosition.y = (pos / 3) * 24 + 64;
        anim = CURSOR_ANIM_GROUP;
    } else {
        EasyChatInputViewMenu *menu = EasyChatInputView_GetMenu(work->vwk);

        anim = CURSOR_ANIM_BUTTON;
        if (pos == EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_0) {
            if (*work->keyMode == KEY_MODE_KEY) {
                EasyChatInputViewMenu_SetCursor(menu, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT, TRUE);
            } else {
                EasyChatInputViewMenu_SetCursor(menu, 0, FALSE);
            }
        } else if (pos == EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_1) {
            if (*work->keyMode == KEY_MODE_KEY) {
                EasyChatInputViewMenu_SetCursor(menu, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE, TRUE);
            } else {
                EasyChatInputViewMenu_SetCursor(menu, 0, FALSE);
            }
        } else if (pos == EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK) {
            if (*work->keyMode == KEY_MODE_KEY) {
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
    CellActor_SetSurfacePosition(work->cursor, &actorPosition, CELL_ACTOR_SURFACE_MAIN);
    CellActor_SetSequence(work->cursor, anim);
}

void EasyChatInputViewCategory_StartEnableBG(EasyChatInputViewCategory *work) {
    work->seq = 0;
    EasyChatInputViewTool_SetupBrightWork(&work->blend, GX_BLEND_PLANEMASK_BG1, -10, 0, 16);
}

BOOL EasyChatInputViewCategory_WaitEnableBG(EasyChatInputViewCategory *work) {
    if (work->seq == 0 && EasyChatInputViewTool_WaitBright(&work->blend)) {
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewCategory_StartDisableBG(EasyChatInputViewCategory *work) {
    work->seq = 0;
    EasyChatInputViewTool_SetupScrollWork(&work->scroll, 1, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, 0, 6);
}

enum {
    STEP_SCROLL,
    STEP_BRIGHT,
};

BOOL EasyChatInputViewCategory_WaitDisableBG(EasyChatInputViewCategory *work) {
    switch (work->seq) {
    case STEP_SCROLL:
        if (EasyChatInputViewTool_WaitScroll(&work->scroll)) {
            EasyChatInputViewTool_SetupBrightWork(&work->blend, GX_BLEND_PLANEMASK_BG1, 0, -10, 16);
            work->seq++;
        }
        break;
    case STEP_BRIGHT:
        return EasyChatInputViewTool_WaitBright(&work->blend);
    }
    return FALSE;
}

void EasyChatInputViewCategory_SetDisableBG(EasyChatInputViewCategory *work) {
    GFL_BGSystemMoveBG(1, BG_MOVE_SET_Y, 16);
}

void EasyChatInputViewCategory_StartBrightDown(EasyChatInputViewCategory *work) {
    EasyChatInputViewTool_SetupBrightWork(&work->blend, GX_BLEND_PLANEMASK_BG1, 0, -10, 16);
}

BOOL EasyChatInputViewCategory_WaitBrightDown(EasyChatInputViewCategory *work) {
    return EasyChatInputViewTool_WaitBright(&work->blend);
}

void EasyChatInputViewCategory_StartFadeOut(EasyChatInputViewCategory *work) {
    EasyChatInputViewTool_SetupBlendWork(&work->blend, GX_BLEND_PLANEMASK_BG1, 0x3f, EASY_CHAT_INPUT_VIEW_BLEND_MAX, 0,
                                         12);
}

BOOL EasyChatInputViewCategory_WaitFadeOut(EasyChatInputViewCategory *work) {
    if (EasyChatInputViewTool_WaitBlend(&work->blend)) {
        GFL_BGSystemSetBGEnabled(1, FALSE);
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewCategory_StartFadeIn(EasyChatInputViewCategory *work) {
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG1, 0x3f, 0, 16);
    GFL_BGSystemSetBGEnabled(1, TRUE);
    EasyChatInputViewTool_SetupBlendWork(&work->blend, GX_BLEND_PLANEMASK_BG1, 0x3f, 0, EASY_CHAT_INPUT_VIEW_BLEND_MAX,
                                         12);
}

BOOL EasyChatInputViewCategory_WaitFadeIn(EasyChatInputViewCategory *work) {
    return EasyChatInputViewTool_WaitBlend(&work->blend);
}

void EasyChatInputViewCategory_ChangeModeBG(EasyChatInputViewCategory *work) {
    int x;

    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        x = -4;
    } else {
        x = 0;
    }
    GFL_BGSystemMoveBGRequest(1, BG_MOVE_SET_X, x);
}

void EasyChatInputViewCategory_ChangeModeScreen(EasyChatInputViewCategory *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, HEAPID_EASY_CHAT_INPUT);

    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        int i;

        GFL_G2DIOLoadNSCRAsync(arc, 27, 1, 0, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
        for (i = 0; i < EASY_CHAT_INPUT_CATEGORY_COUNT; i++) {
            BmpWindow_FlushMap(work->groupWindow[i]);
        }
    } else {
        GFL_G2DIOLoadNSCRAsync(arc, 26, 1, 0, 0, 0, FALSE, HEAPID_EASY_CHAT_INPUT);
        BmpWindow_FlushMap(work->initialWindow);
        BmpWindow_FlushMap(work->searchWindow);
    }
    GFL_ArcToolFree(arc);
    GFL_BGSystemQueueScriptLoad(1);
}

BOOL EasyChatInputViewCategory_WaitModeChange(EasyChatInputViewCategory *work) {
    return TRUE;
}

void EasyChatInputViewCategory_PrintSearchInput(EasyChatInputViewCategory *work) {
    Font *font = EasyChatInputView_GetFont(work->vwk);
    BmpWindow *win = work->searchWindow;
    StringBuf *str = GFL_StringBufCreate(14, HEAPID_EASY_CHAT_INPUT);

    EasyChatInput_GetSearchInputString(work->mwk, str);
    GFL_BitmapFill(BmpWindow_GetBitmap(win), 1);
    GFL_TextRndUpdateColorIndexLUT(15, 14, 1);
    GFL_TextRendererDrawToBitmap(BmpWindow_GetBitmap(win), 0, 0, str, font);
    GFL_StringBufFree(str);
    BmpWindow_FlushMap(win);
    BmpWindow_FlushChar(win);
    GFL_BGSystemQueueScriptLoad(1);
}

void EasyChatInputViewCategory_StartResultList(EasyChatInputViewCategory *work, BOOL show) {
    u32 count = EasyChatInput_GetSearchResultCount(work->mwk);

    if (count > EASY_CHAT_INPUT_VIEW_CATEGORY_RESULT_MAX) {
        count = EASY_CHAT_INPUT_VIEW_CATEGORY_RESULT_MAX;
    }
    if (show) {
        EasyChatInputViewCategory_ShowResultList(work, count);
    } else {
        EasyChatInputViewCategory_HideResultList(work);
    }
}

static void EasyChatInputViewCategory_HideResultList(EasyChatInputViewCategory *work) {
    int y = -192 - GFL_BGSystemGetBGOffsetY(6);

    EasyChatInputViewTool_SetupScrollWork(&work->scroll, 6, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, y, 8);
}

static void EasyChatInputViewCategory_ShowResultList(EasyChatInputViewCategory *work, u32 count) {
    PrintQueue *queue = EasyChatInputView_GetPrintQueue(work->vwk);
    Font *font = EasyChatInputView_GetFont(work->vwk);
    StringBuf *str = GFL_StringBufCreate(15, HEAPID_EASY_CHAT_INPUT);
    int i;
    int height, offset;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->resultWindow), 15);
    PrintWindow_Init(&work->resultPrint, work->resultWindow);
    for (i = 0; i < count; i++) {
        int x;

        if (i % 2 == 0) {
            x = 8;
        } else {
            x = 128;
        }
        EasyChatInput_GetSearchResultString(work->mwk, i, str);
        PrintWindow_Print(&work->resultPrint, queue, x, (i / 2) * 16, str, font, PRINT_COLOR(1, 2, 15));
    }
    GFL_StringBufFree(str);
    offset = GFL_BGSystemGetBGOffsetY(6) + 192;
    height = ((count + 1) / 2) * 16 + 8;
    if (height > 192) {
        height = 192;
    } else if (height < 48) {
        height = 48;
    }
    EasyChatInputViewTool_SetupScrollWork(&work->scroll, 6, EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y, height - offset, 8);
    BmpWindow_FlushMap(work->resultWindow);
    GFL_BGSystemQueueScriptLoad(6);
    GFL_BGSystemSetBGEnabled(6, TRUE);
}

BOOL EasyChatInputViewCategory_WaitResultList(EasyChatInputViewCategory *work, BOOL show) {
    PrintQueue *queue = EasyChatInputView_GetPrintQueue(work->vwk);
    BOOL printed = TRUE;
    BOOL scrolled;

    if (show) {
        PrintWindow_Flush(&work->resultPrint, queue);
        printed = TRUE;
        if (work->resultPrint.flushPending) {
            printed = FALSE;
        }
    }
    scrolled = EasyChatInputViewTool_WaitScroll(&work->scroll);
    if (printed && scrolled) {
        if (!show) {
            GFL_BGSystemSetBGEnabled(6, FALSE);
        }
        return TRUE;
    }
    return FALSE;
}

void EasyChatInputViewCategory_StartCursorDecide(EasyChatInputViewCategory *work, u32 pos) {
    CellActorPosition actorPosition;
    u32 anim;

    work->cursorVisible = CellActor_IsVisible(work->cursor);
    CellActor_SetVisible(work->cursor, TRUE);
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP &&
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
    CellActor_SetSurfacePosition(work->cursor, &actorPosition, CELL_ACTOR_SURFACE_MAIN);
    CellActor_SetSequence(work->cursor, anim);
}

BOOL EasyChatInputViewCategory_WaitCursorDecide(EasyChatInputViewCategory *work) {
    u16 anim = CellActor_GetSequence(work->cursor);

    if (anim != CURSOR_ANIM_GROUP_DECIDE && anim != CURSOR_ANIM_INITIAL_DECIDE) {
        return TRUE;
    }
    if (!CellActor_IsAnimActive(work->cursor)) {
        CellActor_SetVisible(work->cursor, work->cursorVisible);
        CellActor_SetSequence(work->cursor,
                              EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP
                                  ? CURSOR_ANIM_GROUP
                                  : CURSOR_ANIM_INITIAL);
        work->cursorVisible = FALSE;
        return TRUE;
    }
    return FALSE;
}
