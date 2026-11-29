#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_INITIAL_DATA_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_INITIAL_DATA_H

#include "types.h"
#include "gfl/text/text_string_buffer.h"

// The initials that the phrase input sorts words by, A to Z and the others, and where their buttons are, of overlay
// 185. The ROM doesn't name this file; pmsi_initial_data.c is a guess after its neighbors. The names are ours, guessed

u32 EasyChatInputInitial_GetCount(void);
// The initial's letter
void EasyChatInputInitial_GetString(u32 initial, StringBuf *buf);
u16 EasyChatInputInitial_GetCode(u32 initial);
// Where the initial's button is
void EasyChatInputInitial_GetPosition(u32 initial, u32 *x, u32 *y);
// The initials next to it, for the cursor, or a button above or below the grid
#define EASY_CHAT_INPUT_INITIAL_POSITION_BUTTON_0 0xfc
#define EASY_CHAT_INPUT_INITIAL_POSITION_BUTTON_1 0xfd
#define EASY_CHAT_INPUT_INITIAL_POSITION_BUTTON_2 0xfe
u32 EasyChatInputInitial_GetUp(u32 initial);
u32 EasyChatInputInitial_GetDown(u32 initial);
u32 EasyChatInputInitial_GetLeft(u32 initial);
u32 EasyChatInputInitial_GetRight(u32 initial);
u32 EasyChatInputInitial_GetBottom(u32 initial);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_INITIAL_DATA_H
