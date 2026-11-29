// The ROM names this file pmsiv_menu.c.
#include "app/easy_chat/easy_chat_input_view_menu.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input.h"
#include "app/easy_chat/easy_chat_input_view.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "system/easy_chat/easy_chat_input_param.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"

// The phrase input's buttons on the lower screen: task menu buttons for the edit area, the categories and the search,
// a row of buttons for the sentence types whose chosen one pulses in color, two arrows, and the return button. The
// names are ours, guessed

// The message file of the phrase input's texts
#define EASY_CHAT_INPUT_VIEW_MENU_MESSAGE_FILE TEXT_BANK_PMS_INPUT

// The sentence type buttons and the category-mode button
#define EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT 8
#define EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE 7
// The sentence types that have a button
#define EASY_CHAT_INPUT_VIEW_MENU_SENTENCE_TYPE_COUNT 5

// The return button's states
enum {
    RETURN_SEQUENCE_NONE,
    RETURN_SEQUENCE_START,
    RETURN_SEQUENCE_WAIT,
    RETURN_SEQUENCE_END,
};

// The task menu buttons' colors
#define EASY_CHAT_INPUT_VIEW_MENU_TEXT_COLOR 0x39e3
#define EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE 8
#define EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE_OFF 14
#define EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1 0x3545
#define EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2 0x7b2c

// The colors that pulse on the chosen sentence type's button
#define EASY_CHAT_INPUT_VIEW_MENU_PULSE_COLOR_COUNT 5

struct PMSIVMenu {
    PMSInputView *vwk;
    const PMSInputWork *mwk;
    const PMSInputData *dwk;
    int *keyMode;
    EasyChatInputViewObjResource typeButtonResource;
    u32 returnPalette;
    u32 returnChars;
    u32 returnCellAnims;
    CellActor *returnButton;
    int returnSequence;
    MsgData *msgData;
    AppTaskMenuRes *taskMenuResource[3];
    AppTaskMenuItem items[3];
    AppTaskMenuWin *buttons[3];
    CellActor *typeButtons[EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT];
    CellActor *arrows[2];
    GXRgb pulseFrom[EASY_CHAT_INPUT_VIEW_MENU_PULSE_COLOR_COUNT];
    GXRgb pulseTo[EASY_CHAT_INPUT_VIEW_MENU_PULSE_COLOR_COUNT];
    GXRgb pulse[EASY_CHAT_INPUT_VIEW_MENU_PULSE_COLOR_COUNT];
    int pulseAngle;
};

typedef struct {
    u8 x;
    u8 y;
    u8 anim;
} EasyChatInputViewMenuArrow;

static void EasyChatInputViewMenu_Clear(PMSIVMenu *wk);
static void EasyChatInputViewMenu_StartSearchBackButton(PMSIVMenu *wk);
static BOOL EasyChatInputViewMenu_WaitSearchBackButton(PMSIVMenu *wk);
static void EasyChatInputViewMenu_StartCategoryModeButton(PMSIVMenu *wk);
static BOOL EasyChatInputViewMenu_WaitCategoryModeButton(PMSIVMenu *wk);
static void EasyChatInputViewMenu_EndCategoryModeButton(PMSIVMenu *wk);
static void EasyChatInputViewMenu_StartSearchEraseButton(PMSIVMenu *wk);
static BOOL EasyChatInputViewMenu_WaitSearchEraseButton(PMSIVMenu *wk);
static void EasyChatInputViewMenu_StartSearchSubmitButton(PMSIVMenu *wk);
static BOOL EasyChatInputViewMenu_WaitSearchSubmitButton(PMSIVMenu *wk);
static void EasyChatInputViewMenu_SetupTypeButtons(PMSIVMenu *wk);
static void EasyChatInputViewMenu_FreeTypeButtons(PMSIVMenu *wk);
static void EasyChatInputViewMenu_SetTypeButtonAnim(PMSIVMenu *wk, u32 button, BOOL on);
static void EasyChatInputViewMenu_SetupArrows(PMSIVMenu *wk);
static void EasyChatInputViewMenu_FreeArrows(PMSIVMenu *wk);
static void EasyChatInputViewMenu_SetupReturnButton(PMSIVMenu *wk);
static void EasyChatInputViewMenu_ShowReturnButton(PMSIVMenu *wk);
static void EasyChatInputViewMenu_SetupSearchButtons(PMSIVMenu *wk);
static void EasyChatInputViewMenu_SetupColors(PMSIVMenu *wk);
static void EasyChatInputViewMenu_FreeColors(PMSIVMenu *wk);
static void EasyChatInputViewMenu_UpdateColors(PMSIVMenu *wk);
static void EasyChatInputViewMenu_StartTypeButtonPulse(PMSIVMenu *wk, u32 button);
static void EasyChatInputViewMenu_EndTypeButtonPulse(PMSIVMenu *wk, u32 button);

