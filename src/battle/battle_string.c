// The battle's message strings: loads a message, fills its word set placeholders with the names and numbers its
// arguments give, and formats it, for btlv_core.c and btlv_scu.c. The name is a guess from Black and White's
// BTL_STR module, which does the same.

#include "types.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_result.h"
#include "battle/battle_string.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_trainer_tool.h"
#include "stdarg.h"
#include "system/battle/battle_setup.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

typedef void (*BattleStringFunction)(StringBuf *stringBuffer, u16 message, const u32 *args);

// A standard message that has its own way to pick its variant
typedef struct BattleStringHandler {
    u16 message;
    BattleStringFunction func;
} BattleStringHandler;

typedef struct BattleStringWork {
    BattleMainModule *mainModule;
    const BattlePokemonCon *pokemonCon;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    MessageData *messageData[11];
    // The arguments of BattleString_FormatStdMessage
    u32 args[9];
    HeapID heapId;
    u32 clientId;
    // BATTLE_SETUP_FLAG_200: names the foes' Pokémon as the player's, without "wild" or "foe"
    u16 noFoeVariants;
    // Set while FormatLearnMessageCore formats, which names the Pokémon behind an Illusion
    u16 trueNames;
} BattleStringWork;

static void SetMonNickname(u8 monId, u32 index);
static void SetMonTrueNickname(u8 monId, u32 index);
static void SetMonSpeciesName(u8 monId, u8 index);
static void SetTrainerClassName(WordSet *wordSet, u8 index, u8 clientId);
static void SetTrainerName(WordSet *wordSet, u8 index, u8 clientId);
static void FormatStdMessageCore(StringBuf *stringBuffer, u16 message, const u32 *args);
static const u16 *FindNextWordSetCommand(const u16 *str, u32 *category, u16 *index, u8 *param);
static u8 CountMonNames(const StringBuf *stringBuffer);
static void RegisterArgWords(StringBuf *stringBuffer, const u32 *args, WordSet *wordSet);
static void FormatSetMessageDefault(StringBuf *stringBuffer, u16 message, const u32 *args);
static void FormatSetMessageOneMon(StringBuf *stringBuffer, u16 message, const u32 *args);
static void FormatSetMessageTwoMons(StringBuf *stringBuffer, u16 message, const u32 *args);
static void FormatItemStatRise(StringBuf *stringBuffer, u16 message, const u32 *args);
static void FormatStatChange(StringBuf *stringBuffer, u16 message, const u32 *args);
static void FormatStatLimit(StringBuf *stringBuffer, u16 message, const u32 *args);
static void FormatClientSideMessage(StringBuf *stringBuffer, u16 message, const u32 *args);
static void FormatLearnMessageCore(StringBuf *stringBuffer, u16 message, const u32 *args);
static void FormatYesNoMessageCore(StringBuf *stringBuffer, u16 message, const u32 *args);

// The message files, in the order of BattleStringWork's msgData
static const u16 sMessageFiles[] = {
    TEXT_BANK_0019,
    TEXT_BANK_0018,
    TEXT_BANK_0016,
    TEXT_BANK_0020,
    TEXT_BANK_ABILITY_NAMES,
    TEXT_BANK_MOVE_LEARNING,
    TEXT_BANK_YES_NO,
    TEXT_BANK_BATTLE_SUBWAY_TRAINER_MESSAGES,
    TEXT_BANK_WORLD_TOURNAMENT_TRAINER_MESSAGES,
};

// The message files of the studio's movies
static const u32 sMovieMessageFiles[] = { TEXT_BANK_0311, TEXT_BANK_0312, TEXT_BANK_0310, TEXT_BANK_0309,
                                          TEXT_BANK_0308 };

// The standard messages that have a variant for the other side, at the next ID
static const u16 sSideMessages[] = {
    0x94, 0x96, 0x98, 0x9a, 0x9c, 0x9e, 0xa0, 0xa2, 0xb0, 0x84, 0x86, 0x80, 0x82, 0x7c,
    0x7e, 0x88, 0x8a, 0x8c, 0x8e, 0x90, 0x92, 0xa4, 0xa6, 0xa8, 0xaa, 0xac, 0xae,
};

