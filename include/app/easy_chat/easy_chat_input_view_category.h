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

EasyChatInputViewCategory *EasyChatInputViewCategory_Create(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                                            const EasyChatInputData *dwk);
void EasyChatInputViewCategory_Delete(EasyChatInputViewCategory *work);
void EasyChatInputViewCategory_SetupGraphicDatas(EasyChatInputViewCategory *work, ArcTool *arc);
void EasyChatInputViewCategory_VisibleCursor(EasyChatInputViewCategory *work, BOOL visible);
void EasyChatInputViewCategory_MoveCursor(EasyChatInputViewCategory *work, u32 pos);
// Brightens the categories, and darkens them again
void EasyChatInputViewCategory_StartEnableBG(EasyChatInputViewCategory *work);
BOOL EasyChatInputViewCategory_WaitEnableBG(EasyChatInputViewCategory *work);
void EasyChatInputViewCategory_StartDisableBG(EasyChatInputViewCategory *work);
BOOL EasyChatInputViewCategory_WaitDisableBG(EasyChatInputViewCategory *work);
void EasyChatInputViewCategory_SetDisableBG(EasyChatInputViewCategory *work);
void EasyChatInputViewCategory_StartBrightDown(EasyChatInputViewCategory *work);
BOOL EasyChatInputViewCategory_WaitBrightDown(EasyChatInputViewCategory *work);
// Fades the categories out and in, for the word window
void EasyChatInputViewCategory_StartFadeOut(EasyChatInputViewCategory *work);
BOOL EasyChatInputViewCategory_WaitFadeOut(EasyChatInputViewCategory *work);
void EasyChatInputViewCategory_StartFadeIn(EasyChatInputViewCategory *work);
BOOL EasyChatInputViewCategory_WaitFadeIn(EasyChatInputViewCategory *work);
// Shows the groups or the initials, by the input's category mode
void EasyChatInputViewCategory_ChangeModeBG(EasyChatInputViewCategory *work);
void EasyChatInputViewCategory_ChangeModeScreen(EasyChatInputViewCategory *work);
BOOL EasyChatInputViewCategory_WaitModeChange(EasyChatInputViewCategory *work);
void EasyChatInputViewCategory_PrintSearchInput(EasyChatInputViewCategory *work);
// Scrolls the search's results in, printed, or out
void EasyChatInputViewCategory_StartResultList(EasyChatInputViewCategory *work, BOOL show);
BOOL EasyChatInputViewCategory_WaitResultList(EasyChatInputViewCategory *work, BOOL show);
// Plays the cursor's animation of a category chosen
void EasyChatInputViewCategory_StartCursorDecide(EasyChatInputViewCategory *work, u32 pos);
BOOL EasyChatInputViewCategory_WaitCursorDecide(EasyChatInputViewCategory *work);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_CATEGORY_H