// The button of each sentence type
static const u8 sEasyChatInputViewMenuTypeButtons[EASY_CHAT_INPUT_VIEW_MENU_SENTENCE_TYPE_COUNT] = { 1, 2, 3, 4, 5 };

static const EasyChatInputViewMenuArrow sEasyChatInputViewMenuArrows[2] = {
    { 8, 20, 17 },
    { 240, 20, 18 },
};

// The animations of each sentence type button, off and on
static const u8 sEasyChatInputViewMenuTypeButtonAnims[EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT][2] = {
    { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 8, 9 }, { 10, 11 }, { 12, 13 }, { 14, 15 },
};

PMSIVMenu *EasyChatInputViewMenu_Create(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk) {
    PMSIVMenu *wk = GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT, sizeof(PMSIVMenu), TRUE, "pmsiv_menu.c", 309);
    int i;

    wk->vwk = vwk;
    wk->mwk = mwk;
    wk->dwk = dwk;
    wk->keyMode = EasyChatInput_GetKeyModePtr(mwk);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, EASY_CHAT_INPUT_VIEW_MENU_MESSAGE_FILE,
                                            HEAPID_EASY_CHAT_INPUT);
    for (i = 0; i < 3; i++) {
        wk->taskMenuResource[i] =
            AppTaskMenuResource_Create(0, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EasyChatInputView_GetFont(wk->vwk),
                                       EasyChatInputView_GetPrintQueue(wk->vwk), HEAPID_EASY_CHAT_INPUT);
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_PMSI, 9, 0, 0x1c0, 0x40, HEAPID_EASY_CHAT_INPUT);
    EasyChatInputViewMenu_SetupReturnButton(wk);
    EasyChatInputViewMenu_SetupTypeButtons(wk);
    EasyChatInputViewMenu_SetupArrows(wk);
    EasyChatInputViewMenu_SetupColors(wk);
    return wk;
}

void EasyChatInputViewMenu_Delete(PMSIVMenu *wk) {
    int i;

    EasyChatInputViewMenu_Clear(wk);
    CellActor_Delete(wk->returnButton);
    CellActorSystem_FreePltt(wk->returnPalette);
    CellActorSystem_FreeChars(wk->returnChars);
    CellActorSystem_FreeCellAnims(wk->returnCellAnims);
    for (i = 0; i < 3; i++) {
        AppTaskMenuResource_Free(wk->taskMenuResource[i]);
    }
    EasyChatInputViewMenu_FreeColors(wk);
    EasyChatInputViewMenu_FreeArrows(wk);
    EasyChatInputViewMenu_FreeTypeButtons(wk);
    GFL_MessageDataFree(wk->msgData);
    GFL_HeapFree(wk);
}

