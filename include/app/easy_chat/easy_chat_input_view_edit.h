#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_EDIT_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_EDIT_H

#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/input/input_touch_panel.h"
#include "struct_decls.h"

// The phrase input's edit area, the sentence being written, drawn on both screens, of overlay 185's pmsiv_edit.c.
// The names are ours, guessed

EasyChatInputViewEdit *EasyChatInputViewEdit_Create(EasyChatInputView *vwk, const EasyChatInputWork *mwk,
                                                    const EasyChatInputData *dwk);
void EasyChatInputViewEdit_Delete(EasyChatInputViewEdit *work);
void EasyChatInputViewEdit_SetupGraphicDatas(EasyChatInputViewEdit *work, ArcTool *arc);
// Scrolls the edit area up or back down on the lower screen
void EasyChatInputViewEdit_ScrollSet(EasyChatInputViewEdit *work, BOOL up);
BOOL EasyChatInputViewEdit_ScrollWait(EasyChatInputViewEdit *work);
// Draws the sentence or the words again
void EasyChatInputViewEdit_UpdateEditArea(EasyChatInputViewEdit *work);
// The touch rectangle of a word of the sentence
void EasyChatInputViewEdit_GetWordArea(EasyChatInputViewEdit *work, TouchRect *rect, u32 index);
u32 EasyChatInputViewEdit_GetWordCount(EasyChatInputViewEdit *work);
// Which of the sentence's words a word place of the area is
u16 EasyChatInputViewEdit_GetWordIndex(EasyChatInputViewEdit *work, u32 index);
void EasyChatInputViewEdit_StopCursor(EasyChatInputViewEdit *work);
void EasyChatInputViewEdit_ActiveCursor(EasyChatInputViewEdit *work);
void EasyChatInputViewEdit_VisibleCursor(EasyChatInputViewEdit *work, BOOL visible);
void EasyChatInputViewEdit_StopArrow(EasyChatInputViewEdit *work);
void EasyChatInputViewEdit_ActiveArrow(EasyChatInputViewEdit *work);
void EasyChatInputViewEdit_MoveCursor(EasyChatInputViewEdit *work, u32 pos);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_EDIT_H
