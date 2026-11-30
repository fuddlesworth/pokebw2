// The ROM names this file wordset.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
#include "constants/script_text_banks.h"
#include "constants/text_banks.h"
#include "entralink/funfest_mission/funfest_mission_data.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_country_region.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_species_names.h"
#include "pml/pml_trainer_tool.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_high_link.h"
#include "system/system_funfest_mission.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_word_set.h"
#include "tournament/world_tournament/world_tournament.h"

// Word sets: buffers of words that a message's word set commands are replaced by, such as names of Pokémon, items
// and moves, and numbers. Each buffer has a few attributes besides its string, one of which adds a layout command

typedef struct {
    u8 padding0;
    u8 padding1;
    u8 padding2;
    // The grammatical gender of the word, and whether it is plural
    u8 gender : 7;
    u8 plural : 1;
    // Whether the word gets a layout command in front of it
    u8 addLayoutCommand;
} WordSetAttribute;

typedef struct {
    WordSetAttribute attr;
    StringBuf *stringBuffer;
} WordSetBuf;

struct WordSet {
    u32 count;
    u32 heapId;
    WordSetBuf *bufs;
    // A buffer that each word is loaded to before it is copied
    StringBuf *tmp;
};

static void GFL_WordSetClearBufFlags(WordSetAttribute *attr);
static void GFL_WordSetClearBuf(WordSet *wordSet, u32 index);
static void GFL_WordSetCopyStringBuffer(WordSet *wordSet, u32 index, const StringBuf *stringBuffer,
                                        const WordSetAttribute *attr);
static void GFL_WordSetLoadMessage(WordSet *wordSet, u32 index, u32 fileId, u32 messageId);

WordSet *GFL_WordSetSystemCreateDefault(HeapID heapId) {
    return GFL_WordSetSystemCreate(8, 0x20, heapId);
}

WordSet *GFL_WordSetSystemCreate(u32 count, u32 length, HeapID heapId) {
    WordSet *wordSet = GFL_HeapAllocate(heapId, sizeof(WordSet), FALSE, "wordset.c", 189);
    u32 i;

    if (wordSet != NULL) {
        wordSet->count = count;
        wordSet->heapId = heapId;
        wordSet->tmp = GFL_StringBufCreate(length, heapId);
        if (wordSet->tmp != NULL) {
            wordSet->bufs = GFL_HeapAllocate(heapId, sizeof(WordSetBuf) * count, FALSE, "wordset.c", 198);
            if (wordSet->bufs != NULL) {
                for (i = 0; i < count; i++) {
                    GFL_WordSetClearBufFlags(&wordSet->bufs[i].attr);
                    wordSet->bufs[i].stringBuffer = GFL_StringBufCreate(length, heapId);
                    if (wordSet->bufs[i].stringBuffer == NULL) {
                        break;
                    }
                }
                if (i == count) {
                    return wordSet;
                }
            }
        }
    }
    return NULL;
}

void GFL_WordSetSystemFree(WordSet *wordSet) {
    u32 i;

    if (wordSet->bufs != NULL) {
        for (i = 0; i < wordSet->count; i++) {
            if (wordSet->bufs[i].stringBuffer == NULL) {
                break;
            }
            GFL_StringBufFree(wordSet->bufs[i].stringBuffer);
        }
        GFL_HeapFree(wordSet->bufs);
    }
    if (wordSet->tmp != NULL) {
        GFL_StringBufFree(wordSet->tmp);
    }
    wordSet->count = 0;
    GFL_HeapFree(wordSet);
}

static void GFL_WordSetClearBufFlags(WordSetAttribute *attr) {
    MI_CpuFill8(attr, 0, sizeof(WordSetAttribute));
    attr->addLayoutCommand = FALSE;
}

static void GFL_WordSetClearBuf(WordSet *wordSet, u32 index) {
    GFL_WordSetClearBufFlags(&wordSet->bufs[index].attr);
    GFL_StringBufClear(wordSet->bufs[index].stringBuffer);
}

static void GFL_WordSetCopyStringBuffer(WordSet *wordSet, u32 index, const StringBuf *stringBuffer,
                                        const WordSetAttribute *attr) {
    if (index < wordSet->count) {
        if (attr != NULL) {
            wordSet->bufs[index].attr = *attr;
        } else {
            GFL_WordSetClearBufFlags(&wordSet->bufs[index].attr);
        }
        GFL_StringBufCopy(wordSet->bufs[index].stringBuffer, stringBuffer);
    }
}