// clang-format off
static const BattleStringHandler sHandlers[] = {
    { 0x1b, FormatStatChange },
    { 0x5a, FormatStatChange },
    { 0x99, FormatStatLimit },
    { 0xae, FormatStatLimit },
    { 0x3aa, FormatItemStatRise },
    { 0x21, FormatClientSideMessage },
    { 0x414, FormatSetMessageOneMon },
    { 0x417, FormatSetMessageOneMon },
    { 0x14d, FormatSetMessageOneMon },
    { 0x471, FormatSetMessageOneMon },
    { 0x9, FormatSetMessageOneMon },
    { 0xc, FormatSetMessageOneMon },
    { 0x12, FormatSetMessageOneMon },
    { 0x15, FormatSetMessageOneMon },
};

// clang-format on

static BattleStringWork sWork;

// Which variant of a message names a Pokémon: 0 for the player's side, 1 for a wild Pokémon, 2 for a foe's
static inline int GetMonVariant(u8 monId) {
    if (sWork.noFoeVariants == 0 &&
        AreClientsOnOppositeSides(sWork.mainModule, sWork.clientId, GetClientIDFromMonID(monId))) {
        if (BattleSetup_GetBattleType(sWork.mainModule) == BTL_TYPE_WILD ||
            BattleSetup_GetBattleType(sWork.mainModule) == BTL_TYPE_CAPTURE_DEMO) {
            return 1;
        }
        return 2;
    }
    return 0;
}

// The message file of a studio movie's script, one for each of the player's sexes
static inline u16 GetMovieScriptMessageFile(u8 movie, u8 male) {
    return TEXT_BANK_POKEWOOD_BOOK_MOVIE_00_GIRL + movie * 2 + male;
}

// The message files of a Pokéstar Studios movie: its script's, filmed or played back, and its own while it is filmed
static inline void LoadMovieMessageData(BattleMainModule *mainModule, u32 mode, HeapID heapId) {
    int male = FALSE;

    if (mode != BTL_STUDIO_MODE_NONE) {
        BattleScriptedRules *rules = GetStudioRules(mainModule);
        if (getTrainerGender(GetPlayerInfo(mainModule)) == 0) {
            male = TRUE;
        }
        sWork.messageData[9] =
            GFL_MessageSystemLoadData(FALSE, 2, GetMovieScriptMessageFile(GetStudioMovieId(mainModule), male), heapId);
        if (mode == BTL_STUDIO_MODE_FILM) {
            sWork.messageData[10] = GFL_MessageSystemLoadData(FALSE, 2, sMovieMessageFiles[rules->messageFile], heapId);
        }
    }
}

void BattleString_Init(BattleMainModule *mainModule, u8 clientId, const BattlePokemonCon *pokemonCon, HeapID heapId) {
    u32 mode;
    int i;
    u32 fileId;

    mode = GetStudioMode(mainModule);
    sWork.mainModule = mainModule;
    sWork.pokemonCon = pokemonCon;
    sWork.heapId = heapId;
    sWork.clientId = clientId;
    sWork.noFoeVariants = BattleSetup_IsBattleType(mainModule, BATTLE_SETUP_FLAG_200);
    sWork.trueNames = FALSE;
    sWork.wordSet = GFL_WordSetSystemCreateDefault(heapId);
    sWork.stringBuffer = GFL_StringBufCreate(0x2f4, heapId);
    for (i = 0; i < 9; i++) {
        fileId = sMessageFiles[i];
        if (mode == BTL_STUDIO_MODE_FILM && fileId == TEXT_BANK_0019) {
            fileId = TEXT_BANK_0017;
        }
        sWork.messageData[i] = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, fileId, heapId);
    }
    LoadMovieMessageData(mainModule, mode, heapId);
}

void BattleString_Exit(void) {
    int i;

    GFL_WordSetSystemFree(sWork.wordSet);
    GFL_StringBufFree(sWork.stringBuffer);
    for (i = 0; i < 11; i++) {
        if (sWork.messageData[i] != NULL) {
            GFL_MessageDataFree(sWork.messageData[i]);
        }
    }
}

