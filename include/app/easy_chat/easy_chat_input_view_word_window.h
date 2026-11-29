#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_WORD_WINDOW_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_WORD_WINDOW_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "struct_decls.h"

// The phrase input's word window, the list of a category's words on BG2 with its cursor and scroll bar, of overlay
// 185's pmsiv_wordwin.c. The names are ours, guessed

EasyChatInputViewWordWindow *EasyChatInputViewWordWindow_Create(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                                                const EasyChatInputData *dwk);
void EasyChatInputViewWordWindow_Delete(EasyChatInputViewWordWindow *work);
void EasyChatInputViewWordWindow_SetupGraphicDatas(EasyChatInputViewWordWindow *work);
// Draws the first words, or the words from a line on
void EasyChatInputViewWordWindow_SetupWords(EasyChatInputViewWordWindow *work);
void EasyChatInputViewWordWindow_RedrawWords(EasyChatInputViewWordWindow *work, u32 top);
// Shows the window over the categories, and hides it
void EasyChatInputViewWordWindow_StartFadeIn(EasyChatInputViewWordWindow *work);
BOOL EasyChatInputViewWordWindow_WaitFadeIn(EasyChatInputViewWordWindow *work);
void EasyChatInputViewWordWindow_StartFadeOut(EasyChatInputViewWordWindow *work);
BOOL EasyChatInputViewWordWindow_WaitFadeOut(EasyChatInputViewWordWindow *work);
void EasyChatInputViewWordWindow_VisibleCursor(EasyChatInputViewWordWindow *work, BOOL visible);
void EasyChatInputViewWordWindow_MoveCursor(EasyChatInputViewWordWindow *work, u32 pos);
// Scrolls the words by lines
void EasyChatInputViewWordWindow_StartScroll(EasyChatInputViewWordWindow *work, int vector);
BOOL EasyChatInputViewWordWindow_WaitScroll(EasyChatInputViewWordWindow *work);
// The scroll bar's place, and whether it is shown
BOOL EasyChatInputViewWordWindow_GetScrollBarPosition(EasyChatInputViewWordWindow *work, CellActorPosition *pos);
void EasyChatInputViewWordWindow_SetScrollBar(EasyChatInputViewWordWindow *work, u32 top, u32 scrollMax);
void EasyChatInputViewWordWindow_SetScrollBarY(EasyChatInputViewWordWindow *work, u32 y);
// The line the scroll bar points at
u32 EasyChatInputViewWordWindow_GetScrollBarLine(EasyChatInputViewWordWindow *work, u32 scrollMax);
// Plays the cursor's animation of a word chosen
void EasyChatInputViewWordWindow_StartCursorDecide(EasyChatInputViewWordWindow *work, u32 pos);
BOOL EasyChatInputViewWordWindow_WaitCursorDecide(EasyChatInputViewWordWindow *work);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_WORD_WINDOW_H