static void GFL_WordSetLoadMessage(WordSet *wordSet, u32 index, u32 fileId, u32 messageId) {
    MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, (u16)fileId, wordSet->heapId);

    if (messageData != NULL) {
        GFL_MessageDataLoadStringBuffer(messageData, messageId, wordSet->tmp);
        GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
        GFL_MessageDataFree(messageData);
    }
}

void GFL_WordSetSetStringBuffer(WordSet *wordSet, u32 index, const StringBuf *stringBuffer, u32 gender, u32 singular,
                                u32 language) {
    WordSetAttribute attr;

    GFL_WordSetClearBufFlags(&attr);
    attr.gender = gender;
    attr.plural = singular == 0 ? TRUE : FALSE;
    GFL_WordSetCopyStringBuffer(wordSet, index, stringBuffer, &attr);
}

void WordSet_LoadSpeciesName(WordSet *wordSet, u32 index, u32 species) {
    GFL_MessageDataLoadStringBuffer(g_PMLSpeciesNamesResident, species, wordSet->tmp);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void setPartyPokemonSpeciesNameToStringBuffer(WordSet *wordSet, u32 index, PartyPkm *pkm) {
    WordSet_LoadSpeciesName(wordSet, index, (u16)PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL));
}

void setBoxPokemonSpeciesNameToStringBuffer(WordSet *wordSet, u32 index, BoxPkm *pkm) {
    WordSet_LoadSpeciesName(wordSet, index, (u16)PML_PkmGetParam(pkm, 5, NULL));
}

void loadPokemonTextNameToStringBuffer(WordSet *wordSet, u32 index, u32 species) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_SPECIES_NAMES_WITH_ARTICLE, species);
}

void loadPokemonSpeciesTextNameToStringBuffer(WordSet *wordSet, u32 index, PartyPkm *pkm) {
    loadPokemonTextNameToStringBuffer(wordSet, index, (u16)PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL));
}

void loadPokemonNicknameToStringBuffer(WordSet *wordSet, u32 index, PartyPkm *pkm) {
    PokemonParty_GetParam(pkm, PKM_PARAM_NICKNAME, wordSet->tmp);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void loadBoxPokemonNameToStringBuffer(WordSet *wordSet, u32 index, BoxPkm *pkm) {
    PML_PkmGetParam(pkm, PKM_PARAM_NICKNAME, wordSet->tmp);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void loadMoveNameToStringBuffer(WordSet *wordSet, u32 index, u32 move) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_MOVE_NAMES, move);
}

void loadItemNameToStringBuffer(WordSet *wordSet, u32 index, u32 item) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_ITEM_NAMES, item);
}

void loadItemTextNameToStringBuffer(WordSet *wordSet, u32 index, u32 item) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_ITEM_NAMES_WITH_ARTICLE, item);
}

void loadItemsNameToStringBuffer(WordSet *wordSet, u32 index, u32 item) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_ITEM_NAMES_PLURAL, item);
}

void loadItemText(WordSet *wordSet, u32 index, u32 item, BOOL plural, BOOL withArticle) {
    if (plural) {
        loadItemsNameToStringBuffer(wordSet, index, item);
    } else if (withArticle) {
        loadItemTextNameToStringBuffer(wordSet, index, item);
    } else {
        loadItemNameToStringBuffer(wordSet, index, item);
    }
}

void loadAbilityNameToStringBuffer(WordSet *wordSet, u32 index, u32 ability) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_ABILITY_NAMES, ability);
}

void loadNatureToStringBuffer(WordSet *wordSet, u32 index, u32 nature) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_NATURES, nature);
}

void WordSetNumber(WordSet *wordSet, u32 index, s32 number, u32 digits, u32 pad, BOOL ascii) {
    GFL_WordSetFormatNumber(wordSet->tmp, number, digits, pad, ascii);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void loadSayingForDisplay(WordSet *wordSet, u32 index, u16 saying) {
    u16 copy = saying;

    EasyChatWord_Validate(&copy, FALSE, FALSE);
    loadSayingToString(copy, wordSet->tmp, wordSet->heapId);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void WordSet_SetSlotMarkerFlag(WordSet *wordSet, u32 index, u32 value) {
    int copy = value;

    EasyChatNumber_Validate(&copy, FALSE);
    if (index < wordSet->count) {
        wordSet->bufs[index].attr.addLayoutCommand = copy;
    }
}

void loadTypeTextToStringBuffer(WordSet *wordSet, u32 index, u32 type) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_TYPE_NAMES, type);
}