void EasyChatInputViewMenu_Main(PMSIVMenu *wk) {
    int i;

    for (i = 0; i < 3; i++) {
        if (wk->buttons[i] != NULL) {
            AppTaskMenuWindow_Update(wk->buttons[i]);
        }
    }
    switch (wk->returnSequence) {
    case RETURN_SEQUENCE_NONE:
        break;
    case RETURN_SEQUENCE_START:
        wk->returnSequence = RETURN_SEQUENCE_WAIT;
        // fallthrough
    case RETURN_SEQUENCE_WAIT:
        if (!CellActor_IsAnimActive(wk->returnButton)) {
            wk->returnSequence = RETURN_SEQUENCE_END;
        }
        break;
    case RETURN_SEQUENCE_END:
        wk->returnSequence = RETURN_SEQUENCE_NONE;
        break;
    }
    EasyChatInputViewMenu_UpdateColors(wk);
}

static void EasyChatInputViewMenu_Clear(PMSIVMenu *wk) {
    int i;

    for (i = 0; i < 3; i++) {
        if (wk->items[i].str != NULL) {
            GFL_StringBufFree(wk->items[i].str);
            wk->items[i].str = NULL;
        }
        if (wk->buttons[i] != NULL) {
            AppTaskMenuWindow_Free(wk->buttons[i]);
            wk->buttons[i] = NULL;
        }
    }
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT; i++) {
        CellActor_SetVisible(wk->typeButtons[i], FALSE);
    }
    for (i = 0; i < 2; i++) {
        CellActor_SetVisible(wk->arrows[i], FALSE);
    }
    GFL_BGSystemLoadScript(0);
    CellActor_SetVisible(wk->returnButton, FALSE);
}

void EasyChatInputViewMenu_SetupEditButtons(PMSIVMenu *wk) {
    int i;

    EasyChatInputViewMenu_Clear(wk);
    for (i = 0; i < 2; i++) {
        AppTaskMenuItem *item = &wk->items[i];

        wk->items[i].str = GFL_MessageDataLoadStringBufferNew(wk->msgData, i + 14);
        wk->items[i].color = EASY_CHAT_INPUT_VIEW_MENU_TEXT_COLOR;
        wk->items[i].type = i == 1 ? APP_TASKMENU_ITEM_RETURN : 0;
        wk->buttons[i] =
            AppTaskMenuWindow_Create(wk->taskMenuResource[i], item, 23, i * 3 + 18, 9, HEAPID_EASY_CHAT_INPUT);
        AppTaskMenuWindow_SetPalette(wk->buttons[i], wk->taskMenuResource[i], EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
    EasyChatInputViewMenu_UpdateEditButtons(wk);
    GFL_BGSystemLoadScript(0);
    if (!EasyChatInput_HasStartSentence(wk->mwk) &&
        EasyChatInput_GetInputMode(wk->mwk) == EASY_CHAT_INPUT_MODE_SENTENCE) {
        CellActor_SetVisible(wk->typeButtons[0], TRUE);
        CellActor_SetVisible(wk->typeButtons[1], TRUE);
        CellActor_SetVisible(wk->typeButtons[2], TRUE);
        CellActor_SetVisible(wk->typeButtons[3], TRUE);
        CellActor_SetVisible(wk->typeButtons[4], TRUE);
        CellActor_SetVisible(wk->typeButtons[5], TRUE);
        CellActor_SetVisible(wk->typeButtons[6], TRUE);
        for (i = 0; i < 2; i++) {
            CellActor_SetVisible(wk->arrows[i], TRUE);
        }
    }
    EasyChatInputViewMenu_UpdateSentenceType(wk);
}

void EasyChatInputViewMenu_SetupCategoryButtons(PMSIVMenu *wk) {
    EasyChatInputViewMenu_Clear(wk);
    CellActor_SetVisible(wk->typeButtons[EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE], TRUE);
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        EasyChatInputViewMenu_ShowReturnButton(wk);
    } else {
        EasyChatInputViewMenu_SetupSearchButtons(wk);
    }
}

void EasyChatInputViewMenu_SetupWordWindowButtons(PMSIVMenu *wk) {
    EasyChatInputViewMenu_Clear(wk);
    CellActor_SetVisible(wk->returnButton, TRUE);
    CellActor_SetSequence(wk->returnButton, 1);
    wk->returnSequence = RETURN_SEQUENCE_NONE;
}

void EasyChatInputViewMenu_UpdateSentenceType(PMSIVMenu *wk) {
    int prev = -1;
    int cur = -1;
    u32 type = EasyChatInput_GetSentenceType(wk->mwk);
    int i;
    u16 anim;

    for (i = 1; i <= EASY_CHAT_INPUT_VIEW_MENU_SENTENCE_TYPE_COUNT; i++) {
        anim = CellActor_GetSequence(wk->typeButtons[i]);
        if (anim == sEasyChatInputViewMenuTypeButtonAnims[i][1]) {
            prev = i;
            break;
        }
    }
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_SENTENCE_TYPE_COUNT; i++) {
        if (i == type) {
            cur = sEasyChatInputViewMenuTypeButtons[i];
            break;
        }
    }
    if (prev >= 0 && prev != cur) {
        EasyChatInputViewMenu_EndTypeButtonPulse(wk, prev);
    }
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_SENTENCE_TYPE_COUNT; i++) {
        EasyChatInputViewMenu_SetTypeButtonAnim(wk, sEasyChatInputViewMenuTypeButtons[i], i == type ? TRUE : FALSE);
    }
    if (cur >= 0 && prev != cur) {
        EasyChatInputViewMenu_StartTypeButtonPulse(wk, cur);
    }
}

