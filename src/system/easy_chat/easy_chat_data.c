#include "types.h"
#include "constants/abilities.h"
#include "constants/arc.h"
#include "constants/moves.h"
#include "constants/pms_words.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// Sentences with words filled in. The file's name is a guess: the ROM has no string for it

// The word a word that isn't valid is replaced with
#define EASY_CHAT_WORD_DEFAULT PMS_WORD_TERM_POKEMON
// The numbers a number word can be, from EASY_CHAT_NUMBER_MIN to below EASY_CHAT_NUMBER_END
#define EASY_CHAT_NUMBER_MIN 1
#define EASY_CHAT_NUMBER_END 11

static u32 GetSentenceWordCount(u16 type, u16 id, HeapID heapId);
static BOOL IsExcludedWord(u16 word);

static const u8 sSentenceCounts[EASY_CHAT_SENTENCE_TYPE_COUNT] = { 20, 20, 20, 20, 20, 21, 2 };

static const u16 sSentenceMessageFiles[EASY_CHAT_SENTENCE_TYPE_COUNT] = {
    TEXT_BANK_PMS_SENTENCE_TYPE_0, TEXT_BANK_PMS_SENTENCE_TYPE_1, TEXT_BANK_PMS_SENTENCE_TYPE_2,
    TEXT_BANK_PMS_SENTENCE_TYPE_3, TEXT_BANK_PMS_SENTENCE_TYPE_4, TEXT_BANK_PMS_SENTENCE_TYPE_5,
    TEXT_BANK_PMS_SENTENCE_TYPE_6,
};

void EasyChatData_Clear(EasyChatData *data) {
    int i;

    data->type = EASY_CHAT_WORD_NULL;
    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        data->words[i] = EASY_CHAT_WORD_NULL;
    }
}

void EasyChatData_Init(EasyChatData *data, u16 type) {
    int i;

    data->type = type;
    data->id = 0;
    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        data->words[i] = EASY_CHAT_WORD_NULL;
    }
}

void EasyChatData_InitWithSentence(EasyChatData *data, u16 type, u16 id) {
    EasyChatData_Init(data, type);
    EasyChatData_SetSentence(data, type, id);
}

void EasyChatData_InitPreset(EasyChatData *data, u32 preset) {
    switch (preset) {
    case 0:
        EasyChatData_Init(data, 1);
        data->id = 0;
        data->words[0] = PMS_WORD_GREETINGS_LETS_GO;
        break;
    case 1:
        EasyChatData_Init(data, 2);
        data->id = 0;
        data->words[0] = PMS_WORD_GREETINGS_THANKS;
        break;
    case 2:
        EasyChatData_Init(data, 3);
        data->id = 0;
        data->words[0] = PMS_WORD_FEELINGS_REGRET;
        break;
    case 3:
        EasyChatData_Init(data, 2);
        data->id = 13;
        data->words[0] = PMS_WORD_TRAINER_NO1;
        break;
    }
}

void EasyChatData_InitGreeting(EasyChatData *data) {
    EasyChatData_Init(data, 0);
    data->id = 1;
    data->words[0] = PMS_WORD_TRAINER_TRAINER;
}

StringBuf *EasyChatData_ToString(const EasyChatData *data, u32 heapId) {
    return EasyChatData_ToStringWithWords(data, heapId, EASY_CHAT_SENTENCE_WORD_MAX);
}

StringBuf *EasyChatData_ToStringWithWords(const EasyChatData *data, u32 heapId, int wordCount) {
    WordSet *wordSet = GFL_WordSetSystemCreateDefault(heapId);
    int i;
    MessageData *messageData;
    StringBuf *stringBuffer;
    StringBuf *sentence;

    for (i = 0; i < wordCount; i++) {
        if (data->words[i] != EASY_CHAT_WORD_NULL) {
            if ((data->words[i] >> EASY_CHAT_WORD_NUMBER_SHIFT) & 1) {
                WordSet_SetSlotMarkerFlag(wordSet, i, data->words[i] & EASY_CHAT_WORD_INDEX_MASK);
            } else {
                loadSayingForDisplay(wordSet, i, data->words[i]);
            }
        } else {
            WordSet_SetSlotMarkerFlag(wordSet, i, 1);
        }
    }
    messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, sSentenceMessageFiles[data->type], heapId);
    stringBuffer = GFL_StringBufCreate(0x100, heapId);
    sentence = GFL_MessageDataLoadStringBufferNew(messageData, data->id);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, sentence);
    GFL_StringBufFree(sentence);
    GFL_MessageDataFree(messageData);
    GFL_WordSetSystemFree(wordSet);
    return stringBuffer;
}

