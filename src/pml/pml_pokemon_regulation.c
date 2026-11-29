// The ROM names this file poke_regulation.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "constants/types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/ui/ui_word_set.h"
#include "text/system/poke_regulation.h"

// poke_regulation.c, which the ROM names: checks of Pokémon and parties against a regulation, and the regulation's
// rules as text. Names are not swan's, except PML_PkmIsLegendNational.

#define PRINT_MESSAGE_RULE_COUNT 6
#define PRINT_MESSAGE_STRING_BUFFER_SIZE 64

typedef StringBuf *(*PrintMessageValueFunction)(const Regulation *regulation, WordSet *wordSet,
                                                RegulationPrintMessage *printMessage, StringBuf *temp, HeapID heapId);

static u32 checkPokemon(Regulation *regulation, PartyPkm *pkm);
static BOOL checkPokemonFlags(Regulation *regulation, PartyPkm *pkm, u32 *flags);
static u32 getLevel(Regulation *regulation, u32 level);
static StringBuf *makeCountText(const Regulation *regulation, WordSet *wordSet, RegulationPrintMessage *printMessage,
                                StringBuf *temp, HeapID heapId);
static StringBuf *makeLevelText(const Regulation *regulation, WordSet *wordSet, RegulationPrintMessage *printMessage,
                                StringBuf *temp, HeapID heapId);
static StringBuf *makeSpecialPokemonText(const Regulation *regulation, WordSet *wordSet,
                                         RegulationPrintMessage *printMessage, StringBuf *temp, HeapID heapId);
static StringBuf *makeSamePokemonText(const Regulation *regulation, WordSet *wordSet,
                                      RegulationPrintMessage *printMessage, StringBuf *temp, HeapID heapId);
static StringBuf *makeSameItemsText(const Regulation *regulation, WordSet *wordSet,
                                    RegulationPrintMessage *printMessage, StringBuf *temp, HeapID heapId);
static StringBuf *makeLauncherText(const Regulation *regulation, WordSet *wordSet, RegulationPrintMessage *printMessage,
                                   StringBuf *temp, HeapID heapId);
static BOOL checkPicked(Regulation *regulation, PokemonParty *party, const u8 *picked, u8 *out, u32 *flags);
static BOOL nextOrder(u8 *order);

static const u16 sNationalLegendaries[] = {
    SPECIES_MEW,     SPECIES_CELEBI, SPECIES_JIRACHI, SPECIES_DEOXYS,   SPECIES_MANAPHY,  SPECIES_DARKRAI,
    SPECIES_SHAYMIN, SPECIES_ARCEUS, SPECIES_KELDEO,  SPECIES_MELOETTA, SPECIES_GENESECT, SPECIES_VICTINI,
};

// The moves an extra rule can ban
static const u16 sExtraRuleMoves[] = {
    MOVE_METRONOME,
    MOVE_TORMENT,
    MOVE_TRANSFORM,
};

static const PrintMessageValueFunction sPrintMessageValueFuncs[PRINT_MESSAGE_RULE_COUNT] = {
    makeCountText, makeLevelText, makeSpecialPokemonText, makeSamePokemonText, makeSameItemsText, makeLauncherText,
};

