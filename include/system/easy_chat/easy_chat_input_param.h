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
EasyChatInputParam *EasyChatInputParam_Create(u32 mode, u32 unused, const EasyChatData *sentence, BOOL hasNumbers,
                                              SaveControl *save, u32 heapId);
void EasyChatInputParam_Free(EasyChatInputParam *param);
void EasyChatInputParam_SetWord(EasyChatInputParam *param, u16 word);
void EasyChatInputParam_SetSentence(EasyChatInputParam *param, const EasyChatData *sentence);
BOOL EasyChatInputParam_IsCanceled(const EasyChatInputParam *param);
BOOL EasyChatInputParam_IsChanged(const EasyChatInputParam *param);
u16 EasyChatInputParam_GetWord(const EasyChatInputParam *param);
void EasyChatInputParam_GetWords(const EasyChatInputParam *param, u16 *words);
void EasyChatInputParam_GetSentence(const EasyChatInputParam *param, EasyChatData *sentence);
u32 EasyChatInputParam_GetMode(const EasyChatInputParam *param);
PokemonDexSave *EasyChatInputParam_GetPokemonDex(const EasyChatInputParam *param);
EasyChatWordSave *EasyChatInputParam_GetWordSave(const EasyChatInputParam *param);
BOOL EasyChatInputParam_AreMovesEnabled(const EasyChatInputParam *param);
BOOL EasyChatInputParam_HasStartSentence(const EasyChatInputParam *param);
BOOL EasyChatInputParam_HasNumbers(const EasyChatInputParam *param);
// The result, in words or sentence by the mode
void EasyChatInputParam_GetResult(const EasyChatInputParam *param, u16 *words, EasyChatData *sentence);
// Sets the result and whether it differs from the starting value
void EasyChatInputParam_SetResult(EasyChatInputParam *param, const u16 *words, const EasyChatData *sentence);
BOOL EasyChatInputParam_IsUsingTouch(const EasyChatInputParam *param);
void EasyChatInputParam_SetUsingTouch(EasyChatInputParam *param, BOOL touch);

#endif // POKEBW2_SYSTEM_EASY_CHAT_EASY_CHAT_INPUT_PARAM_H
