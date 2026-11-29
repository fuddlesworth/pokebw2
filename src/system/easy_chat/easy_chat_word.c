// The ROM names this file pms_word.c.
#include "types.h"
#include "constants/abilities.h"
#include "constants/arc.h"
#include "constants/language.h"
#include "constants/moves.h"
#include "constants/pms_words.h"
#include "constants/text_banks.h"
#include "constants/types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/save_data/save_data_save_control.h"

// The words that fill sentences, and the save block of sentences

#define EASY_CHAT_SAVE_SENTENCE_COUNT 20

struct EasyChatWordBank {
    u32 heapId;
    MessageData *messageData[EASY_CHAT_WORD_CATEGORY_COUNT];
};

struct EasyChatWordSave {
    u32 languageFlags;
    u32 padding4;
    EasyChatData sentences[EASY_CHAT_SAVE_SENTENCE_COUNT];
};

typedef struct {
    u8 language;
    // The language's bit in the flags
    u8 flag;
} EasyChatLanguageFlag;

// Groups of words that count as the same word
typedef struct {
    const u16 *words;
    int count;
} EasyChatWordGroup;

// The number of words in each category
static const u16 sCategoryWordCounts[EASY_CHAT_WORD_CATEGORY_COUNT] = {
    PMS_WORD_COUNT_SPECIES,  PMS_WORD_COUNT_MOVES,  PMS_WORD_COUNT_TYPES,      PMS_WORD_COUNT_ABILITIES,
    PMS_WORD_COUNT_TRAINER,  PMS_WORD_COUNT_PEOPLE, PMS_WORD_COUNT_GREETINGS,  PMS_WORD_COUNT_LIFESTYLE,
    PMS_WORD_COUNT_FEELINGS, PMS_WORD_COUNT_TERM,   PMS_WORD_COUNT_CONNECTION, PMS_WORD_COUNT_ANIMATED,
    PMS_WORD_COUNT_VOICE,
};

// The message file of each category
static const u16 sCategoryMessageFiles[EASY_CHAT_WORD_CATEGORY_COUNT] = {
    TEXT_BANK_SPECIES_NAMES_UPPER, TEXT_BANK_MOVE_NAMES_UPPER,     TEXT_BANK_TYPE_NAMES_UPPER,
    TEXT_BANK_ABILITY_NAMES_UPPER, TEXT_BANK_PMS_WORDS_TRAINER,    TEXT_BANK_PMS_WORDS_PEOPLE,
    TEXT_BANK_PMS_WORDS_GREETINGS, TEXT_BANK_PMS_WORDS_LIFESTYLE,  TEXT_BANK_PMS_WORDS_FEELINGS,
    TEXT_BANK_PMS_WORDS_TERM,      TEXT_BANK_PMS_WORDS_CONNECTION, TEXT_BANK_PMS_WORDS_ANIMATED,
    TEXT_BANK_PMS_WORDS_VOICE,
};

static const u16 sWordGroup0[] = { PMS_WORD_PEOPLE_YOU_2, PMS_WORD_PEOPLE_YOU };
static const u16 sWordGroup1[] = { PMS_WORD_PEOPLE_I_3, PMS_WORD_PEOPLE_I, PMS_WORD_PEOPLE_I_2, PMS_WORD_PEOPLE_I_4 };
static const u16 sWordGroup2[] = { PMS_WORD_PEOPLE_KIDS_2, PMS_WORD_PEOPLE_KIDS };
static const u16 sWordGroup3[] = { PMS_WORD_VOICE_OK_2, PMS_WORD_VOICE_OK };
static const u16 sWordGroup4[] = { PMS_WORD_VOICE_WOW_2, PMS_WORD_VOICE_WOW };
static const u16 sWordGroup5[] = { PMS_WORD_GREETINGS_WELCOME, PMS_WORD_GREETINGS_WELCOME_2 };
static const u16 sWordGroup6[] = { PMS_WORD_GREETINGS_HELLO_2, PMS_WORD_GREETINGS_HELLO };
static const u16 sWordGroup7[] = { PMS_WORD_TYPE(TYPE_PSYCHIC), PMS_WORD_MOVE(MOVE_PSYCHIC) };
static const u16 sWordGroup8[] = { PMS_WORD_FEELINGS_SIMPLE, PMS_WORD_ABILITY(ABILITY_SIMPLE) };
static const u16 sWordGroup9[] = { PMS_WORD_FEELINGS_NO_WAY, PMS_WORD_GREETINGS_NO_WAY };
static const u16 sWordGroup10[] = { PMS_WORD_FEELINGS_ANTICIPATION, PMS_WORD_ABILITY(ABILITY_ANTICIPATION) };
static const u16 sWordGroup11[] = { PMS_WORD_VOICE_HUH, PMS_WORD_VOICE_HUH_2 };
static const u16 sWordGroup12[] = { PMS_WORD_VOICE_HEY, PMS_WORD_VOICE_HEY_4 };

static const EasyChatWordGroup sWordGroups[] = {
    { sWordGroup0, NELEMS(sWordGroup0) },   { sWordGroup1, NELEMS(sWordGroup1) },
    { sWordGroup2, NELEMS(sWordGroup2) },   { sWordGroup3, NELEMS(sWordGroup3) },
    { sWordGroup4, NELEMS(sWordGroup4) },   { sWordGroup5, NELEMS(sWordGroup5) },
    { sWordGroup6, NELEMS(sWordGroup6) },   { sWordGroup7, NELEMS(sWordGroup7) },
    { sWordGroup8, NELEMS(sWordGroup8) },   { sWordGroup9, NELEMS(sWordGroup9) },
    { sWordGroup10, NELEMS(sWordGroup10) }, { sWordGroup11, NELEMS(sWordGroup11) },
    { sWordGroup12, NELEMS(sWordGroup12) },
};