BOOL PML_PkmIsLegendNational(u16 species) {
    u32 i;

    for (i = 0; i < NELEMS(sNationalLegendaries); i++) {
        if (species == sNationalLegendaries[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

// The REGULATION_FAIL_* bit of the first reason the Pokémon may not join, or 0
static u32 checkPokemon(Regulation *regulation, PartyPkm *pkm) {
    u16 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u16 item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
    u32 result;
    int level, levelRule, levelRange;

    if (regulation == NULL) {
        return REGULATION_FAIL_COUNT;
    }
    levelRule = Regulation_GetParam(regulation, REGULATION_PARAM_LEVEL);
    levelRange = Regulation_GetParam(regulation, REGULATION_PARAM_LEVEL_MODE);
    level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
    switch (levelRange) {
    case 1:
        if (levelRule > level) {
            return REGULATION_FAIL_LEVEL;
        }
        break;
    case 2:
        if (levelRule < level) {
            return REGULATION_FAIL_LEVEL;
        }
        break;
    }
    result = 0;
    if (PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
        return REGULATION_FAIL_EGG;
    }
    if (Regulation_CheckParamBit(regulation, REGULATION_PARAM_BANNED_SPECIES, species)) {
        return REGULATION_FAIL_SPECIES;
    }
    if (Regulation_CheckParamBit(regulation, REGULATION_PARAM_BANNED_ITEMS, item)) {
        result = REGULATION_FAIL_ITEM;
    }
    return result;
}

u32 PokemonRegulation_CheckPokemonExtraRule(Regulation *regulation, RegulationExtraRule *rule, PartyPkm *pkm) {
    u32 result = checkPokemon(regulation, pkm);
    int i;
    u32 j;

    if (result != 0) {
        return result;
    }
    if (rule != NULL) {
        if (rule->move != MOVE_NONE || rule->banMoves) {
            for (i = 0; i < 4; i++) {
                u16 move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL);

                if (move != MOVE_NONE) {
                    if (move == rule->move) {
                        return REGULATION_FAIL_MOVE;
                    }
                    if (rule->banMoves) {
                        for (j = 0; j < NELEMS(sExtraRuleMoves); j++) {
                            if (move == sExtraRuleMoves[j]) {
                                return REGULATION_FAIL_MOVE;
                            }
                        }
                    }
                }
            }
        }
        if (rule->type != TYPE_NULL) {
            if (rule->type != PokemonParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL) &&
                rule->type != PokemonParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL)) {
                return REGULATION_FAIL_TYPE;
            }
        }
    }
    return 0;
}

u32 PokemonRegulation_CheckPicked(Regulation *regulation, PokemonParty *party, const u8 *picked) {
    u8 out[PARTY_SIZE];
    u32 flags;

    if (regulation == NULL) {
        return REGULATION_RESULT_OK;
    }
    checkPicked(regulation, party, picked, out, &flags);
    if (flags == 0) {
        return REGULATION_RESULT_OK;
    }
    if ((flags & REGULATION_FAIL_LEVEL) || (flags & REGULATION_FAIL_SPECIES) || (flags & REGULATION_FAIL_EGG) ||
        (flags & REGULATION_FAIL_ITEM)) {
        return REGULATION_RESULT_POKEMON;
    }
    if (flags & REGULATION_FAIL_SAME_SPECIES) {
        return REGULATION_RESULT_SAME_SPECIES;
    }
    if (flags & REGULATION_FAIL_SAME_ITEM) {
        return REGULATION_RESULT_SAME_ITEM;
    }
    if (flags & REGULATION_FAIL_LEVEL_TOTAL) {
        return REGULATION_RESULT_LEVEL_TOTAL;
    }
    if (flags & REGULATION_FAIL_REQUIRED) {
        return REGULATION_RESULT_REQUIRED;
    }
    if (flags & REGULATION_FAIL_COUNT) {
        return REGULATION_RESULT_COUNT;
    }
    return REGULATION_RESULT_OK;
}

u32 PokemonRegulation_CheckPartyCanEnter(Regulation *regulation, PokemonParty *party) {
    u16 species[PARTY_SIZE];
    u16 levels[PARTY_SIZE];
    u16 items[PARTY_SIZE];
    int count = PokemonParty_GetPkmCount(party);
    int valid = count;
    int i, j;
    u32 result;

    MI_CpuFill8(items, 0, sizeof(items));
    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        species[i] = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        levels[i] = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
        if (checkPokemon(regulation, pkm) != 0) {
            species[i] = SPECIES_NONE;
            valid--;
        }
    }
    if (Regulation_GetParam(regulation, REGULATION_PARAM_ALLOW_SAME_SPECIES) == 0 && count > 1) {
        // Of two of a species, only the one of the lower level counts
        for (i = 0; i < count - 1; i++) {
            for (j = i + 1; j < count; j++) {
                if (species[i] == species[j] && species[i] != SPECIES_NONE) {
                    if (levels[i] > levels[j]) {
                        species[i] = SPECIES_NONE;
                    } else {
                        species[j] = SPECIES_NONE;
                    }
                    valid--;
                }
            }
        }
    }
    if (valid < (int)Regulation_GetParam(regulation, REGULATION_PARAM_MIN_COUNT)) {
        return REGULATION_RESULT_COUNT;
    }
    result = REGULATION_RESULT_OK;
    if (PokemonRegulation_PickTeam(regulation, party, NULL) != TRUE) {
        result = REGULATION_RESULT_LEVEL_TOTAL;
    }
    return result;
}

