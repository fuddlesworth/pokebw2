#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_CATEGORY_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_CATEGORY_H

#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "struct_decls.h"

// The phrase input's categories, of overlay 185's pmsiv_category.c: the buttons of the word groups or of the
// initials on BG1, the search's letters and its results on BG6, and their cursor. The names are ours, guessed

// The cursor's positions besides the categories: the three buttons, the last of which goes back
#define EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_0 0xfc
#define EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BUTTON_1 0xfd
#define EASY_CHAT_INPUT_VIEW_CATEGORY_POSITION_BACK 0xfe

// Not referenced
extern const u32 EASY_CHAT_INPUT_VIEW_CATEGORY_UNK_7198[3];

PMSIVCategory *EasyChatInputViewCategory_Create(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk);
void EasyChatInputViewCategory_Delete(PMSIVCategory *wk);
void EasyChatInputViewCategory_SetupGraphicDatas(PMSIVCategory *wk, ArcTool *arc);
void EasyChatInputViewCategory_VisibleCursor(PMSIVCategory *wk, BOOL visible);
void EasyChatInputViewCategory_MoveCursor(PMSIVCategory *wk, u32 pos);
// Brightens the categories, and darkens them again
void EasyChatInputViewCategory_StartEnableBG(PMSIVCategory *wk);
BOOL EasyChatInputViewCategory_WaitEnableBG(PMSIVCategory *wk);
void EasyChatInputViewCategory_StartDisableBG(PMSIVCategory *wk);
BOOL EasyChatInputViewCategory_WaitDisableBG(PMSIVCategory *wk);
void EasyChatInputViewCategory_SetDisableBG(PMSIVCategory *wk);
void EasyChatInputViewCategory_StartBrightDown(PMSIVCategory *wk);
BOOL EasyChatInputViewCategory_WaitBrightDown(PMSIVCategory *wk);
// Fades the categories out and in, for the word window
void EasyChatInputViewCategory_StartFadeOut(PMSIVCategory *wk);
BOOL EasyChatInputViewCategory_WaitFadeOut(PMSIVCategory *wk);
void EasyChatInputViewCategory_StartFadeIn(PMSIVCategory *wk);
BOOL EasyChatInputViewCategory_WaitFadeIn(PMSIVCategory *wk);
// Shows the groups or the initials, by the input's category mode
void EasyChatInputViewCategory_ChangeModeBG(PMSIVCategory *wk);
void EasyChatInputViewCategory_ChangeModeScreen(PMSIVCategory *wk);
BOOL EasyChatInputViewCategory_WaitModeChange(PMSIVCategory *wk);
void EasyChatInputViewCategory_PrintSearchInput(PMSIVCategory *wk);
// Scrolls the search's results in, printed, or out
void EasyChatInputViewCategory_StartResultList(PMSIVCategory *wk, BOOL show);
BOOL EasyChatInputViewCategory_WaitResultList(PMSIVCategory *wk, BOOL show);
// Plays the cursor's animation of a category chosen
void EasyChatInputViewCategory_StartCursorDecide(PMSIVCategory *wk, u32 pos);
BOOL EasyChatInputViewCategory_WaitCursorDecide(PMSIVCategory *wk);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_CATEGORY_H