// A Pokémon's nickname as the battle shows it, the Illusion's when it has one
static void SetMonNickname(u8 monId, u32 index) {
    loadPokemonNicknameToStringBuffer(sWork.wordSet, index,
                                      BattleMon_GetViewSrcData(GetPokemonParamConst(sWork.pokemonCon, monId)));
}

// A Pokémon's own nickname
static void SetMonTrueNickname(u8 monId, u32 index) {
    loadPokemonNicknameToStringBuffer(sWork.wordSet, index, GetSrcData(GetPokemonParamConst(sWork.pokemonCon, monId)));
}

static void SetMonSpeciesName(u8 monId, u8 index) {
    setPartyPokemonSpeciesNameToStringBuffer(sWork.wordSet, index,
                                             BattleMon_GetViewSrcData(GetPokemonParamConst(sWork.pokemonCon, monId)));
}

// A client's trainer class
static void SetTrainerClassName(WordSet *wordSet, u8 index, u8 clientId) {
    u32 trainerClass = GetClientTrainerClass(sWork.mainModule, clientId);
    StringBuf *name = GetBattleSetupParam(sWork.mainModule)->trainerNames[clientId];

    if (name != NULL && GFL_StringBufIsValid(name)) {
        GFL_WordSetSetStringBuffer(wordSet, index, name, TrainerClass_GetSex(trainerClass), 1, 2);
    } else {
        loadTrainerTypeText(wordSet, index, (u8)trainerClass);
    }
}

// A client's trainer name
static void SetTrainerName(WordSet *wordSet, u8 index, u8 clientId) {
    u32 trainerClass;

    if (clientId != BATTLE_CLIENT_NONE) {
        if (IsClientNPCTrainer(sWork.mainModule, clientId)) {
            StringBuf *name = GetClientTrainerName(sWork.mainModule, clientId, &trainerClass);
            GFL_WordSetSetStringBuffer(wordSet, index, name, TrainerClass_GetSex(trainerClass), 1, 2);
        } else {
            copyVarForText(wordSet, index, GetClientPlayerInfo(sWork.mainModule, clientId));
        }
    } else {
        copyVarForText(wordSet, index, GetCommSupporterInfo(sWork.mainModule));
    }
}

void BattleString_FormatStdMessage(StringBuf *stringBuffer, u16 message, u32 count, ...) {
    va_list list;
    u32 i;

    va_start(list, count);
    for (i = 0; i < count; i++) {
        sWork.args[i] = va_arg(list, u32);
    }
    while (i < NELEMS(sWork.args)) {
        sWork.args[i++] = 0;
    }
    va_end(list);
    BattleString_FormatStdMessageArgs(stringBuffer, message, sWork.args);
}

void BattleString_FormatStdMessageArgs(StringBuf *stringBuffer, u16 message, const u32 *args) {
    u32 i;

    for (i = 0; i < NELEMS(sSideMessages); i++) {
        if (message == sSideMessages[i]) {
            if (!IsPlayerSide(sWork.mainModule, args[0])) {
                message++;
            }
            break;
        }
    }
    FormatStdMessageCore(stringBuffer, message, args);
}

static void FormatStdMessageCore(StringBuf *stringBuffer, u16 message, const u32 *args) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[0], message, sWork.stringBuffer);
    RegisterArgWords(sWork.stringBuffer, args, sWork.wordSet);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_FormatSetMessage(StringBuf *stringBuffer, u16 message, const u32 *args) {
    u32 i;

    for (i = 0; i < NELEMS(sHandlers); i++) {
        if (message == sHandlers[i].message) {
            sHandlers[i].func(stringBuffer, message, args);
            return;
        }
    }
    FormatSetMessageDefault(stringBuffer, message, args);
}

// Finds the next word set command in a string, and returns the string after it, or NULL at its end
static const u16 *FindNextWordSetCommand(const u16 *str, u32 *category, u16 *index, u8 *param) {
    if (str != NULL) {
        u16 eom = GFL_StringBufGetTerminator();
        u16 tag = GFL_StringCommandGetIdentChar();

        while (*str != eom) {
            if (*str == tag) {
                if (GFL_StringCommandIsWordSet(str)) {
                    *param = GFL_WordSetGetCommandParameter(str, 0);
                    *category = GFL_StringCommandGetCommandCategory(str);
                    *index = GFL_StringCommandGetCommandIndex(str);
                    return GFL_StringCommandSkipCommand(str);
                }
                str = GFL_StringCommandSkipCommand(str);
            } else {
                str++;
            }
        }
        return NULL;
    }
    return NULL;
}