// Sets the bits of every reason the Pokémon may not join, and returns whether it may
static BOOL checkPokemonFlags(Regulation *regulation, PartyPkm *pkm, u32 *flags) {
    u16 species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    u16 item = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
    BOOL ok = TRUE;
    int level, levelRule, levelRange;

    if (regulation == NULL) {
        return ok;
    }
    levelRule = Regulation_GetParam(regulation, REGULATION_PARAM_LEVEL);
    levelRange = Regulation_GetParam(regulation, REGULATION_PARAM_LEVEL_MODE);
    level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
    switch (levelRange) {
    case 1:
        if (levelRule > level) {
            ok = FALSE;
            *flags |= REGULATION_FAIL_LEVEL;
        }
        break;
    case 2:
        if (levelRule < level) {
            ok = FALSE;
            *flags |= REGULATION_FAIL_LEVEL;
        }
        break;
    }
    if (Regulation_CheckParamBit(regulation, REGULATION_PARAM_BANNED_SPECIES, species)) {
        if (!PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
            ok = FALSE;
            *flags |= REGULATION_FAIL_SPECIES;
        }
    }
    if (Regulation_CheckParamBit(regulation, REGULATION_PARAM_BANNED_ITEMS, item)) {
        ok = FALSE;
        *flags |= REGULATION_FAIL_ITEM;
    }
    return ok;
}

u32 PokemonRegulation_CheckParty(Regulation *regulation, PokemonParty *party, u32 *flags) {
    u16 species[PARTY_SIZE];
    u16 items[PARTY_SIZE];
    u16 forms[PARTY_SIZE];
    int count;
    int levelTotal = 0;
    u32 result = REGULATION_RESULT_OK;
    int i, j;
    u32 required, requiredForm;

    if (regulation == NULL) {
        return result;
    }
    for (i = 0; i < PARTY_SIZE; i++) {
        species[i] = SPECIES_NONE;
        forms[i] = 0;
        items[i] = 0;
    }
    count = howManyPokesAreAbleToFight(party);
    if (count < (int)Regulation_GetParam(regulation, REGULATION_PARAM_MIN_COUNT)) {
        *flags |= REGULATION_FAIL_COUNT;
        result = REGULATION_RESULT_COUNT;
    }
    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (!checkPokemonFlags(regulation, pkm, flags)) {
            result = REGULATION_RESULT_POKEMON;
        }
        if (!PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
            species[i] = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            items[i] = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
            forms[i] = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
            levelTotal += PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
        }
    }
    if (Regulation_GetParam(regulation, REGULATION_PARAM_ALLOW_SAME_SPECIES) == 0 && count > 1) {
        for (i = 0; i < PARTY_SIZE - 1; i++) {
            for (j = i + 1; j < PARTY_SIZE; j++) {
                if (species[i] == species[j] && species[i] != SPECIES_NONE) {
                    *flags |= REGULATION_FAIL_SAME_SPECIES;
                    result = REGULATION_RESULT_SAME_SPECIES;
                }
            }
        }
    }
    if (Regulation_GetParam(regulation, REGULATION_PARAM_ALLOW_SAME_ITEM) == 0 && count > 1) {
        for (i = 0; i < PARTY_SIZE - 1; i++) {
            for (j = i + 1; j < PARTY_SIZE; j++) {
                if (items[i] == items[j] && species[i] != SPECIES_NONE && items[i] != 0) {
                    *flags |= REGULATION_FAIL_SAME_ITEM;
                    result = REGULATION_RESULT_SAME_ITEM;
                }
            }
        }
    }
    required = Regulation_GetParam(regulation, REGULATION_PARAM_REQUIRED_SPECIES);
    requiredForm = Regulation_GetParam(regulation, REGULATION_PARAM_REQUIRED_FORM);
    i = 0;
    if (required != SPECIES_NONE && count >= 1) {
        for (i = 0; i < PARTY_SIZE; i++) {
            if (required == species[i] && requiredForm == forms[i]) {
                break;
            }
        }
    }
    if (i == PARTY_SIZE) {
        *flags |= REGULATION_FAIL_REQUIRED;
        result = REGULATION_RESULT_REQUIRED;
    }
    if (result == REGULATION_RESULT_OK) {
        if (!PokemonRegulation_PickTeam(regulation, party, NULL)) {
            result = REGULATION_RESULT_LEVEL_TOTAL;
        }
    }
    return result;
}

