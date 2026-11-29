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

struct EasyChatInputViewMenu {
    EasyChatInputView *vwk;
    const EasyChatInputWork *mwk;
    const EasyChatInputData *dwk;
    int *keyMode;
    EasyChatInputViewObjResource typeButtonResource;
    u32 returnPalette;
    u32 returnChars;
    u32 returnCellAnims;
    CellActor *returnButton;
    int returnSequence;
    MessageData *messageData;
    AppTaskMenuResource *taskMenuResource[3];
    AppTaskMenuItem items[3];
    AppTaskMenuWindow *buttons[3];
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

static void EasyChatInputViewMenu_Clear(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_StartSearchBackButton(EasyChatInputViewMenu *work);
static BOOL EasyChatInputViewMenu_WaitSearchBackButton(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_StartCategoryModeButton(EasyChatInputViewMenu *work);
static BOOL EasyChatInputViewMenu_WaitCategoryModeButton(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_EndCategoryModeButton(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_StartSearchEraseButton(EasyChatInputViewMenu *work);
static BOOL EasyChatInputViewMenu_WaitSearchEraseButton(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_StartSearchSubmitButton(EasyChatInputViewMenu *work);
static BOOL EasyChatInputViewMenu_WaitSearchSubmitButton(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_SetupTypeButtons(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_FreeTypeButtons(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_SetTypeButtonAnim(EasyChatInputViewMenu *work, u32 button, BOOL on);
static void EasyChatInputViewMenu_SetupArrows(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_FreeArrows(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_SetupReturnButton(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_ShowReturnButton(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_SetupSearchButtons(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_SetupColors(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_FreeColors(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_UpdateColors(EasyChatInputViewMenu *work);
static void EasyChatInputViewMenu_StartTypeButtonPulse(EasyChatInputViewMenu *work, u32 button);
static void EasyChatInputViewMenu_EndTypeButtonPulse(EasyChatInputViewMenu *work, u32 button);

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

EasyChatInputViewMenu *EasyChatInputViewMenu_Create(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                                    const EasyChatInputData *dwk) {
    EasyChatInputViewMenu *work =
        GFL_HeapAllocate(HEAPID_EASY_CHAT_INPUT, sizeof(EasyChatInputViewMenu), TRUE, "pmsiv_menu.c", 309);
    int i;

    work->vwk = vwk;
    work->mwk = mwk;
    work->dwk = dwk;
    work->keyMode = EasyChatInput_GetKeyModePtr(mwk);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, EASY_CHAT_INPUT_VIEW_MENU_MESSAGE_FILE,
                                                  HEAPID_EASY_CHAT_INPUT);
    for (i = 0; i < 3; i++) {
        work->taskMenuResource[i] = AppTaskMenuResource_Create(
            0, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EasyChatInputView_GetFont(work->vwk),
            EasyChatInputView_GetPrintQueue(work->vwk), HEAPID_EASY_CHAT_INPUT);
    }
    GFL_BGSystemLoadNCLRDefault(ARCID_PMSI, 9, 0, 0x1c0, 0x40, HEAPID_EASY_CHAT_INPUT);
    EasyChatInputViewMenu_SetupReturnButton(work);
    EasyChatInputViewMenu_SetupTypeButtons(work);
    EasyChatInputViewMenu_SetupArrows(work);
    EasyChatInputViewMenu_SetupColors(work);
    return work;
}

void EasyChatInputViewMenu_Delete(EasyChatInputViewMenu *work) {
    int i;

    EasyChatInputViewMenu_Clear(work);
    CellActor_Delete(work->returnButton);
    CellActorSystem_FreePltt(work->returnPalette);
    CellActorSystem_FreeChars(work->returnChars);
    CellActorSystem_FreeCellAnims(work->returnCellAnims);
    for (i = 0; i < 3; i++) {
        AppTaskMenuResource_Free(work->taskMenuResource[i]);
    }
    EasyChatInputViewMenu_FreeColors(work);
    EasyChatInputViewMenu_FreeArrows(work);
    EasyChatInputViewMenu_FreeTypeButtons(work);
    GFL_MessageDataFree(work->messageData);
    GFL_HeapFree(work);
}

void EasyChatInputViewMenu_Main(EasyChatInputViewMenu *work) {
    int i;

    for (i = 0; i < 3; i++) {
        if (work->buttons[i] != NULL) {
            AppTaskMenuWindow_Update(work->buttons[i]);
        }
    }
    switch (work->returnSequence) {
    case RETURN_SEQUENCE_NONE:
        break;
    case RETURN_SEQUENCE_START:
        work->returnSequence = RETURN_SEQUENCE_WAIT;
        // fallthrough
    case RETURN_SEQUENCE_WAIT:
        if (!CellActor_IsAnimActive(work->returnButton)) {
            work->returnSequence = RETURN_SEQUENCE_END;
        }
        break;
    case RETURN_SEQUENCE_END:
        work->returnSequence = RETURN_SEQUENCE_NONE;
        break;
    }
    EasyChatInputViewMenu_UpdateColors(work);
}

static void EasyChatInputViewMenu_Clear(EasyChatInputViewMenu *work) {
    int i;

    for (i = 0; i < 3; i++) {
        if (work->items[i].str != NULL) {
            GFL_StringBufFree(work->items[i].str);
            work->items[i].str = NULL;
        }
        if (work->buttons[i] != NULL) {
            AppTaskMenuWindow_Free(work->buttons[i]);
            work->buttons[i] = NULL;
        }
    }
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT; i++) {
        CellActor_SetVisible(work->typeButtons[i], FALSE);
    }
    for (i = 0; i < 2; i++) {
        CellActor_SetVisible(work->arrows[i], FALSE);
    }
    GFL_BGSystemLoadScript(0);
    CellActor_SetVisible(work->returnButton, FALSE);
}

void EasyChatInputViewMenu_SetupEditButtons(EasyChatInputViewMenu *work) {
    int i;

    EasyChatInputViewMenu_Clear(work);
    for (i = 0; i < 2; i++) {
        AppTaskMenuItem *item = &work->items[i];

        work->items[i].str = GFL_MessageDataLoadStringBufferNew(work->messageData, i + 14);
        work->items[i].color = EASY_CHAT_INPUT_VIEW_MENU_TEXT_COLOR;
        work->items[i].type = i == 1 ? APP_TASKMENU_ITEM_RETURN : 0;
        work->buttons[i] =
            AppTaskMenuWindow_Create(work->taskMenuResource[i], item, 23, i * 3 + 18, 9, HEAPID_EASY_CHAT_INPUT);
        AppTaskMenuWindow_SetPalette(work->buttons[i], work->taskMenuResource[i],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
    EasyChatInputViewMenu_UpdateEditButtons(work);
    GFL_BGSystemLoadScript(0);
    if (!EasyChatInput_HasStartSentence(work->mwk) &&
        EasyChatInput_GetInputMode(work->mwk) == EASY_CHAT_INPUT_MODE_SENTENCE) {
        CellActor_SetVisible(work->typeButtons[0], TRUE);
        CellActor_SetVisible(work->typeButtons[1], TRUE);
        CellActor_SetVisible(work->typeButtons[2], TRUE);
        CellActor_SetVisible(work->typeButtons[3], TRUE);
        CellActor_SetVisible(work->typeButtons[4], TRUE);
        CellActor_SetVisible(work->typeButtons[5], TRUE);
        CellActor_SetVisible(work->typeButtons[6], TRUE);
        for (i = 0; i < 2; i++) {
            CellActor_SetVisible(work->arrows[i], TRUE);
        }
    }
    EasyChatInputViewMenu_UpdateSentenceType(work);
}

void EasyChatInputViewMenu_SetupCategoryButtons(EasyChatInputViewMenu *work) {
    EasyChatInputViewMenu_Clear(work);
    CellActor_SetVisible(work->typeButtons[EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE], TRUE);
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_GROUP) {
        EasyChatInputViewMenu_ShowReturnButton(work);
    } else {
        EasyChatInputViewMenu_SetupSearchButtons(work);
    }
}

void EasyChatInputViewMenu_SetupWordWindowButtons(EasyChatInputViewMenu *work) {
    EasyChatInputViewMenu_Clear(work);
    CellActor_SetVisible(work->returnButton, TRUE);
    CellActor_SetSequence(work->returnButton, 1);
    work->returnSequence = RETURN_SEQUENCE_NONE;
}

void EasyChatInputViewMenu_UpdateSentenceType(EasyChatInputViewMenu *work) {
    int prev = -1;
    int cur = -1;
    u32 type = EasyChatInput_GetSentenceType(work->mwk);
    int i;
    u16 anim;

    for (i = 1; i <= EASY_CHAT_INPUT_VIEW_MENU_SENTENCE_TYPE_COUNT; i++) {
        anim = CellActor_GetSequence(work->typeButtons[i]);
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
        EasyChatInputViewMenu_EndTypeButtonPulse(work, prev);
    }
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_SENTENCE_TYPE_COUNT; i++) {
        EasyChatInputViewMenu_SetTypeButtonAnim(work, sEasyChatInputViewMenuTypeButtons[i], i == type ? TRUE : FALSE);
    }
    if (cur >= 0 && prev != cur) {
        EasyChatInputViewMenu_StartTypeButtonPulse(work, cur);
    }
}

void EasyChatInputViewMenu_UpdateEditButtons(EasyChatInputViewMenu *work) {
    if (EasyChatInput_IsEditComplete(work->mwk)) {
        AppTaskMenuWindow_SetPalette(work->buttons[0], work->taskMenuResource[0],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    } else {
        AppTaskMenuWindow_SetPalette(
            work->buttons[0], work->taskMenuResource[0], EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE_OFF,
            EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
}

void EasyChatInputViewMenu_UpdateSearchButtons(EasyChatInputViewMenu *work) {
    if (EasyChatInput_GetSearchResultCount(work->mwk)) {
        AppTaskMenuWindow_SetPalette(work->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT],
                                     work->taskMenuResource[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    } else {
        AppTaskMenuWindow_SetPalette(work->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT],
                                     work->taskMenuResource[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE_OFF,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
    if (EasyChatInput_GetSearchInputLen(work->mwk)) {
        AppTaskMenuWindow_SetPalette(work->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE],
                                     work->taskMenuResource[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    } else {
        AppTaskMenuWindow_SetPalette(work->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE],
                                     work->taskMenuResource[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE_OFF,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
}

static void EasyChatInputViewMenu_StartSearchBackButton(EasyChatInputViewMenu *work) {
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        EasyChatInputViewMenu_FlashButton(work, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK, TRUE);
    }
}

static BOOL EasyChatInputViewMenu_WaitSearchBackButton(EasyChatInputViewMenu *work) {
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        if (EasyChatInputViewMenu_IsFlashFinished(work, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK)) {
            return TRUE;
        }
        return FALSE;
    }
    return TRUE;
}

static void EasyChatInputViewMenu_StartCategoryModeButton(EasyChatInputViewMenu *work) {
    EasyChatInputViewMenu_SetTypeButtonAnim(work, EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE, TRUE);
}

static BOOL EasyChatInputViewMenu_WaitCategoryModeButton(EasyChatInputViewMenu *work) {
    if (!CellActor_IsAnimActive(work->typeButtons[EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE])) {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewMenu_EndCategoryModeButton(EasyChatInputViewMenu *work) {
    EasyChatInputViewMenu_SetTypeButtonAnim(work, EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE, FALSE);
}

static void EasyChatInputViewMenu_StartSearchEraseButton(EasyChatInputViewMenu *work) {
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        EasyChatInputViewMenu_FlashButton(work, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE, TRUE);
    }
}

static BOOL EasyChatInputViewMenu_WaitSearchEraseButton(EasyChatInputViewMenu *work) {
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        if (EasyChatInputViewMenu_IsFlashFinished(work, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE)) {
            AppTaskMenuWindow_ResetFlash(work->buttons[EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE]);
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewMenu_StartSearchSubmitButton(EasyChatInputViewMenu *work) {
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        EasyChatInputViewMenu_FlashButton(work, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT, TRUE);
    }
}

static BOOL EasyChatInputViewMenu_WaitSearchSubmitButton(EasyChatInputViewMenu *work) {
    if (EasyChatInput_GetCategoryMode(work->mwk) == EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL) {
        return EasyChatInputViewMenu_IsFlashFinished(work, EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT) ? TRUE : FALSE;
    }
    return TRUE;
}

void EasyChatInputViewMenu_StartButton(EasyChatInputViewMenu *work, u32 button) {
    switch (button) {
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_BACK:
        EasyChatInputViewMenu_StartSearchBackButton(work);
        break;
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE:
        EasyChatInputViewMenu_StartCategoryModeButton(work);
        break;
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_ERASE:
        EasyChatInputViewMenu_StartSearchEraseButton(work);
        break;
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_SUBMIT:
        EasyChatInputViewMenu_StartSearchSubmitButton(work);
        break;
    }
}

void EasyChatInputViewMenu_SetSentenceArrow(EasyChatInputViewMenu *work, u32 which) {
    switch (which) {
    case EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_PREVIOUS:
        EasyChatInputViewMenu_SetTypeButtonAnim(work, 0, TRUE);
        break;
    case EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_NEXT:
        EasyChatInputViewMenu_SetTypeButtonAnim(work, 6, TRUE);
        break;
    }
}

BOOL EasyChatInputViewMenu_WaitButton(EasyChatInputViewMenu *work, u32 button) {
    switch (button) {
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_BACK:
        return EasyChatInputViewMenu_WaitSearchBackButton(work);
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE:
        return EasyChatInputViewMenu_WaitCategoryModeButton(work);
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_ERASE:
        return EasyChatInputViewMenu_WaitSearchEraseButton(work);
    case EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_SUBMIT:
        return EasyChatInputViewMenu_WaitSearchSubmitButton(work);
    }
    return TRUE;
}

void EasyChatInputViewMenu_EndButton(EasyChatInputViewMenu *work, u32 button) {
    if (button == EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE) {
        EasyChatInputViewMenu_EndCategoryModeButton(work);
    }
}

void EasyChatInputViewMenu_SetCursor(EasyChatInputViewMenu *work, u8 pos, BOOL active) {
    int i;

    if (work->buttons[pos] != NULL) {
        for (i = 0; i < 3; i++) {
            if (work->buttons[i] != NULL) {
                AppTaskMenuWindow_SetActive(work->buttons[i], FALSE);
            }
        }
        AppTaskMenuWindow_SetActive(work->buttons[pos], active);
    }
}

void EasyChatInputViewMenu_FlashButton(EasyChatInputViewMenu *work, u8 pos, BOOL flash) {
    int i;

    for (i = 0; i < 3; i++) {
        if (work->buttons[i] != NULL) {
            AppTaskMenuWindow_SetActive(work->buttons[i], FALSE);
        }
    }
    if (work->buttons[pos] != NULL) {
        AppTaskMenuWindow_SetFlashing(work->buttons[pos], flash);
    }
}

BOOL EasyChatInputViewMenu_IsFlashFinished(EasyChatInputViewMenu *work, u8 pos) {
    return AppTaskMenuWindow_IsFlashFinished(work->buttons[pos]);
}

BOOL EasyChatInputViewMenu_StartReturn(EasyChatInputViewMenu *work) {
    if (CellActor_IsVisible(work->returnButton) && work->returnSequence == RETURN_SEQUENCE_NONE) {
        CellActor_SetSequence(work->returnButton, 9);
        work->returnSequence = RETURN_SEQUENCE_START;
        return TRUE;
    }
    return FALSE;
}

BOOL EasyChatInputViewMenu_WaitReturn(EasyChatInputViewMenu *work) {
    if (CellActor_IsVisible(work->returnButton) && work->returnSequence != RETURN_SEQUENCE_END) {
        return FALSE;
    }
    return TRUE;
}

static void EasyChatInputViewMenu_SetupTypeButtons(EasyChatInputViewMenu *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, HEAPID_EASY_CHAT_INPUT);
    int i;

    EasyChatInputView_GetObjResource(work->vwk, &work->typeButtonResource, 0, 0);
    work->typeButtonResource.chars =
        CellActorSystem_LoadChars(arc, 13, FALSE, CELL_ACTOR_VRAM_MAIN, HEAPID_EASY_CHAT_INPUT);
    work->typeButtonResource.cellAnims = CellActorSystem_LoadCellAnims(arc, 35, 41, HEAPID_EASY_CHAT_INPUT);
    GFL_ArcToolFree(arc);
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT; i++) {
        s16 x = i * 24;

        if (i == EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_CATEGORY_MODE) {
            x = 0;
        }
        work->typeButtons[i] =
            EasyChatInputView_AddActor(work->vwk, &work->typeButtonResource, x, 168, 0, NNS_G2D_VRAM_TYPE_2DMAIN);
        EasyChatInputViewMenu_SetTypeButtonAnim(work, i, FALSE);
        CellActor_SetVisible(work->typeButtons[i], FALSE);
    }
}

static void EasyChatInputViewMenu_FreeTypeButtons(EasyChatInputViewMenu *work) {
    int i;

    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_TYPE_BUTTON_COUNT; i++) {
        CellActor_Delete(work->typeButtons[i]);
    }
    CellActorSystem_FreeChars(work->typeButtonResource.chars);
    CellActorSystem_FreeCellAnims(work->typeButtonResource.cellAnims);
}

static void EasyChatInputViewMenu_SetTypeButtonAnim(EasyChatInputViewMenu *work, u32 button, BOOL on) {
    CellActor_SetSequence(work->typeButtons[button], sEasyChatInputViewMenuTypeButtonAnims[button][on]);
}

static void EasyChatInputViewMenu_SetupArrows(EasyChatInputViewMenu *work) {
    u8 i;

    for (i = 0; i < 2; i++) {
        const EasyChatInputViewMenuArrow *arrow = &sEasyChatInputViewMenuArrows[i];

        work->arrows[i] =
            EasyChatInputView_AddActor(work->vwk, &work->typeButtonResource, sEasyChatInputViewMenuArrows[i].x,
                                       arrow->y, 0, NNS_G2D_VRAM_TYPE_2DMAIN);
        CellActor_SetSequence(work->arrows[i], arrow->anim);
        CellActor_SetVisible(work->arrows[i], FALSE);
    }
}

static void EasyChatInputViewMenu_FreeArrows(EasyChatInputViewMenu *work) {
    u8 i;

    for (i = 0; i < 2; i++) {
        CellActor_Delete(work->arrows[i]);
    }
}

static void EasyChatInputViewMenu_SetupReturnButton(EasyChatInputViewMenu *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_EASY_CHAT_INPUT);
    CellActorSetup setup;

    work->returnPalette = CellActorSystem_LoadPlttRange(arc, AppMenuCommon_GetTouchBarPaletteFile(),
                                                        CELL_ACTOR_VRAM_MAIN, 0x180, 0, 3, HEAPID_EASY_CHAT_INPUT);
    work->returnChars = CellActorSystem_LoadChars(arc, AppMenuCommon_GetTouchBarCharFile(), FALSE, CELL_ACTOR_VRAM_MAIN,
                                                  HEAPID_EASY_CHAT_INPUT);
    work->returnCellAnims = CellActorSystem_LoadCellAnims(arc, AppMenuCommon_GetTouchBarCellFile(1),
                                                          AppMenuCommon_GetTouchBarAnimFile(1), HEAPID_EASY_CHAT_INPUT);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(setup));
    setup.x = 232;
    setup.y = 168;
    setup.sequence = 1;
    setup.priority = 0;
    setup.bgPriority = 3;
    work->returnButton =
        CellActor_Create(EasyChatInputView_GetActorUnit(work->vwk), work->returnChars, work->returnPalette,
                         work->returnCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, HEAPID_EASY_CHAT_INPUT);
    CellActor_SetAutoAnim(work->returnButton, TRUE);
    CellActor_SetVisible(work->returnButton, FALSE);
    work->returnSequence = RETURN_SEQUENCE_NONE;
}

static void EasyChatInputViewMenu_ShowReturnButton(EasyChatInputViewMenu *work) {
    CellActor_SetVisible(work->returnButton, TRUE);
    CellActor_SetSequence(work->returnButton, 1);
    work->returnSequence = RETURN_SEQUENCE_NONE;
}

static void EasyChatInputViewMenu_SetupSearchButtons(EasyChatInputViewMenu *work) {
    int i;

    for (i = 0; i < 3; i++) {
        AppTaskMenuItem *item = &work->items[i];

        work->items[i].str = GFL_MessageDataLoadStringBufferNew(work->messageData, i + 18);
        work->items[i].color = EASY_CHAT_INPUT_VIEW_MENU_TEXT_COLOR;
        work->items[i].type = i == EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK ? APP_TASKMENU_ITEM_RETURN : 0;
        work->buttons[i] =
            AppTaskMenuWindow_Create(work->taskMenuResource[i], item, i * 9 + 5, 21, 9, HEAPID_EASY_CHAT_INPUT);
        AppTaskMenuWindow_SetPalette(work->buttons[i], work->taskMenuResource[i],
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_PALETTE, EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_1,
                                     EASY_CHAT_INPUT_VIEW_MENU_BUTTON_COLOR_2);
    }
    EasyChatInputViewMenu_UpdateSearchButtons(work);
    GFL_BGSystemLoadScript(0);
}

static void EasyChatInputViewMenu_SetupColors(EasyChatInputViewMenu *work) {
    NNSG2dPaletteData *palette;
    void *buf = GFL_G2DIOReadNCLR(ARCID_PMSI, 7, &palette, HEAPID_EASY_CHAT_INPUT);
    u16 *colors = palette->pRawData;

    MI_CpuCopy8(&colors[75], work->pulseFrom, sizeof(work->pulseFrom));
    MI_CpuCopy8(&colors[59], work->pulseTo, sizeof(work->pulseTo));
    GFL_HeapFree(buf);
    MI_CpuCopy8(work->pulseFrom, work->pulse, sizeof(work->pulse));
    work->pulseAngle = 0;
}

static void EasyChatInputViewMenu_FreeColors(EasyChatInputViewMenu *work) {
}

static void EasyChatInputViewMenu_UpdateColors(EasyChatInputViewMenu *work) {
    fx16 ratio;
    u8 i;

    if (work->pulseAngle + 0x400 >= 0x10000) {
        work->pulseAngle = work->pulseAngle - 0xfc00;
    } else {
        work->pulseAngle = work->pulseAngle + 0x400;
    }
    ratio = (FX_CosIdx(work->pulseAngle) + FX32_ONE) / 2;
    for (i = 0; i < EASY_CHAT_INPUT_VIEW_MENU_PULSE_COLOR_COUNT; i++) {
        u8 fromR = work->pulseFrom[i] & GX_RGB_R_MASK;
        u8 fromG = (work->pulseFrom[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 fromB = (work->pulseFrom[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 toR = work->pulseTo[i] & GX_RGB_R_MASK;
        u8 toG = (work->pulseTo[i] & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 toB = (work->pulseTo[i] & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 r = fromR + (((toR - fromR) * ratio) >> FX32_SHIFT);
        u8 g = fromG + (((toG - fromG) * ratio) >> FX32_SHIFT);
        u8 b = fromB + (((toB - fromB) * ratio) >> FX32_SHIFT);

        work->pulse[i] = GX_RGB(r, g, b);
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 0x56, work->pulse, sizeof(work->pulse));
}

static void EasyChatInputViewMenu_StartTypeButtonPulse(EasyChatInputViewMenu *work, u32 button) {
    CellActor_SetPalette(work->typeButtons[button], 2, 1);
    MI_CpuCopy8(work->pulseFrom, work->pulse, sizeof(work->pulse));
    work->pulseAngle = 0;
}

static void EasyChatInputViewMenu_EndTypeButtonPulse(EasyChatInputViewMenu *work, u32 button) {
    CellActor_SetPalette(work->typeButtons[button], 6, 1);
}
