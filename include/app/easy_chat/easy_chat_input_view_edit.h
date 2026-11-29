#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_EDIT_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_EDIT_H

#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/input/input_touch_panel.h"
#include "struct_decls.h"

// The phrase input's edit area, the sentence being written, drawn on both screens, of overlay 185's pmsiv_edit.c.
// The names are ours, guessed

PMSIVEdit *EasyChatInputViewEdit_Create(PMSInputView *vwk, const PMSInputWork *mwk, const PMSInputData *dwk);
void EasyChatInputViewEdit_Delete(PMSIVEdit *work);
void EasyChatInputViewEdit_SetupGraphicDatas(PMSIVEdit *work, ArcTool *arc);
// Scrolls the edit area up or back down on the lower screen
void EasyChatInputViewEdit_ScrollSet(PMSIVEdit *work, BOOL up);
BOOL EasyChatInputViewEdit_ScrollWait(PMSIVEdit *work);
// Draws the sentence or the words again
void EasyChatInputViewEdit_UpdateEditArea(PMSIVEdit *work);
// The touch rectangle of a word of the sentence
void EasyChatInputViewEdit_GetWordArea(PMSIVEdit *work, TouchRect *rect, u32 index);
u32 EasyChatInputViewEdit_GetWordCount(PMSIVEdit *work);
// Which of the sentence's words a word place of the area is
u16 EasyChatInputViewEdit_GetWordIndex(PMSIVEdit *work, u32 index);
void EasyChatInputViewEdit_StopCursor(PMSIVEdit *work);
void EasyChatInputViewEdit_ActiveCursor(PMSIVEdit *work);
void EasyChatInputViewEdit_VisibleCursor(PMSIVEdit *work, BOOL visible);
void EasyChatInputViewEdit_StopArrow(PMSIVEdit *work);
void EasyChatInputViewEdit_ActiveArrow(PMSIVEdit *work);
void EasyChatInputViewEdit_MoveCursor(PMSIVEdit *work, u32 pos);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_EDIT_H