// The level the regulation gives a Pokémon of a level
static u32 getLevel(Regulation *regulation, u32 level) {
    u32 levelRule = Regulation_GetParam(regulation, REGULATION_PARAM_LEVEL);

    switch (Regulation_GetParam(regulation, REGULATION_PARAM_LEVEL_MODE)) {
    case 3:
        if (level > levelRule) {
            return levelRule;
        }
        break;
    case 4:
        return levelRule;
    case 5:
        if (level < levelRule) {
            return levelRule;
        }
        break;
    }
    return level;
}

void PokemonRegulation_ApplyLevelToParty(Regulation *regulation, PokemonParty *party) {
    u32 levelRule = Regulation_GetParam(regulation, REGULATION_PARAM_LEVEL);
    int i;

    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            u32 level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);

            if (level != getLevel(regulation, level)) {
                setLevel(pkm, levelRule);
            }
        }
    }
}

void PokemonRegulation_ApplyNicknamesToParty(Regulation *regulation, PokemonParty *party, HeapID heapId) {
    int i;

    if (Regulation_GetParam(regulation, REGULATION_PARAM_ALLOW_NICKNAMES) == 0) {
        for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
            PartyPkm *pkm = PokemonParty_GetPkm(party, i);

            if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
                setNicknameToNick(pkm);
            }
        }
    }
}

BOOL PokemonRegulation_PartyHasEgg(Regulation *regulation, PokemonParty *party) {
    int i;

    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        PartyPkm *pkm = PokemonParty_GetPkm(party, i);

        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL) == TRUE &&
            PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == TRUE) {
            return TRUE;
        }
    }
    return FALSE;
}

Regulation *PokemonRegulation_LoadNew(u32 fileId, HeapID heapId) {
    return GFL_ArcSystemReadHeapNew(ARCID_REGULATION, fileId, heapId);
}

void PokemonRegulation_Load(u32 fileId, Regulation *regulation) {
    GFL_ArcSystemRead(regulation, ARCID_REGULATION, fileId);
}