static const EasyChatLanguageFlag sLanguageFlags[] = {
    { LANGUAGE_JAPANESE, 0 }, { LANGUAGE_ENGLISH, 1 }, { LANGUAGE_FRENCH, 2 }, { LANGUAGE_ITALIAN, 3 },
    { LANGUAGE_GERMAN, 4 },   { LANGUAGE_SPANISH, 5 }, { LANGUAGE_KOREAN, 6 },
};

EasyChatWordBank *EasyChatWordBank_Create(u32 heapId) {
    int i;
    EasyChatWordBank *bank = GFL_HeapAllocate(heapId, sizeof(EasyChatWordBank), FALSE, "pms_word.c", 50);

    for (i = 0; i < EASY_CHAT_WORD_CATEGORY_COUNT; i++) {
        bank->heapId = heapId;
        bank->messageData[i] = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, sCategoryMessageFiles[i], heapId);
    }
    return bank;
}

void EasyChatWordBank_Free(EasyChatWordBank *bank) {
    int i;

    for (i = 0; i < EASY_CHAT_WORD_CATEGORY_COUNT; i++) {
        GFL_MessageDataFree(bank->messageData[i]);
    }
    GFL_HeapFree(bank);
}

void EasyChatWordBank_LoadWord(EasyChatWordBank *bank, u16 word, StringBuf *stringBuffer) {
    u32 category;
    u32 index;

    EasyChatWord_GetMessage(word, &category, &index);
    GFL_MessageDataLoadStringBuffer(bank->messageData[category], index, stringBuffer);
}

void loadSayingToString(u16 saying, StringBuf *stringBuffer, HeapID heapId) {
    u32 fileId;
    u32 index;
    MessageData *messageData;

    if (saying != EASY_CHAT_WORD_NULL) {
        EasyChatWord_GetMessage(saying, &fileId, &index);
        // The category becomes its message file in place: a separate variable doesn't match
        fileId = sCategoryMessageFiles[fileId];
        messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, fileId, heapId);
        GFL_MessageDataLoadStringBuffer(messageData, index, stringBuffer);
        GFL_MessageDataFree(messageData);
    } else {
        GFL_StringBufClear(stringBuffer);
    }
}

u16 EasyChatWord_FromMessage(u16 fileId, u16 index) {
    u32 i;
    u16 base;
    u16 j;

    for (i = 0; i < EASY_CHAT_WORD_CATEGORY_COUNT; i++) {
        if (fileId == sCategoryMessageFiles[i]) {
            for (j = 0, base = 0; j < i; j++) {
                base += sCategoryWordCounts[j];
            }
            return base + index;
        }
    }
    return EASY_CHAT_WORD_NULL;
}

BOOL EasyChatWord_GetMessage(u32 word, u32 *category, u32 *index) {
    u32 i;
    u32 end;

    word &= EASY_CHAT_WORD_INDEX_MASK;
    end = 0;
    for (i = 0; i < EASY_CHAT_WORD_CATEGORY_COUNT; i++) {
        end += sCategoryWordCounts[i];
        if (word < end) {
            *category = i;
            *index = word - (end - sCategoryWordCounts[i]);
            return TRUE;
        }
    }
    return FALSE;
}

EasyChatData *EasyChatWordSave_GetSentence(EasyChatWordSave *save, int index) {
    return &save->sentences[index];
}

void EasyChatWordSave_SetSentence(EasyChatWordSave *save, int index, const EasyChatData *sentence) {
    if (index >= 0 && index < EASY_CHAT_SAVE_SENTENCE_COUNT) {
        MI_CpuCopy8(sentence, &save->sentences[index], sizeof(EasyChatData));
    }
}

u32 EasyChatWordSave_GetSize(void) {
    return sizeof(EasyChatWordSave);
}

void EasyChatWordSave_Init(EasyChatWordSave *save) {
    int i;
    int j;

    save->languageFlags = 0;
    save->padding4 = 0;
    for (i = 0; i < EASY_CHAT_SAVE_SENTENCE_COUNT; i++) {
        for (j = 0; j < EASY_CHAT_SENTENCE_WORD_MAX; j++) {
            save->sentences[i].words[j] = EASY_CHAT_WORD_NULL;
        }
    }
    for (i = 0; i < NELEMS(sLanguageFlags); i++) {
        if (sLanguageFlags[i].language == GAME_LANGUAGE) {
            EasyChatWordSave_SetLanguageFlag(save, sLanguageFlags[i].flag);
            break;
        }
    }
}

EasyChatWordSave *getDexBlkAddress(SaveControl *save) {
    return SaveControl_GetBlockPtr(save, SAVE_BLOCK_EASY_CHAT);
}

BOOL EasyChatWordSave_GetLanguageFlag(EasyChatWordSave *save, u32 bit) {
    return (save->languageFlags >> bit) & 1;
}

void EasyChatWordSave_SetLanguageFlag(EasyChatWordSave *save, u32 bit) {
    save->languageFlags |= 1 << bit;
}

BOOL EasyChatWord_AreEquivalent(u16 word, u16 other) {
    unsigned int i;
    int j;
    int k;

    if (word == other) {
        return TRUE;
    }
    for (i = 0; i < NELEMS(sWordGroups); i++) {
        for (j = 0; j < sWordGroups[i].count; j++) {
            if (word == sWordGroups[i].words[j]) {
                for (k = 0; k < sWordGroups[i].count; k++) {
                    if (other == sWordGroups[i].words[k]) {
                        return TRUE;
                    }
                }
                return FALSE;
            }
        }
    }
    return FALSE;
}