void copyVarForText(WordSet *wordSet, u32 index, PlayerInfo *playerInfo) {
    textCopy(playerInfo->name, wordSet->tmp);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void GFL_WordSetLoadString(WordSet *wordSet, u32 index, const u16 *str) {
    GFL_StringBufLoadString(wordSet->tmp, str);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void loadCountryToStringBuffer(WordSet *wordSet, u32 index, u32 country) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_COUNTRY_NAMES, wordSet->heapId);

    if (messageData != NULL) {
        if (country < GFL_MessageDataGetLineCount(messageData)) {
            GFL_MessageDataLoadStringBuffer(messageData, country, wordSet->tmp);
            GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
        } else {
            GFL_WordSetClearBuf(wordSet, index);
        }
        GFL_MessageDataFree(messageData);
    }
}

void loadCountryAreaToStringBuffer(WordSet *wordSet, u32 index, u32 country, u32 area) {
    u32 fileId = fetchFileNumberOfDividedCountry(country);

    if (fileId != 0 && area != 0) {
        MessageData *messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, (u16)fileId, wordSet->heapId);

        if (messageData != NULL) {
            if (area < GFL_MessageDataGetLineCount(messageData)) {
                GFL_MessageDataLoadStringBuffer(messageData, area, wordSet->tmp);
                GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
                GFL_MessageDataFree(messageData);
                return;
            }
            GFL_MessageDataFree(messageData);
        }
    }
    GFL_WordSetClearBuf(wordSet, index);
}

void loadTrainerTypeText(WordSet *wordSet, u32 index, u8 trainerType) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_TRAINER_CLASS_NAMES, trainerType);
}

void loadTrainerTypeToStringBuffer(WordSet *wordSet, u32 index, u32 trainerId) {
    loadTrainerTypeText(wordSet, index, TrainerData_GetParam(trainerId, TRAINER_PARAM_CLASS));
}

void loadTrainerTypeWithArticleToStringBuffer(WordSet *wordSet, u32 index, u8 trainerType) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_TRAINER_CLASS_NAMES_WITH_ARTICLE, trainerType);
}

void loadTrainerNamesToStringBuffer(WordSet *wordSet, u32 index, u32 trainerId) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_TRAINER_NAMES, trainerId);
}

void loadStatNameToStringBuffer(WordSet *wordSet, u32 index, u8 stat) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_STAT_NAMES, stat);
}

void loadBagPocketNameToStringBuffer(WordSet *wordSet, u32 index, u32 pocket) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_BAG_POCKETS, pocket);
}

void loadLocationNameToStringBuffer(WordSet *wordSet, u32 index, u32 placeNameId) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_PLACE_NAMES, placeNameId);
}

void loadBoxNameForDisplay(WordSet *wordSet, u32 index, BoxSaveAccessor *boxData, u32 box) {
    loadBoxNameToStringBuffer(boxData, box, wordSet->tmp);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void loadPassPowerToStringBuffer(WordSet *wordSet, u32 index, u32 passPower) {
    if (!PassPower_IsIDValid(passPower)) {
        passPower = 0;
    }
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_PASS_POWERS, passPower);
}

void loadHobbyNameToStringBuffer(WordSet *wordSet, u32 index, u8 hobby) {
    if (hobby > 8) {
        GFL_WordSetClearBuf(wordSet, index);
        return;
    }
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_HOBBIES, hobby);
}

void loadQuestionnaireAnswerToStringBuffer(WordSet *wordSet, u32 index, u8 answer) {
    if (answer > 0x91) {
        GFL_WordSetClearBuf(wordSet, index);
        return;
    }
    GFL_WordSetLoadMessage(wordSet, index, 0, answer);
}

void loadJobAnswerToStringBuffer(WordSet *wordSet, u32 index, u8 job) {
    if (job > 8) {
        GFL_WordSetClearBuf(wordSet, index);
        return;
    }
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_JOB_ANSWERS, job);
}