static StringBuf *makeCountText(const Regulation *regulation, WordSet *wordSet, RegulationPrintMessage *printMessage,
                                StringBuf *temp, HeapID heapId) {
    StringBuf *stringBuffer;
    u32 messageId;

    if (regulation->minCount == 1 && regulation->maxCount == PARTY_SIZE) {
        messageId = PokeRegulation_Text_NoRestrictions;
    } else if (regulation->minCount == regulation->maxCount) {
        messageId = PokeRegulation_Text_Empty;
    } else if (regulation->minCount > 1 && regulation->maxCount == PARTY_SIZE) {
        messageId = PokeRegulation_Text_More;
    } else {
        messageId = PokeRegulation_Text_To;
    }
    WordSetNumber(wordSet, 0, regulation->minCount, 1, 0, TRUE);
    WordSetNumber(wordSet, 1, regulation->maxCount, 1, 0, TRUE);
    stringBuffer = GFL_StringBufCreate(PRINT_MESSAGE_STRING_BUFFER_SIZE, heapId);
    GFL_MessageDataLoadStringBuffer(printMessage->messageData, messageId, temp);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, temp);
    return stringBuffer;
}

static StringBuf *makeLevelText(const Regulation *regulation, WordSet *wordSet, RegulationPrintMessage *printMessage,
                                StringBuf *temp, HeapID heapId) {
    StringBuf *stringBuffer;
    u32 messageId;

    if (regulation->levelMode == 0) {
        messageId = PokeRegulation_Text_NoRestrictions;
    } else if (regulation->levelMode == 4) {
        messageId = PokeRegulation_Text_Becomes;
    } else if (regulation->levelMode == 1) {
        messageId = PokeRegulation_Text_Up_2;
    } else if (regulation->levelMode == 2) {
        messageId = PokeRegulation_Text_Up;
    } else if (regulation->levelMode == 3) {
        messageId = PokeRegulation_Text_Becomes_2;
    } else if (regulation->levelMode == 5) {
        messageId = PokeRegulation_Text_Becomes_3;
    } else {
        messageId = PokeRegulation_Text_NoRestrictions;
    }
    WordSetNumber(wordSet, 0, regulation->level, 3, 0, TRUE);
    stringBuffer = GFL_StringBufCreate(PRINT_MESSAGE_STRING_BUFFER_SIZE, heapId);
    GFL_MessageDataLoadStringBuffer(printMessage->messageData, messageId, temp);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, temp);
    return stringBuffer;
}

static StringBuf *makeSpecialPokemonText(const Regulation *regulation, WordSet *wordSet,
                                         RegulationPrintMessage *printMessage, StringBuf *temp, HeapID heapId) {
    int i;
    u32 messageId;

    for (i = 0; i < (int)sizeof(regulation->bannedSpecies); i++) {
        if (regulation->bannedSpecies[i] != 0) {
            break;
        }
    }
    if (i == sizeof(regulation->bannedSpecies)) {
        messageId = PokeRegulation_Text_Permitted;
    } else {
        messageId = PokeRegulation_Text_Banned;
    }
    return GFL_MessageDataLoadStringBufferNew(printMessage->messageData, messageId);
}

static StringBuf *makeSamePokemonText(const Regulation *regulation, WordSet *wordSet,
                                      RegulationPrintMessage *printMessage, StringBuf *temp, HeapID heapId) {
    u32 messageId;

    if (regulation->allowSameSpecies == 1) {
        messageId = PokeRegulation_Text_Permitted_2;
    } else {
        messageId = PokeRegulation_Text_Banned_2;
    }
    return GFL_MessageDataLoadStringBufferNew(printMessage->messageData, messageId);
}

static StringBuf *makeSameItemsText(const Regulation *regulation, WordSet *wordSet,
                                    RegulationPrintMessage *printMessage, StringBuf *temp, HeapID heapId) {
    u32 messageId;

    if (regulation->allowSameItem == 1) {
        messageId = PokeRegulation_Text_Permitted_3;
    } else {
        messageId = PokeRegulation_Text_Banned_3;
    }
    return GFL_MessageDataLoadStringBufferNew(printMessage->messageData, messageId);
}