// Counts the Pokémon names in a message
static u8 CountMonNames(const StringBuf *stringBuffer) {
    u8 param;
    u16 index;
    u32 category;
    u8 count;
    const u16 *str;

    str = GFL_StringBufGetStringPtr(stringBuffer);
    count = 0;
    while (str != NULL) {
        str = FindNextWordSetCommand(str, &category, &index, &param);
        if (str != NULL && category == STRCMD_CATEGORY_WORD) {
            switch (index) {
            case 1:
            case 2:
            case 12:
                count++;
                break;
            }
        }
    }
    return count;
}

// Fills the word set from the arguments, by the commands in the string
static void RegisterArgWords(StringBuf *stringBuffer, const u32 *args, WordSet *wordSet) {
    u16 eom;
    u16 tag;
    u8 skip[8];
    u32 i;
    const u16 *str;

    eom = GFL_StringBufGetTerminator();
    tag = GFL_StringCommandGetIdentChar();
    for (i = 0; i < 8; i++) {
        skip[i] = 0;
    }

    // A trainer name command takes no argument of its own, so the words after it take earlier arguments
    str = GFL_StringBufGetStringPtr(stringBuffer);
    while (*str != eom) {
        if (*str == tag) {
            if (GFL_StringCommandIsWordSet(str)) {
                u16 param = GFL_WordSetGetCommandParameter(str, 0);
                u8 category = GFL_StringCommandGetCommandCategory(str);
                if (category == STRCMD_CATEGORY_WORD && GFL_StringCommandGetCommandIndex(str) == 14) {
                    for (i = param + 1; i < 8; i++) {
                        skip[i]++;
                    }
                }
            }
            str = GFL_StringCommandSkipCommand(str);
        } else {
            str++;
        }
    }

    str = GFL_StringBufGetStringPtr(stringBuffer);
    while (*str != eom) {
        if (*str == tag) {
            if (GFL_StringCommandIsWordSet(str)) {
                u32 param = GFL_WordSetGetCommandParameter(str, 0);
                u32 arg = param;
                u8 category = GFL_StringCommandGetCommandCategory(str);

                if (param >= skip[param]) {
                    arg = param - skip[param];
                }
                if (category == STRCMD_CATEGORY_NUMBER) {
                    // The command's index is the number's digits less one
                    u8 digits = GFL_StringCommandGetCommandIndex(str) + 1;
                    WordSetNumber(wordSet, param, args[arg], digits, 0, 1);
                } else {
                    switch (GFL_StringCommandGetCommandIndex(str)) {
                    case 14:
                        SetTrainerClassName(wordSet, param, args[arg]);
                        break;
                    case 0:
                        SetTrainerName(wordSet, param, args[arg]);
                        break;
                    case 2:
                        if (sWork.trueNames == FALSE) {
                            SetMonNickname(args[arg], param);
                        } else {
                            SetMonTrueNickname(args[arg], param);
                        }
                        break;
                    case 12:
                        SetMonTrueNickname(args[arg], param);
                        break;
                    case 1:
                        SetMonSpeciesName(args[arg], param);
                        break;
                    case 3:
                        loadTypeTextToStringBuffer(wordSet, param, args[arg]);
                        break;
                    case 6:
                        loadAbilityNameToStringBuffer(wordSet, param, args[arg]);
                        break;
                    case 7:
                        loadMoveNameToStringBuffer(wordSet, param, args[arg]);
                        break;
                    case 9:
                        loadItemNameToStringBuffer(wordSet, param, args[arg]);
                        break;
                    case 15:
                        loadTypeTextToStringBuffer(wordSet, param, args[arg]);
                        break;
                    }
                }
            }
            str = GFL_StringCommandSkipCommand(str);
        } else {
            str++;
        }
    }
}