void loadBattleInstituteMessageForDisplay(WordSet *wordSet, u32 index, u32 rank) {
    MessageData *messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SCRIPT_MESSAGE, SCRIPT_TEXT_GLOBAL_TRIAL_HOUSE, wordSet->heapId);

    GFL_WordSetClearBuf(wordSet, index);
    // BUG: the message data is not freed when the rank is out of range
    if (rank <= 6 && messageData != NULL) {
        GFL_MessageDataLoadStringBuffer(messageData, rank + 0x2b, wordSet->tmp);
        GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
        GFL_MessageDataFree(messageData);
    }
#ifdef BUGFIX
    else if (messageData != NULL) {
        GFL_MessageDataFree(messageData);
    }
#endif
}

void loadMedalNameToStringBuffer(WordSet *wordSet, u32 index, u8 medal) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_MEDAL_NAMES, medal);
}

void loadMedalRankToStringBuffer(WordSet *wordSet, u32 index, u8 rank, u32 medalType) {
    if (rank == 4 && medalType == 0x16) {
        rank++;
    }
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_MEDAL_RANKS, rank);
}

void loadFromEmptyFile(WordSet *wordSet, u32 index, u8 messageId) {
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_EMPTY, messageId);
}

void loadPokestarLineToStringBuffer(WordSet *wordSet, u32 index, u32 line) {
    if (line >= 0x29) {
        GFL_WordSetClearBuf(wordSet, index);
        return;
    }
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_POKEWOOD_LINES, line + 0x2a);
}

void WordSet_LoadPWTTournamentType(WordSet *wordSet, u32 index, u32 tournament) {
    if (tournament >= 0x29) {
        GFL_WordSetClearBuf(wordSet, index);
        return;
    }
    LoadPWTTournamentTypeText(wordSet->heapId, tournament, wordSet->tmp);
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
}

void WordSet_LoadFestivalMission(WordSet *wordSet, u32 index, u8 mission, s32 level) {
    FunfestMissionConfig *buffer;
    FestivalText *text;

    if (mission >= FUNFEST_MISSION_COUNT) {
        GFL_WordSetClearBuf(wordSet, index);
        return;
    }
    if (level >= 4) {
        level = 0;
    }
    buffer = allocateForFunfestMission(HEAPID_TAIL((HeapID)wordSet->heapId));
    text = getTextFileForFunfestMissions(HEAPID_TAIL((HeapID)wordSet->heapId));
    FunfestMission_Load(text->archive, mission, level, buffer);
    FunfestMission_GetMessage(text, wordSet->tmp, buffer, HEAPID_TAIL((HeapID)wordSet->heapId));
    GFL_WordSetCopyStringBuffer(wordSet, index, wordSet->tmp, NULL);
    FestivalText_Free(text);
    GFL_HeapFree(buffer);
}

void loadMonthToStringBuffer(WordSet *wordSet, u32 index, u32 month) {
    if (month < 1) {
        month = 1;
    } else if (month > 12) {
        month = 12;
    }
    GFL_WordSetLoadMessage(wordSet, index, TEXT_BANK_MONTHS, month - 1);
}

void GFL_WordSetFormatStringBuffer(WordSet *wordSet, StringBuf *dest, const StringBuf *src) {
    const u16 *str = GFL_StringBufGetStringPtr(src);
    u32 eom;
    u32 commandChar;

    GFL_StringBufClear(dest);
    eom = GFL_StringBufGetTerminator();
    commandChar = GFL_StringCommandGetIdentChar();
    while (*str != eom) {
        if (*str == commandChar) {
            if (GFL_StringCommandIsWordSet(str)) {
                u32 i = GFL_WordSetGetCommandParameter(str, 0);
                WordSetBuf *buf = &wordSet->bufs[i];

                if (buf->attr.addLayoutCommand) {
                    u16 param = 0x54;

                    GFL_StringCommandBuild(buf->stringBuffer, STRCMD_CATEGORY_LAYOUT, STRCMD_LAYOUT_MOVE_X, 1, &param);
                }
                GFL_StringBufUncompress(dest, wordSet->bufs[i].stringBuffer);
                str = GFL_StringCommandSkipCommand(str);
            } else {
                const u16 *cmd = str;

                str = GFL_StringCommandSkipCommand(str);
                while (cmd < str) {
                    GFL_StringBufAppend(dest, *cmd++);
                }
            }
        } else {
            GFL_StringBufAppend(dest, *str++);
        }
    }
}

void GFL_WordSetClearAll(WordSet *wordSet) {
    u32 i;

    for (i = 0; i < wordSet->count; i++) {
        GFL_StringBufClear(wordSet->bufs[i].stringBuffer);
    }
}