static StringBuf *makeLauncherText(const Regulation *regulation, WordSet *wordSet, RegulationPrintMessage *printMessage,
                                   StringBuf *temp, HeapID heapId) {
    u32 messageId;

    if (printMessage->launcher == 1) {
        messageId = PokeRegulation_Text_On;
    } else if (printMessage->launcher == 0) {
        messageId = PokeRegulation_Text_Off;
    } else {
        messageId = PokeRegulation_Text_On;
    }
    return GFL_MessageDataLoadStringBufferNew(printMessage->messageData, messageId);
}

RegulationPrintMessage *PokemonRegulation_CreatePrintMessage(Regulation *regulation, WordSet *wordSet, HeapID heapId,
                                                             BOOL launcher) {
    RegulationPrintMessage *printMessage =
        GFL_HeapAllocate(heapId, sizeof(RegulationPrintMessage), TRUE, "poke_regulation.c", 871);
    StringBuf *temp;
    int i;

    printMessage->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_POKE_REGULATION, heapId);
    temp = GFL_StringBufCreate(PRINT_MESSAGE_STRING_BUFFER_SIZE, heapId);
    // A regulation with 2 leaves the Wonder Launcher to the players
    if (regulation->launcher == 2) {
        printMessage->launcher = launcher;
    } else {
        printMessage->launcher = regulation->launcher;
    }
    for (i = 0; i < PRINT_MESSAGE_RULE_COUNT; i++) {
        printMessage->rule[i] =
            GFL_MessageDataLoadStringBufferNew(printMessage->messageData, PokeRegulation_Text_NoPokemon + i);
        printMessage->value[i] = sPrintMessageValueFuncs[i](regulation, wordSet, printMessage, temp, heapId);
    }
    GFL_StringBufFree(temp);
    return printMessage;
}

void PokemonRegulation_FreePrintMessage(RegulationPrintMessage *printMessage) {
    int i;

    for (i = 0; i < PRINT_MESSAGE_RULE_COUNT; i++) {
        GFL_StringBufFree(printMessage->rule[i]);
        GFL_StringBufFree(printMessage->value[i]);
    }
    GFL_MessageDataFree(printMessage->messageData);
    GFL_HeapFree(printMessage);
}

BOOL PokemonRegulation_PickTeam(Regulation *regulation, PokemonParty *party, u8 *picked) {
    // Every order of the party's slots is tried, starting after this one
    u8 order[PARTY_SIZE] = { 1, 2, 3, 4, 5, 5 };

    while (nextOrder(order)) {
        if (checkPicked(regulation, party, order, picked, NULL) == TRUE) {
            return TRUE;
        }
    }
    return FALSE;
}

