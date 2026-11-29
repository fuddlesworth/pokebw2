#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"

// The phrase input, overlay 185's pms_input.c: the work that the view and the screens' parts read. The names are
// ours, guessed

// The proc's functions, which overlay 215's own table also points at
BOOL EasyChatInput_Init(GameProc *proc, u32 *state, void *param, void *work);
BOOL EasyChatInput_Main(GameProc *proc, u32 *state, void *param, void *work);
BOOL EasyChatInput_Exit(GameProc *proc, u32 *state, void *param, void *work);

// Where the input is, keys or touch
int *EasyChatInput_GetKeyModePtr(const PMSInputWork *work);
u32 EasyChatInput_GetInputMode(const PMSInputWork *work);
u16 EasyChatInput_GetSentenceType(const PMSInputWork *work);
// The word at a place of the sentence, or the word being written
u16 EasyChatInput_GetEditWord(const PMSInputWork *work, u32 index);
// The sentence's text, with its words as commands
StrBuf *EasyChatInput_GetEditSourceString(const PMSInputWork *work, HeapID heapId);
// Whether the categories are listed by initial instead of by group
u32 EasyChatInput_GetCategoryMode(const PMSInputWork *work);
u32 EasyChatInput_GetEditAreaCursorPosition(const PMSInputWork *work);
u32 EasyChatInput_GetButtonCursorPosition(const PMSInputWork *work);
u32 EasyChatInput_GetCategoryCursorPosition(const PMSInputWork *work);
// Where the categories' cursor was before the erase button was pressed
u32 EasyChatInput_GetCategoryPositionSaved(const PMSInputWork *work);
// The words of the chosen group or of the search, and the two places of the word window's buttons
u32 EasyChatInput_GetCategoryWordMax(const PMSInputWork *work);
void EasyChatInput_GetCategoryWord(const PMSInputWork *work, u32 index, StrBuf *buf);
u32 EasyChatInput_GetWordWindowCursorPosition(const PMSInputWork *work);
int EasyChatInput_GetWordWindowScrollVector(const PMSInputWork *work);
// Numeric line positions; the original BOOL return types are preserved.
BOOL EasyChatInput_GetWordWindowTopLine(const PMSInputWork *work);
BOOL EasyChatInput_GetWordWinScrollMax(const PMSInputWork *work);
BOOL EasyChatInput_HasStartSentence(const PMSInputWork *work);
TCBManager *EasyChatInput_GetTCBManager(const PMSInputWork *work);
// The word window's first line and its last first line
void EasyChatInput_GetWordWindowScroll(const PMSInputWork *work, u16 *top, u16 *scrollMax);
// Whether every word of the sentence is filled in
BOOL EasyChatInput_IsEditComplete(const PMSInputWork *work);
// The search's letters and results, through pmsi_search.c
void EasyChatInput_GetSearchInputString(const PMSInputWork *work, StrBuf *buf);
void EasyChatInput_ResetSearch(const PMSInputWork *work);
u32 EasyChatInput_GetSearchResultCount(const PMSInputWork *work);
u32 EasyChatInput_GetSearchInputLen(const PMSInputWork *work);
void EasyChatInput_GetSearchResultString(const PMSInputWork *work, u32 index, StrBuf *buf);
// Puts the categories' cursor on the first category
void EasyChatInput_ResetCategoryPosition(PMSInputWork *work);

// Where the input is driven from
enum {
    KEY_MODE_KEY,
    KEY_MODE_TOUCH,
};

// The category list layout, shared by the input and its views.
enum {
    EASY_CHAT_INPUT_CATEGORY_MODE_GROUP = 0,
    EASY_CHAT_INPUT_CATEGORY_MODE_INITIAL = 1,
};

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_H