void EasyChatInputViewMenu_UpdateEditButtons(PMSIVMenu *wk) {
    if (EasyChatInput_IsEditComplete(wk->mwk)) {
        AppTaskMenuWindow_SetPalette(wk->buttons[0], wk->taskMenuResource[0], EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    } else {
        AppTaskMenuWindow_SetPalette(
            wk->buttons[0], wk->taskMenuResource[0], EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE_OFF,
            EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
}

void EasyChatInputViewMenu_UpdateSearchButtons(PMSIVMenu *wk) {
    if (EasyChatInput_GetSearchResultCount(wk->mwk)) {
        AppTaskMenuWindow_SetPalette(wk->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT],
                                     wk->taskMenuResource[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    } else {
        AppTaskMenuWindow_SetPalette(
            wk->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT],
            wk->taskMenuResource[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT], EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE_OFF,
            EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
    if (EasyChatInput_GetSearchInputLen(wk->mwk)) {
        AppTaskMenuWindow_SetPalette(wk->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE],
                                     wk->taskMenuResource[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    } else {
        AppTaskMenuWindow_SetPalette(
            wk->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE],
            wk->taskMenuResource[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE], EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE_OFF,
            EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
}

static void EasyChatInputViewMenu_StartSearchBackButton(PMSIVMenu *wk) {
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        EasyChatInputViewMenu_FlashButton(wk, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK, TRUE);
    }
}

static BOOL EasyChatInputViewMenu_WaitSearchBackButton(PMSIVMenu *wk) {
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        if (EasyChatInputViewMenu_IsFlashFinished(wk, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK)) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

static void EasyChatInputViewMenu_StartCategoryModeButton(PMSIVMenu *wk) {
    EasyChatInputViewMenu_SetTypeButtonAnim(wk, EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE, TRUE);
}

static BOOL EasyChatInputViewMenu_WaitCategoryModeButton(PMSIVMenu *wk) {
    if (!CellActor_IsAnimActive(wk->typeButtons[EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE])) {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewMenu_EndCategoryModeButton(PMSIVMenu *wk) {
    EasyChatInputViewMenu_SetTypeButtonAnim(wk, EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE, FALSE);
}

static void EasyChatInputViewMenu_StartSearchEraseButton(PMSIVMenu *wk) {
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        EasyChatInputViewMenu_FlashButton(wk, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE, TRUE);
    }
}

static BOOL EasyChatInputViewMenu_WaitSearchEraseButton(PMSIVMenu *wk) {
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        if (EasyChatInputViewMenu_IsFlashFinished(wk, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE)) {
            AppTaskMenuWindow_ResetFlash(wk->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE]);
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewMenu_StartSearchSubmitButton(PMSIVMenu *wk) {
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        EasyChatInputViewMenu_FlashButton(wk, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT, TRUE);
    }
}

static BOOL EasyChatInputViewMenu_WaitSearchSubmitButton(PMSIVMenu *wk) {
    if (EasyChatInput_GetCategoryMode(wk->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        return EasyChatInputViewMenu_IsFlashFinished(wk, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT) ? TRUE : FALSE;
    }
    return TRUE;
}

void EasyChatInputViewMenu_StartButton(PMSIVMenu *wk, u32 button) {
    switch (button) {
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_BACK:
        EasyChatInputViewMenu_StartSearchBackButton(wk);
        break;
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE:
        EasyChatInputViewMenu_StartCategoryModeButton(wk);
        break;
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_ERASE:
        EasyChatInputViewMenu_StartSearchEraseButton(wk);
        break;
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_SUBMIT:
        EasyChatInputViewMenu_StartSearchSubmitButton(wk);
        break;
    }
}

void EasyChatInputViewMenu_SetSentenceArrow(PMSIVMenu *wk, u32 which) {
    switch (which) {
    case EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_PREVIOUS:
        EasyChatInputViewMenu_SetTypeButtonAnim(wk, 0, TRUE);
        break;
    case EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_NEXT:
        EasyChatInputViewMenu_SetTypeButtonAnim(wk, 6, TRUE);
        break;
    }
}

BOOL EasyChatInputViewMenu_WaitButton(PMSIVMenu *wk, u32 button) {
    switch (button) {
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_BACK:
        return EasyChatInputViewMenu_WaitSearchBackButton(wk);
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE:
        return EasyChatInputViewMenu_WaitCategoryModeButton(wk);
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_ERASE:
        return EasyChatInputViewMenu_WaitSearchEraseButton(wk);
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_SUBMIT:
        return EasyChatInputViewMenu_WaitSearchSubmitButton(wk);
    }
    return TRUE;
}

void EasyChatInputViewMenu_EndButton(PMSIVMenu *wk, u32 button) {
    if (button == EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE) {
        EasyChatInputViewMenu_EndCategoryModeButton(wk);
    }
}

void EasyChatInputViewMenu_SetCursor(PMSIVMenu *wk, u8 pos, BOOL active) {
    int i;

    if (wk->buttons[pos] != NULL) {
        for (i = 0; i < 3; i++) {
            if (wk->buttons[i] != NULL) {
                AppTaskMenuWindow_SetActive(wk->buttons[i], FALSE);
            }
        }
        AppTaskMenuWindow_SetActive(wk->buttons[pos], active);
    }
}

void EasyChatInputViewMenu_FlashButton(PMSIVMenu *wk, u8 pos, BOOL flash) {
    int i;

    for (i = 0; i < 3; i++) {
        if (wk->buttons[i] != NULL) {
            AppTaskMenuWindow_SetActive(wk->buttons[i], FALSE);
        }
    }
    if (wk->buttons[pos] != NULL) {
        AppTaskMenuWindow_SetFlashing(wk->buttons[pos], flash);
    }
}

BOOL EasyChatInputViewMenu_IsFlashFinished(PMSIVMenu *wk, u8 pos) {
    return AppTaskMenuWindow_IsFlashFinished(wk->buttons[pos]);
}

BOOL EasyChatInputViewMenu_StartReturn(PMSIVMenu *wk) {
    if (CellActor_IsVisible(wk->returnButton) && wk->returnSequence == RETURN_SEQUENCE_NONE) {
        CellActor_SetSequence(wk->returnButton, 9);
        wk->returnSequence = RETURN_SEQUENCE_START;
        return TRUE;
    }
    return FALSE;
}

BOOL EasyChatInputViewMenu_WaitReturn(PMSIVMenu *wk) {
    if (CellActor_IsVisible(wk->returnButton) && wk->returnSequence != RETURN_SEQUENCE_END) {
        return FALSE;
    }
    return TRUE;
}

static void EasyChatInputViewMenu_SetupTypeButtons(PMSIVMenu *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, HEAPID_EASY_CHAT_INPUT);
    int i;

    EasyChatInputView_GetObjResource(wk->vwk, &wk->typeButtonResource, 0, 0);
    wk->typeButtonResource.chars =
        CellActorSystem_LoadChars(arc, 13, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_EASY_CHAT_INPUT);
    wk->typeButtonResource.cellAnims = CellActorSystem_LoadCellAnims(arc, 35, 41, HEAPID_EASY_CHAT_INPUT);
    GFL_ArcToolFree(arc);
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT; i++) {
        s16 x = i * 24;

        if (i == EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE) {
            x = 0;
        }
        wk->typeButtons[i] =
            EasyChatInputView_AddActor(wk->vwk, &wk->typeButtonResource, x, 168, 0, NNS_G2D_VRAM_TYPE_2DMAIN);
        EasyChatInputViewMenu_SetTypeButtonAnim(wk, i, FALSE);
        CellActor_SetVisible(wk->typeButtons[i], FALSE);
    }
}

static void EasyChatInputViewMenu_FreeTypeButtons(PMSIVMenu *wk) {
    int i;

    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT; i++) {
        CellActor_Delete(wk->typeButtons[i]);
    }
    CellActorSystem_FreeChars(wk->typeButtonResource.chars);
    CellActorSystem_FreeCellAnims(wk->typeButtonResource.cellAnims);
}

static void EasyChatInputViewMenu_SetTypeButtonAnim(PMSIVMenu *wk, u32 button, BOOL on) {
    CellActor_SetSequence(wk->typeButtons[button], sEasyChatInputViewMenuTypeButtonAnims[button][on]);
}

static void EasyChatInputViewMenu_SetupArrows(PMSIVMenu *wk) {
    u8 i;

    for (i = 0; i < 2; i++) {
        const EasyChatInputViewMenuArrow *arrow = &sEasyChatInputViewMenuArrows[i];

        wk->arrows[i] = EasyChatInputView_AddActor(wk->vwk, &wk->typeButtonResource, sEasyChatInputViewMenuArrows[i].x,
                                                   arrow->y, 0, NNS_G2D_VRAM_TYPE_2DMAIN);
        CellActor_SetSequence(wk->arrows[i], arrow->anim);
        CellActor_SetVisible(wk->arrows[i], FALSE);
    }
}

static void EasyChatInputViewMenu_FreeArrows(PMSIVMenu *wk) {
    u8 i;

    for (i = 0; i < 2; i++) {
        CellActor_Delete(wk->arrows[i]);
    }
}

static void EasyChatInputViewMenu_SetupReturnButton(PMSIVMenu *wk) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_EASY_CHAT_INPUT);
    CellActorSetup setup;

    wk->returnPalette = CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(), CELL_ACTOR_VRAM_MAIN,
                                                      0x180, 0, 3, HEAPID_EASY_CHAT_INPUT);
    wk->returnChars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, CELL_ACTOR_VRAM_MAIN,
                                                HEAPID_EASY_CHAT_INPUT);
    wk->returnCellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(1),
                                                        AppMenuCommon_GetTouchBarAnimFile(1), HEAPID_EASY_CHAT_INPUT);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.x = 232;
    setup.y = 168;
    setup.sequence = 1;
    setup.priority = 0;
    setup.bgPriority = 3;
    wk->returnButton = CellActor_Create(EasyChatInputView_GetActorUnit(wk->vwk), wk->returnChars, wk->returnPalette,
                                        wk->returnCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, HEAPID_EASY_CHAT_INPUT);
    CellActor_SetAutoAnim(wk->returnButton, TRUE);
    CellActor_SetVisible(wk->returnButton, FALSE);
    wk->returnSequence = RETURN_SEQUENCE_NONE;
}

static void EasyChatInputViewMenu_ShowReturnButton(PMSIVMenu *wk) {
    CellActor_SetVisible(wk->returnButton, TRUE);
    CellActor_SetSequence(wk->returnButton, 1);
    wk->returnSequence = RETURN_SEQUENCE_NONE;
}

static void EasyChatInputViewMenu_SetupSearchButtons(PMSIVMenu *wk) {
    int i;

    for (i = 0; i < 3; i++) {
        AppTaskMenuItem *item = &wk->items[i];

        wk->items[i].str = GFL_MessageDataLoadStringBufferNew(wk->msgData, i + 18);
        wk->items[i].color = EASY_CHAT_INPUT_VIEW_MENU_TEXT_COLOR;
        wk->items[i].type = i == EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK ? APP_TASKMENU_ITEM_RETURN : 0;
        wk->buttons[i] =
            AppTaskMenuWindow_Create(wk->taskMenuResource[i], item, i * 9 + 5, 21, 9, HEAPID_EASY_CHAT_INPUT);
        AppTaskMenuWindow_SetPalette(wk->buttons[i], wk->taskMenuResource[i], EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
    EasyChatInputViewMenu_UpdateSearchButtons(wk);
    GFL_BGSystemLoadScript(0);
}

static void EasyChatInputViewMenu_SetupColors(PMSIVMenu *wk) {
    NNSG2dPaletteData *palette;
    void *buf = GFL_G2DIOReadNCLR(ARCID_PMSI, 7, &palette, HEAPID_EASY_CHAT_INPUT);
    u16 *colors = palette->pRawData;

    MI_CpuCopy8(&colors[75], wk->pulseFrom, sizeof(wk->pulseFrom));
    MI_CpuCopy8(&colors[59], wk->pulseTo, sizeof(wk->pulseTo));
    GFL_HeapFree(buf);
    MI_CpuCopy8(wk->pulseFrom, wk->pulse, sizeof(wk->pulse));
    wk->pulseAngle = 0;
}

static void EasyChatInputViewMenu_FreeColors(PMSIVMenu *wk) {
}

static void EasyChatInputViewMenu_UpdateColors(PMSIVMenu *wk) {
    fx16 ratio;
    u8 i;

    if (wk->pulseAngle + 0x400 >= 0x10000) {
        wk->pulseAngle = wk->pulseAngle - 0xfc00;
    } else {
        wk->pulseAngle = wk->pulseAngle + 0x400;
    }
    ratio = (FX_CosIdx(wk->pulseAngle) + FX32_ONE) / 2;
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_PULSE_COLOR_COUNT; i++) {
        u8 fromR = wk->pulseFrom[i] & GX_RGB_R_MASK;
        u8 fromG = (wk->pulseFrom[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 fromB = (wk->pulseFrom[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 toR = wk->pulseTo[i] & GX_RGB_R_MASK;
        u8 toG = (wk->pulseTo[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 toB = (wk->pulseTo[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 r = fromR + (((toR - fromR) * ratio) >> FX32_SHIFT);
        u8 g = fromG + (((toG - fromG) * ratio) >> FX32_SHIFT);
        u8 b = fromB + (((toB - fromB) * ratio) >> FX32_SHIFT);

        wk->pulse[i] = GX_RGB(r, g, b);
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 0x56, wk->pulse, sizeof(wk->pulse));
}

static void EasyChatInputViewMenu_StartTypeButtonPulse(PMSIVMenu *wk, u32 button) {
    CellActor_SetPalette(wk->typeButtons[button], 2, 1);
    MI_CpuCopy8(wk->pulseFrom, wk->pulse, sizeof(wk->pulse));
    wk->pulseAngle = 0;
}

static void EasyChatInputViewMenu_EndTypeButtonPulse(PMSIVMenu *wk, u32 button) {
    CellActor_SetPalette(wk->typeButtons[button], 6, 1);
}
