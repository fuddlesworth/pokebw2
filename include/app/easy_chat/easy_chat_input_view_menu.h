#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_MENU_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_MENU_H

#include "types.h"
#include "struct_decls.h"

// The phrase input's buttons on the lower screen, of overlay 185's pmsiv_menu.c: the buttons of the edit area, of the
// categories and of the search, the row of sentence type buttons, and the return button. The names are ours, guessed

// The buttons that EasyChatInputViewMenu_StartButton and EasyChatInputViewMenu_WaitButton press
enum {
    EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_BACK,
    EASY_CHAT_INPUT_VIEW_MENU_ACTION_CATEGORY_MODE,
    EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_ERASE,
    EASY_CHAT_INPUT_VIEW_MENU_ACTION_SEARCH_SUBMIT,
};

PMSIVMenu *EasyChatInputViewMenu_Create(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk);
void EasyChatInputViewMenu_Delete(PMSIVMenu *wk);
// Runs every frame
void EasyChatInputViewMenu_Main(PMSIVMenu *wk);
// The buttons of each part of the input
void EasyChatInputViewMenu_SetupEditButtons(PMSIVMenu *wk);
void EasyChatInputViewMenu_SetupCategoryButtons(PMSIVMenu *wk);
void EasyChatInputViewMenu_SetupWordWindowButtons(PMSIVMenu *wk);
void EasyChatInputViewMenu_UpdateSentenceType(PMSIVMenu *wk);
void EasyChatInputViewMenu_UpdateEditButtons(PMSIVMenu *wk);
void EasyChatInputViewMenu_UpdateSearchButtons(PMSIVMenu *wk);
void EasyChatInputViewMenu_StartButton(PMSIVMenu *wk, u32 button);
// Selects the previous or next sentence arrow
void EasyChatInputViewMenu_SetSentenceArrow(PMSIVMenu *wk, u32 which);
BOOL EasyChatInputViewMenu_WaitButton(PMSIVMenu *wk, u32 button);
void EasyChatInputViewMenu_EndButton(PMSIVMenu *wk, u32 button);
void EasyChatInputViewMenu_SetCursor(PMSIVMenu *wk, u8 pos, BOOL active);
void EasyChatInputViewMenu_FlashButton(PMSIVMenu *wk, u8 pos, BOOL flash);
BOOL EasyChatInputViewMenu_IsFlashFinished(PMSIVMenu *wk, u8 pos);
// Plays the return button's animation, if it is shown and still
BOOL EasyChatInputViewMenu_StartReturn(PMSIVMenu *wk);
BOOL EasyChatInputViewMenu_WaitReturn(PMSIVMenu *wk);

// Search button slots and matching touch rectangles; separate from the action IDs above.
enum {
    EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_SUBMIT = 0,
    EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_ERASE = 1,
    EASY_CHAT_INPUT_VIEW_SEARCH_SLOT_BACK = 2,
};

// The direction selected by SetSentenceArrow.
enum {
    EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_PREVIOUS = 0,
    EASY_CHAT_INPUT_VIEW_SENTENCE_ARROW_NEXT = 1,
};

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_MENU_H