StringBuf *EasyChatData_GetSentenceString(const EasyChatData *data, u32 heapId) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, sSentenceMessageFiles[data->type], heapId);
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, data->id);

    GFL_MessageDataFree(messageData);
    return stringBuffer;
}

BOOL EasyChatData_IsNotEmpty(const EasyChatData *data) {
    return data->type != EASY_CHAT_WORD_NULL;
}

BOOL EasyChatData_IsComplete(const EasyChatData *data, HeapID heapId) {
    u32 count = GetSentenceWordCount(data->type, data->id, heapId);
    u32 i;

    for (i = 0; i < count; i++) {
        if (data->words[i] == EASY_CHAT_WORD_NULL) {
            return FALSE;
        }
    }
    return TRUE;
}

static u32 GetSentenceWordCount(u16 type, u16 id, HeapID heapId) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, sSentenceMessageFiles[type], heapId);
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, id);
    u32 count;

    GFL_MessageDataFree(messageData);
    count = GFL_StringCommandGetWordSetCommandCount(stringBuffer);
    GFL_StringBufFree(stringBuffer);
    return count;
}

u16 EasyChatData_GetWordIndex(const EasyChatData *data, u32 index) {
    u16 word = data->words[index];

    if (word == EASY_CHAT_WORD_NULL) {
        return EASY_CHAT_WORD_NULL;
    }
    return word & EASY_CHAT_WORD_INDEX_MASK;
}

u16 EasyChatData_GetWord(const EasyChatData *data, u32 index) {
    return data->words[index];
}

BOOL EasyChatData_IsWordNumber(const EasyChatData *data, u32 index) {
    return EasyChatWord_IsNumber(data->words[index]);
}

BOOL EasyChatWord_IsNumber(u16 word) {
    if (word == EASY_CHAT_WORD_NULL) {
        return FALSE;
    }
    return (word >> EASY_CHAT_WORD_NUMBER_SHIFT) & 1;
}

int EasyChatWord_GetNumber(u16 word) {
    return word & EASY_CHAT_WORD_INDEX_MASK;
}

u16 EasyChatData_GetType(const EasyChatData *data) {
    return data->type;
}

u16 EasyChatData_GetID(const EasyChatData *data) {
    return data->id;
}

