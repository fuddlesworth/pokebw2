// The ROM names this file pmsi_param.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_input_param.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/game/game_event_work.h"
#include "system/save_data/save_data_save_control.h"

// The parameters of the sentence input screen

struct EasyChatInputParam {
    u8 mode;
    // Set until a result is set
    u8 canceled;
    // Whether the result differs from the starting value
    u8 changed;
    // Whether moves can be picked as words, from event flag 0x960
    u8 movesEnabled : 1;
    u8 flag1 : 1;
    u8 hasStartSentence : 1;
    u8 hasNumbers : 1;
    u32 padding4;
    // Save block 0x36, the Pokédex
    PokemonDexSave *pokedex;
    EasyChatWordSave *wordSave;
    EasyChatData sentence;
    u16 words[EASY_CHAT_SENTENCE_WORD_MAX];
    u32 padding1C;
};

static BOOL IsSameAsStart(const EasyChatInputParam *param, const u16 *words, const EasyChatData *sentence);

EasyChatInputParam *EasyChatInputParam_Create(u32 mode, u32 unused, const EasyChatData *sentence, BOOL hasNumbers,
                                              SaveControl *save, u32 heapId) {
    EasyChatInputParam *param = GFL_HeapAllocate(heapId, sizeof(EasyChatInputParam), TRUE, "pmsi_param.c", 86);
    int i;

    param->mode = mode;
    param->pokedex = SaveControl_GetBlockPtr(save, SAVE_BLOCK_POKEDEX);
    param->wordSave = getDexBlkAddress(save);
    param->movesEnabled = EventWork_FlagGet(getConstDataBlock(save), 0x960);
    param->flag1 = FALSE;
    param->canceled = TRUE;
    param->changed = FALSE;
    param->hasNumbers = hasNumbers;
    if (mode == EASY_CHAT_INPUT_MODE_SENTENCE) {
        if (sentence == NULL) {
            EasyChatData_Init(&param->sentence, 0);
        } else {
            MI_CpuCopy8(sentence, &param->sentence, sizeof(EasyChatData));
            param->hasStartSentence = TRUE;
        }
    } else {
        for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
            param->words[i] = EASY_CHAT_WORD_NULL;
        }
    }
    return param;
}

void EasyChatInputParam_Free(EasyChatInputParam *param) {
    GFL_HeapFree(param);
}

void EasyChatInputParam_SetWord(EasyChatInputParam *param, u16 word) {
    param->words[0] = word;
}

void EasyChatInputParam_SetSentence(EasyChatInputParam *param, const EasyChatData *sentence) {
    param->sentence = *sentence;
}

BOOL EasyChatInputParam_IsCanceled(const EasyChatInputParam *param) {
    return param->canceled;
}

BOOL EasyChatInputParam_IsChanged(const EasyChatInputParam *param) {
    return param->changed;
}

u16 EasyChatInputParam_GetWord(const EasyChatInputParam *param) {
    return param->words[0];
}

void EasyChatInputParam_GetWords(const EasyChatInputParam *param, u16 *words) {
    words[0] = param->words[0];
    words[1] = param->words[1];
}

void EasyChatInputParam_GetSentence(const EasyChatInputParam *param, EasyChatData *sentence) {
    EasyChatData_Copy(sentence, &param->sentence);
}

u32 EasyChatInputParam_GetMode(const EasyChatInputParam *param) {
    return param->mode;
}

PokemonDexSave *EasyChatInputParam_GetPokemonDex(const EasyChatInputParam *param) {
    return param->pokedex;
}

EasyChatWordSave *EasyChatInputParam_GetWordSave(const EasyChatInputParam *param) {
    return param->wordSave;
}

BOOL EasyChatInputParam_AreMovesEnabled(const EasyChatInputParam *param) {
    return param->movesEnabled;
}

BOOL EasyChatInputParam_HasStartSentence(const EasyChatInputParam *param) {
    return param->hasStartSentence;
}

BOOL EasyChatInputParam_HasNumbers(const EasyChatInputParam *param) {
    return param->hasNumbers;
}

void EasyChatInputParam_GetResult(const EasyChatInputParam *param, u16 *words, EasyChatData *sentence) {
    switch (param->mode) {
    case EASY_CHAT_INPUT_MODE_WORD:
        words[0] = param->words[0];
        break;
    case EASY_CHAT_INPUT_MODE_DOUBLE_WORD:
        words[0] = param->words[0];
        words[1] = param->words[1];
        break;
    case EASY_CHAT_INPUT_MODE_SENTENCE:
        *sentence = param->sentence;
        break;
    }
}

static BOOL IsSameAsStart(const EasyChatInputParam *param, const u16 *words, const EasyChatData *sentence) {
    switch (param->mode) {
    case EASY_CHAT_INPUT_MODE_WORD:
        if (words[0] == param->words[0]) {
            return TRUE;
        }
        return FALSE;
    case EASY_CHAT_INPUT_MODE_DOUBLE_WORD:
        if (words[0] == param->words[0] && words[1] == param->words[1]) {
            return TRUE;
        }
        return FALSE;
    case EASY_CHAT_INPUT_MODE_SENTENCE:
    default:
        return EasyChatData_Equals(&param->sentence, sentence);
    }
}

void EasyChatInputParam_SetResult(EasyChatInputParam *param, const u16 *words, const EasyChatData *sentence) {
    int i;

    param->changed = !IsSameAsStart(param, words, sentence);
    param->canceled = FALSE;
    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        param->words[i] = words[i];
    }
    param->sentence = *sentence;
}

BOOL EasyChatInputParam_IsUsingTouch(const EasyChatInputParam *param) {
    return GCTX_HIDIsUsingTouch();
}

void EasyChatInputParam_SetUsingTouch(EasyChatInputParam *param, BOOL touch) {
    GCTX_HIDSetUsingTouch(touch);
}