// Goes through the Pokémon picked, by their slots from 1 with 0 for none, and takes those the regulation allows,
// until the team is full. out gets the slots taken and flags the reasons others were not. Returns whether the team
// is one the regulation allows
static BOOL checkPicked(Regulation *regulation, PokemonParty *party, const u8 *picked, u8 *out, u32 *flags) {
    u32 species[PARTY_SIZE] = { 0 };
    u32 forms[PARTY_SIZE] = { 0 };
    u32 items[PARTY_SIZE] = { 0 };
    u8 count = 0;
    u8 i, j, k;
    BOOL ok;
    u16 levelTotal = 0;
    PartyPkm *pkm;
    u32 pkmSpecies, pkmItem, level;
    u32 levelLimit = Regulation_GetParam(regulation, REGULATION_PARAM_MAX_LEVEL_TOTAL);

    if (out != NULL) {
        out[0] = 0;
    }
    if (flags != NULL) {
        *flags = 0;
    }
    for (i = 0; i < PARTY_SIZE; i++) {
        u8 slot;
        u32 fail;

        if (picked[i] == 0) {
            continue;
        }
        slot = picked[i] - 1;
        if (slot >= PokemonParty_GetPkmCount(party)) {
            continue;
        }
        pkm = PokemonParty_GetPkm(party, slot);
        pkmSpecies = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        pkmItem = PokemonParty_GetParam(pkm, PKM_PARAM_ITEM, NULL);
        level = getLevel(regulation, PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL));
        fail = checkPokemon(regulation, pkm);
        if (fail != 0) {
            if (flags != NULL) {
                *flags |= fail;
            }
            continue;
        }
        ok = TRUE;
        for (j = 0; j < count; j++) {
            if (Regulation_GetParam(regulation, REGULATION_PARAM_ALLOW_SAME_SPECIES) == 0 && pkmSpecies == species[j]) {
                ok = FALSE;
                if (flags != NULL) {
                    *flags |= REGULATION_FAIL_SAME_SPECIES;
                }
                break;
            }
            if (Regulation_GetParam(regulation, REGULATION_PARAM_ALLOW_SAME_ITEM) == 0 && pkmItem != 0 &&
                pkmItem == items[j]) {
                ok = FALSE;
                if (flags != NULL) {
                    *flags |= REGULATION_FAIL_SAME_ITEM;
                }
                break;
            }
        }
        if (!ok) {
            continue;
        }
        if (levelLimit != 0 && levelTotal + level > levelLimit) {
            if (flags != NULL) {
                *flags |= REGULATION_FAIL_LEVEL_TOTAL;
            }
            continue;
        }
        if (out != NULL) {
            out[count] = slot + 1;
        }
        species[count] = pkmSpecies;
        forms[count] = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        items[count] = pkmItem;
        levelTotal += (u16)level;
        count++;
        if (count >= (int)Regulation_GetParam(regulation, REGULATION_PARAM_MAX_COUNT)) {
            // A Pokémon picked beyond a full team
            if (flags != NULL && count < PARTY_SIZE && picked[count] != 0) {
                *flags |= REGULATION_FAIL_COUNT;
            }
            break;
        }
    }
    if (count >= (int)Regulation_GetParam(regulation, REGULATION_PARAM_MIN_COUNT)) {
        u32 required = Regulation_GetParam(regulation, REGULATION_PARAM_REQUIRED_SPECIES);
        BOOL found = TRUE;

        if (required != SPECIES_NONE) {
            u32 requiredForm = Regulation_GetParam(regulation, REGULATION_PARAM_REQUIRED_FORM);

            found = FALSE;
            for (k = 0; k < count; k++) {
                if (required == species[k] && requiredForm == forms[k]) {
                    found = TRUE;
                    break;
                }
            }
        }
        if (found == TRUE) {
            return TRUE;
        }
        if (flags != NULL) {
            *flags |= REGULATION_FAIL_REQUIRED;
        }
    } else {
        if (flags != NULL) {
            *flags |= REGULATION_FAIL_COUNT;
        }
    }
    return FALSE;
}

// The next arrangement of six slots, each from 1 to 6, that has every slot once. FALSE after the last
static BOOL nextOrder(u8 *order) {
    order[5]++;
    for (; order[0] <= PARTY_SIZE; order[0]++) {
        for (; order[1] <= PARTY_SIZE; order[1]++) {
            for (; order[2] <= PARTY_SIZE; order[2]++) {
                for (; order[3] <= PARTY_SIZE; order[3]++) {
                    for (; order[4] <= PARTY_SIZE; order[4]++) {
                        for (; order[5] <= PARTY_SIZE; order[5]++) {
                            if (order[0] != order[1] && order[0] != order[2] && order[0] != order[3] &&
                                order[0] != order[4] && order[0] != order[5] && order[1] != order[2] &&
                                order[1] != order[3] && order[1] != order[4] && order[1] != order[5] &&
                                order[2] != order[3] && order[2] != order[4] && order[2] != order[5] &&
                                order[3] != order[4] && order[3] != order[5] && order[4] != order[5]) {
                                return TRUE;
                            }
                        }
                        order[5] = 1;
                    }
                    order[4] = 1;
                }
                order[3] = 1;
            }
            order[2] = 1;
        }
        order[1] = 1;
    }
    return FALSE;
}
