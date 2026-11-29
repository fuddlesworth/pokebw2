#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_WORD_WINDOW_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_WORD_WINDOW_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "struct_decls.h"

// The phrase input's word window, the list of a category's words on BG2 with its cursor and scroll bar, of overlay
// 185's pmsiv_wordwin.c. The names are ours, guessed

PMSIVWordWin *EasyChatInputViewWordWindow_Create(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk);
void EasyChatInputViewWordWindow_Delete(PMSIVWordWin *wk);
void EasyChatInputViewWordWindow_SetupGraphicDatas(PMSIVWordWin *wk);
// Draws the first words, or the words from a line on
void EasyChatInputViewWordWindow_SetupWords(PMSIVWordWin *wk);
void EasyChatInputViewWordWindow_RedrawWords(PMSIVWordWin *wk, u32 top);
// Shows the window over the categories, and hides it
void EasyChatInputViewWordWindow_StartFadeIn(PMSIVWordWin *wk);
BOOL EasyChatInputViewWordWindow_WaitFadeIn(PMSIVWordWin *wk);
void EasyChatInputViewWordWindow_StartFadeOut(PMSIVWordWin *wk);
BOOL EasyChatInputViewWordWindow_WaitFadeOut(PMSIVWordWin *wk);
void EasyChatInputViewWordWindow_VisibleCursor(PMSIVWordWin *wk, BOOL visible);
void EasyChatInputViewWordWindow_MoveCursor(PMSIVWordWin *wk, u32 pos);
// Scrolls the words by lines
void EasyChatInputViewWordWindow_StartScroll(PMSIVWordWin *wk, int vector);
BOOL EasyChatInputViewWordWindow_WaitScroll(PMSIVWordWin *wk);
// The scroll bar's place, and whether it is shown
BOOL EasyChatInputViewWordWindow_GetScrollBarPosition(PMSIVWordWin *wk, CellActorPosition *pos);
void EasyChatInputViewWordWindow_SetScrollBar(PMSIVWordWin *wk, u32 top, u32 scrollMax);
void EasyChatInputViewWordWindow_SetScrollBarY(PMSIVWordWin *wk, u32 y);
// The line the scroll bar points at
u32 EasyChatInputViewWordWindow_GetScrollBarLine(PMSIVWordWin *wk, u32 scrollMax);
// Plays the cursor's animation of a word chosen
void EasyChatInputViewWordWindow_StartCursorDecide(PMSIVWordWin *wk, u32 pos);
BOOL EasyChatInputViewWordWindow_WaitCursorDecide(PMSIVWordWin *wk);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_WORD_WINDOW_H