BOOL EasyChatData_Equals(const EasyChatData *data, const EasyChatData *other) {
    int i;

    if (data->type != other->type || data->id != other->id) {
        return FALSE;
    }
    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        if (data->words[i] != other->words[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

void EasyChatData_Copy(EasyChatData *dest, const EasyChatData *src) {
    *dest = *src;
}

u32 EasyChatData_GetSentenceCount(u32 type) {
    if (type < EASY_CHAT_SENTENCE_TYPE_COUNT) {
        return sSentenceCounts[type];
    }
    return 0;
}

void EasyChatData_SetSentence(EasyChatData *data, u32 type, u32 id) {
    data->type = type;
    data->id = id;
}

void EasyChatData_SetWord(EasyChatData *data, u32 index, u16 word) {
    if (index < EASY_CHAT_SENTENCE_WORD_MAX) {
        data->words[index] = word;
    }
}

void EasyChatData_ClearUnusedWords(EasyChatData *data, HeapID heapId) {
    u32 i;

    for (i = GetSentenceWordCount(data->type, data->id, heapId); i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        data->words[i] = EASY_CHAT_WORD_NULL;
    }
}

BOOL EasyChatData_IsValid(const EasyChatData *data, u32 heapId) {
    u16 id;
    u32 count;
    u32 i;
    BOOL valid;
    u32 index;
    u32 category;

    if (data->type < EASY_CHAT_SENTENCE_TYPE_COUNT) {
        id = data->id;
        if (id < EasyChatData_GetSentenceCount(data->type)) {
            count = GetSentenceWordCount(data->type, id, HEAPID_TAIL(heapId));
            valid = TRUE;
            for (i = 0; i < count; i++) {
                if (EasyChatWord_IsNumber(data->words[i])) {
                    int number = EasyChatWord_GetNumber(data->words[i]);

                    if (number < EASY_CHAT_NUMBER_MIN || number >= EASY_CHAT_NUMBER_END) {
                        valid = FALSE;
                        break;
                    }
                } else if (!EasyChatWord_GetMessage(data->words[i], &category, &index)) {
                    valid = FALSE;
                    break;
                }
            }
            return valid;
        }
    }
    return FALSE;
}

BOOL EasyChatData_Validate(EasyChatData *data, BOOL allowEmpty, HeapID heapId) {
    BOOL valid = TRUE;
    u32 count;
    u32 i;

    if (data->type >= EASY_CHAT_SENTENCE_TYPE_COUNT || data->id >= EasyChatData_GetSentenceCount(data->type)) {
        valid = FALSE;
        data->type = 0;
        data->id = 0;
    }
    count = GetSentenceWordCount(data->type, data->id, HEAPID_TAIL(heapId));
    if (count > EASY_CHAT_SENTENCE_WORD_MAX) {
        count = EASY_CHAT_SENTENCE_WORD_MAX;
    }
    for (i = 0; i < count; i++) {
        if (!EasyChatWord_Validate(&data->words[i], allowEmpty, TRUE)) {
            valid = FALSE;
        }
    }
    return valid;
}

BOOL EasyChatWord_Validate(u16 *word, BOOL allowEmpty, BOOL allowNumber) {
    BOOL valid = TRUE;
    u32 index;
    u32 category;

    if (allowEmpty) {
        if (*word == EASY_CHAT_WORD_NULL) {
            return valid;
        }
    } else if (*word == EASY_CHAT_WORD_NULL) {
        *word = EASY_CHAT_WORD_DEFAULT;
        return FALSE;
    }
    if (EasyChatWord_IsNumber(*word)) {
        if (allowNumber) {
            int number = EasyChatWord_GetNumber(*word);

            if (number < EASY_CHAT_NUMBER_MIN || number >= EASY_CHAT_NUMBER_END) {
                *word = EASY_CHAT_WORD_DEFAULT;
                valid = FALSE;
            }
        } else {
            *word = EASY_CHAT_WORD_DEFAULT;
            valid = FALSE;
        }
    } else if (IsExcludedWord(*word) || !EasyChatWord_GetMessage(*word, &category, &index)) {
        *word = EASY_CHAT_WORD_DEFAULT;
        valid = FALSE;
    }
    return valid;
}

BOOL EasyChatNumber_Validate(int *number, BOOL allowZero) {
    BOOL valid = TRUE;

    if (allowZero) {
        if (*number == 0) {
            return valid;
        }
    } else if (*number == 0) {
        *number = EASY_CHAT_NUMBER_MIN;
        return FALSE;
    }
    if (*number < EASY_CHAT_NUMBER_MIN || *number >= EASY_CHAT_NUMBER_END) {
        *number = EASY_CHAT_NUMBER_MIN;
        valid = FALSE;
    }
    return valid;
}

// Words that sentences can't use
static BOOL IsExcludedWord(u16 word) {
    const u16 excluded[] = {
        PMS_WORD_SPECIES(SPECIES_NONE),   PMS_WORD_SPECIES_BAD_EGG,         PMS_WORD_SPECIES_EGG,
        PMS_WORD_MOVE(MOVE_NONE),         PMS_WORD_MOVE(MOVE_TECHNO_BLAST), PMS_WORD_MOVE(MOVE_RELIC_SONG),
        PMS_WORD_MOVE(MOVE_SECRET_SWORD), PMS_WORD_MOVE(MOVE_FREEZE_SHOCK), PMS_WORD_MOVE(MOVE_ICE_BURN),
        PMS_WORD_MOVE(MOVE_SNARL),        PMS_WORD_MOVE(MOVE_V_CREATE),     PMS_WORD_ABILITY(ABILITY_NONE)
    };
    u8 i;

    for (i = 0; i < NELEMS(excluded); i++) {
        if (word == excluded[i]) {
            return TRUE;
        }
    }
    return FALSE;
}
