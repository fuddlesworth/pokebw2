#ifndef POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_INPUT_PARAM_H
#define POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_INPUT_PARAM_H

#include "types.h"
#include "struct_decls.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/save_data/save_data_save_control.h"

// The parameters of the sentence input screen (pmsi_param.c): what it edits, one word, two words or a sentence, the
// starting value and, once it closes, the result

enum {
    EASY_CHAT_INPUT_MODE_WORD,
    EASY_CHAT_INPUT_MODE_DOUBLE_WORD,
    EASY_CHAT_INPUT_MODE_SENTENCE,
};

// sentence is the starting sentence in EASY_CHAT_INPUT_MODE_SENTENCE, or NULL for an empty one; unused is always 0
PMSIParam *EasyChatInputParam_Create(u32 mode, u32 unused, const PMSData *sentence, BOOL hasNumbers, SaveControl *save,
                                     u32 heapId);
void EasyChatInputParam_Free(PMSIParam *param);
void EasyChatInputParam_SetWord(PMSIParam *param, u16 word);
void EasyChatInputParam_SetSentence(PMSIParam *param, const PMSData *sentence);
BOOL EasyChatInputParam_IsCanceled(const PMSIParam *param);
BOOL EasyChatInputParam_IsChanged(const PMSIParam *param);
u16 EasyChatInputParam_GetWord(const PMSIParam *param);
void EasyChatInputParam_GetWords(const PMSIParam *param, u16 *words);
void EasyChatInputParam_GetSentence(const PMSIParam *param, PMSData *sentence);
u32 EasyChatInputParam_GetMode(const PMSIParam *param);
PokeDexSave *EasyChatInputParam_GetPokemonDex(const PMSIParam *param);
PMSWordSave *EasyChatInputParam_GetWordSave(const PMSIParam *param);
BOOL EasyChatInputParam_AreMovesEnabled(const PMSIParam *param);
BOOL EasyChatInputParam_HasStartSentence(const PMSIParam *param);
BOOL EasyChatInputParam_HasNumbers(const PMSIParam *param);
// The result, in words or sentence by the mode
void EasyChatInputParam_GetResult(const PMSIParam *param, u16 *words, PMSData *sentence);
// Sets the result and whether it differs from the starting value
void EasyChatInputParam_SetResult(PMSIParam *param, const u16 *words, const PMSData *sentence);
BOOL EasyChatInputParam_IsUsingTouch(const PMSIParam *param);
void EasyChatInputParam_SetUsingTouch(PMSIParam *param, BOOL touch);

#endif // POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_INPUT_PARAM_H
