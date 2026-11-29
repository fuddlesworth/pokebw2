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
int *EasyChatInput_GetKeyModePtr(const EasyChatInputWork *work);
u32 EasyChatInput_GetInputMode(const EasyChatInputWork *work);
u16 EasyChatInput_GetSentenceType(const EasyChatInputWork *work);
// The word at a place of the sentence, or the word being written
u16 EasyChatInput_GetEditWord(const EasyChatInputWork *work, u32 index);
// The sentence's text, with its words as commands
StringBuf *EasyChatInput_GetEditSourceString(const EasyChatInputWork *work, HeapID heapId);
// Whether the categories are listed by initial instead of by group
u32 EasyChatInput_GetCategoryMode(const EasyChatInputWork *work);
u32 EasyChatInput_GetEditAreaCursorPosition(const EasyChatInputWork *work);
u32 EasyChatInput_GetButtonCursorPosition(const EasyChatInputWork *work);
u32 EasyChatInput_GetCategoryCursorPosition(const EasyChatInputWork *work);
// Where the categories' cursor was before the erase button was pressed
u32 EasyChatInput_GetCategoryPositionSaved(const EasyChatInputWork *work);
// The words of the chosen group or of the search, and the two places of the word window's buttons
u32 EasyChatInput_GetCategoryWordMax(const EasyChatInputWork *work);
void EasyChatInput_GetCategoryWord(const EasyChatInputWork *work, u32 index, StringBuf *buf);
u32 EasyChatInput_GetWordWindowCursorPosition(const EasyChatInputWork *work);
int EasyChatInput_GetWordWindowScrollVector(const EasyChatInputWork *work);
// Numeric line positions; the original BOOL return types are preserved.
BOOL EasyChatInput_GetWordWindowTopLine(const EasyChatInputWork *work);
BOOL EasyChatInput_GetWordWinScrollMax(const EasyChatInputWork *work);
BOOL EasyChatInput_HasStartSentence(const EasyChatInputWork *work);
TCBManager *EasyChatInput_GetTCBManager(const EasyChatInputWork *work);
// The word window's first line and its last first line
void EasyChatInput_GetWordWindowScroll(const EasyChatInputWork *work, u16 *top, u16 *scrollMax);
// Whether every word of the sentence is filled in
BOOL EasyChatInput_IsEditComplete(const EasyChatInputWork *work);
// The search's letters and results, through pmsi_search.c
void EasyChatInput_GetSearchInputString(const EasyChatInputWork *work, StringBuf *buf);
void EasyChatInput_ResetSearch(const EasyChatInputWork *work);
u32 EasyChatInput_GetSearchResultCount(const EasyChatInputWork *work);
u32 EasyChatInput_GetSearchInputLen(const EasyChatInputWork *work);
void EasyChatInput_GetSearchResultString(const EasyChatInputWork *work, u32 index, StringBuf *buf);
// Puts the categories' cursor on the first category
void EasyChatInput_ResetCategoryPosition(EasyChatInputWork *work);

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