static void FormatSetMessageDefault(StringBuf *stringBuffer, u16 message, const u32 *args) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[1], message, sWork.stringBuffer);
    if (CountMonNames(sWork.stringBuffer) == 2) {
        FormatSetMessageTwoMons(stringBuffer, message, args);
    } else {
        FormatSetMessageOneMon(stringBuffer, message, args);
    }
}

// A message about one Pokémon, args[0]
static void FormatSetMessageOneMon(StringBuf *stringBuffer, u16 message, const u32 *args) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[1], (u16)(message + GetMonVariant(args[0])), sWork.stringBuffer);
    RegisterArgWords(sWork.stringBuffer, args, sWork.wordSet);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

// A message about two Pokémon, args[0] and args[1], in seven variants: three for the player's Pokémon by the other's
// variant, and two each for a wild or a foe's Pokémon, by whether the other is of the same kind
static void FormatSetMessageTwoMons(StringBuf *stringBuffer, u16 message, const u32 *args) {
    u8 target = args[1];
    int variant = GetMonVariant(args[0]);

    switch (variant) {
    case 0:
        message = message + GetMonVariant(target);
        // Only this layout matches: the original's case 0 jumps past the test of the other cases
        goto load;
    case 1:
        message += 3;
        break;
    case 2:
        message += 5;
        break;
    }
    if (variant == GetMonVariant(target)) {
        message += 1;
    }
load:
    GFL_MessageDataLoadStringBuffer(sWork.messageData[1], message, sWork.stringBuffer);
    RegisterArgWords(sWork.stringBuffer, args, sWork.wordSet);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

// An item raised a stat: args are the Pokémon, the item, the stat and how many stages
static void FormatItemStatRise(StringBuf *stringBuffer, u16 message, const u32 *args) {
    u8 stat = args[2] - 1;
    int degree = 0;
    int variant;
    int base;

    if ((int)args[3] >= 3) {
        degree = 2;
    }
    if (args[3] == 2) {
        degree = 1;
    }
    message += degree * 21;
    variant = GetMonVariant(args[0]);
    SetMonNickname(args[0], 0);
    loadItemNameToStringBuffer(sWork.wordSet, 1, args[1]);
    // The stat's message, before the variant is added: only a variable of its own puts the variant second in the add
    base = message + stat * 3;
    GFL_MessageDataLoadStringBuffer(sWork.messageData[1], (u16)(base + variant), sWork.stringBuffer);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

// A stat rose or fell: args are the Pokémon, the stat and how many stages
static void FormatStatChange(StringBuf *stringBuffer, u16 message, const u32 *args) {
    u8 stat = args[1] - 1;
    int degree = 0;

    if ((int)args[2] >= 3) {
        degree = 2;
    }
    if (args[2] == 2) {
        degree = 1;
    }
    message += degree * 21;
    SetMonNickname(args[0], 0);
    GFL_MessageDataLoadStringBuffer(sWork.messageData[1], (u16)(message + stat * 3 + GetMonVariant(args[0])),
                                    sWork.stringBuffer);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

// A stat can't go any higher or lower: args are the Pokémon and the stat
static void FormatStatLimit(StringBuf *stringBuffer, u16 message, const u32 *args) {
    u8 stat = args[1] - 1;

    SetMonNickname(args[0], 0);
    GFL_MessageDataLoadStringBuffer(sWork.messageData[1], (u16)(message + stat * 3 + GetMonVariant(args[0])),
                                    sWork.stringBuffer);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

// Picks one of three messages by whose client args[0] is
static void FormatClientSideMessage(StringBuf *stringBuffer, u16 message, const u32 *args) {
    u8 clientId = args[0];

    if (clientId != GetPlayerClientID(sWork.mainModule)) {
        if (IsClientNPCTrainer(sWork.mainModule, clientId)) {
            message = 0x23;
        } else {
            message = 0x22;
        }
    } else {
        message = 0x21;
    }
    GFL_MessageDataLoadStringBuffer(sWork.messageData[0], message, sWork.stringBuffer);
    RegisterArgWords(sWork.stringBuffer, args, sWork.wordSet);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_FormatMoveMessage(StringBuf *stringBuffer, u8 monId, u16 move) {
    int variant = GetMonVariant(monId);

    SetMonNickname(monId, 0);
    move *= 3;
    GFL_MessageDataLoadStringBuffer(sWork.messageData[2], (u16)(move + variant), sWork.stringBuffer);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_LoadTrainerWinLoseMessage(StringBuf *stringBuffer, u16 trainerId, u32 result) {
    if (trainerId >= 0x800) {
        BattleSetup *setup = GetBattleSetupParam(sWork.mainModule);
        if (result == BATTLE_RESULT_DEFEAT) {
            GFL_StringBufCopy(stringBuffer, setup->trainerWinMessage);
        } else {
            GFL_StringBufCopy(stringBuffer, setup->trainerLoseMessage);
        }
    } else if (trainerId != 0) {
        u16 message = (trainerId - 1) * 3;
        if (result == BATTLE_RESULT_DEFEAT) {
            message += 1;
        } else {
            message += 2;
        }
        GFL_MessageDataLoadStringBuffer(sWork.messageData[7], message, stringBuffer);
    }
}

void BattleString_LoadUIMessage(StringBuf *stringBuffer, u16 message) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[3], message, stringBuffer);
}

void BattleString_FormatLearnMessage(StringBuf *stringBuffer, u16 message, const u32 *args) {
    FormatLearnMessageCore(stringBuffer, message, args);
}

static void FormatLearnMessageCore(StringBuf *stringBuffer, u16 message, const u32 *args) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[5], message, sWork.stringBuffer);
    sWork.trueNames = TRUE;
    RegisterArgWords(sWork.stringBuffer, args, sWork.wordSet);
    sWork.trueNames = FALSE;
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_FormatYesNoMessage(StringBuf *stringBuffer, u16 message, const u32 *args) {
    FormatYesNoMessageCore(stringBuffer, message, args);
}

static void FormatYesNoMessageCore(StringBuf *stringBuffer, u16 message, const u32 *args) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[6], message, sWork.stringBuffer);
    RegisterArgWords(sWork.stringBuffer, args, sWork.wordSet);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_FormatLevelUpGains(StringBuf *stringBuffer, int hp, int attack, int defense, int specialAttack,
                                     int specialDefense, int speed) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[3], 0x10, sWork.stringBuffer);
    WordSetNumber(sWork.wordSet, 0, hp, 2, 0, 1);
    WordSetNumber(sWork.wordSet, 1, attack, 2, 0, 1);
    WordSetNumber(sWork.wordSet, 2, defense, 2, 0, 1);
    WordSetNumber(sWork.wordSet, 3, specialAttack, 2, 0, 1);
    WordSetNumber(sWork.wordSet, 4, specialDefense, 2, 0, 1);
    WordSetNumber(sWork.wordSet, 5, speed, 2, 0, 1);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_FormatLevelUpStats(StringBuf *stringBuffer, int hp, int attack, int defense, int specialAttack,
                                     int specialDefense, int speed) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[3], 0x11, sWork.stringBuffer);
    WordSetNumber(sWork.wordSet, 0, hp, 3, 0, 1);
    WordSetNumber(sWork.wordSet, 1, attack, 3, 0, 1);
    WordSetNumber(sWork.wordSet, 2, defense, 3, 0, 1);
    WordSetNumber(sWork.wordSet, 3, specialAttack, 3, 0, 1);
    WordSetNumber(sWork.wordSet, 4, specialDefense, 3, 0, 1);
    WordSetNumber(sWork.wordSet, 5, speed, 3, 0, 1);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_FormatMovieScriptMessage(StringBuf *stringBuffer, u32 message) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[9], message, sWork.stringBuffer);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_FormatMovieMessage(StringBuf *stringBuffer, u16 message) {
    GFL_MessageDataLoadStringBuffer(sWork.messageData[10], message, sWork.stringBuffer);
    GFL_WordSetFormatStringBuffer(sWork.wordSet, stringBuffer, sWork.stringBuffer);
}

void BattleString_SetStudioWords(void) {
    PlayerInfo *player = GetPlayerInfo(sWork.mainModule);

    SetMonSpeciesName(0, 0);
    copyVarForText(sWork.wordSet, 1, player);
}
