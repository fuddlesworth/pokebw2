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
void EasyChatInputViewCategory_Delete(PMSIVCategory *work);
void EasyChatInputViewCategory_SetupGraphicDatas(PMSIVCategory *work, ArcTool *arc);
void EasyChatInputViewCategory_VisibleCursor(PMSIVCategory *work, BOOL visible);
void EasyChatInputViewCategory_MoveCursor(PMSIVCategory *work, u32 pos);
// Brightens the categories, and darkens them again
void EasyChatInputViewCategory_StartEnableBG(PMSIVCategory *work);
BOOL EasyChatInputViewCategory_WaitEnableBG(PMSIVCategory *work);
void EasyChatInputViewCategory_StartDisableBG(PMSIVCategory *work);
BOOL EasyChatInputViewCategory_WaitDisableBG(PMSIVCategory *work);
void EasyChatInputViewCategory_SetDisableBG(PMSIVCategory *work);
void EasyChatInputViewCategory_StartBrightDown(PMSIVCategory *work);
BOOL EasyChatInputViewCategory_WaitBrightDown(PMSIVCategory *work);
// Fades the categories out and in, for the word window
void EasyChatInputViewCategory_StartFadeOut(PMSIVCategory *work);
BOOL EasyChatInputViewCategory_WaitFadeOut(PMSIVCategory *work);
void EasyChatInputViewCategory_StartFadeIn(PMSIVCategory *work);
BOOL EasyChatInputViewCategory_WaitFadeIn(PMSIVCategory *work);
// Shows the groups or the initials, by the input's category mode
void EasyChatInputViewCategory_ChangeModeBG(PMSIVCategory *work);
void EasyChatInputViewCategory_ChangeModeScreen(PMSIVCategory *work);
BOOL EasyChatInputViewCategory_WaitModeChange(PMSIVCategory *work);
void EasyChatInputViewCategory_PrintSearchInput(PMSIVCategory *work);
// Scrolls the search's results in, printed, or out
void EasyChatInputViewCategory_StartResultList(PMSIVCategory *work, BOOL show);
BOOL EasyChatInputViewCategory_WaitResultList(PMSIVCategory *work, BOOL show);
// Plays the cursor's animation of a category chosen
void EasyChatInputViewCategory_StartCursorDecide(PMSIVCategory *work, u32 pos);
BOOL EasyChatInputViewCategory_WaitCursorDecide(PMSIVCategory *work);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_CATEGORY_H
