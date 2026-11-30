// The script commands that set the words of messages: names of the player, rival, items, moves, Pokémon, places and
// the rest, and numbers. The ROM has no name for the file; scrcmd_word.c is descriptive. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Additional helper and table names, and those of commands 0x207, 0x208, 0x275 and 0x298, are our descriptive guesses.
#include "types.h"
#include "field/event/event_day_care.h"
#include "field/event/event_one_time_gifts.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "field/script/script_command_word.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_item.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_word_set.h"
#include "system/zone/zone_data.h"

typedef void (*WordSetLoadFunction)(WordSet *wordSet, u32 index, u32 value);
// The trainer class loaders take the class as a u8
typedef void (*WordSetLoadByteFunction)(WordSet *wordSet, u32 index, u8 value);

static BOOL loadAllItemText(VM *vm, FieldScriptEnv *env, WordSetLoadFunction load);
static BOOL loadAllPkmNameText(VM *vm, FieldScriptEnv *env, WordSetLoadFunction load);
static BOOL WordSet_LoadTrainerClassFromScript(VM *vm, FieldScriptEnv *env, WordSetLoadByteFunction load);

BOOL ScriptCommand_Word_WordSetPlayerName(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptWork_GetFieldWork(work);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(FieldScriptEnv_GetGameData(env));

    WordSet *wordSet = ScriptWork_GetWordSet(work);

    copyVarForText(wordSet, VM_Read8(vm), playerInfo);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetLoadRivalName(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    ScriptWork_GetFieldWork(work);
    RivalDataSave *rival = getHollow_RivalData(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)));
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u8 index = VM_Read8(vm);

    GFL_WordSetLoadString(wordSet, index, getPtrToRivalName(rival));
    return FALSE;
}

static BOOL loadAllItemText(VM *vm, FieldScriptEnv *env, WordSetLoadFunction load) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    load(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetItemName(VM *vm, FieldScriptEnv *env) {
    return loadAllItemText(vm, env, loadItemNameToStringBuffer);
}

BOOL ScriptCommand_Word_WordSetItemNameWithArticle(VM *vm, FieldScriptEnv *env) {
    return loadAllItemText(vm, env, loadItemTextNameToStringBuffer);
}

// The item's name, plural when there are more than one, or with its article
BOOL ScriptCommand_Word_WordSetItemNameEx(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 item = ScriptReadAny(vm, env);
    u16 count = ScriptReadAny(vm, env);
    u8 withArticle = VM_Read8(vm);

    if (count > 1) {
        loadItemsNameToStringBuffer(wordSet, index, item);
    } else if (withArticle) {
        loadItemTextNameToStringBuffer(wordSet, index, item);
    } else {
        loadItemNameToStringBuffer(wordSet, index, item);
    }
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetTMMoveName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadMoveNameToStringBuffer(wordSet, index, PML_ItemGetTMMoveID(ScriptReadAny(vm, env)));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetMoveName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadMoveNameToStringBuffer(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetPokemonTypeName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadTypeTextToStringBuffer(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

static BOOL loadAllPkmNameText(VM *vm, FieldScriptEnv *env, WordSetLoadFunction load) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    load(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetPokemonSpecies(VM *vm, FieldScriptEnv *env) {
    return loadAllPkmNameText(vm, env, WordSet_LoadSpeciesName);
}

BOOL ScriptCommand_Word_WordSetPokemonSpeciesWithArticle(VM *vm, FieldScriptEnv *env) {
    return loadAllPkmNameText(vm, env, loadPokemonTextNameToStringBuffer);
}

BOOL ScriptCommand_Word_WordSetItemPocketName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 item = ScriptReadAny(vm, env);
    FieldScriptEnv_GetHeapID(env);

    loadBagPocketNameToStringBuffer(
        wordSet, index, BagSave_GetActualItemPocket(GameData_GetBag(FieldScriptEnv_GetGameData(env)), item));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetPartyPokemonSpecies(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u8 index = VM_Read8(vm);
    u16 slot = ScriptReadAny(vm, env);

    setPartyPokemonSpeciesNameToStringBuffer(wordSet, index, PokemonParty_GetPkm(GameData_GetParty(gameData), slot));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetPartyPokemonName(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u8 index = VM_Read8(vm);
    u16 slot = ScriptReadAny(vm, env);

    loadPokemonNicknameToStringBuffer(wordSet, index, PokemonParty_GetPkm(GameData_GetParty(gameData), slot));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetDaycarePokemonSpecies(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 slot = ScriptReadAny(vm, env);

    setPartyPokemonSpeciesNameToStringBuffer(
        wordSet, index, DayCare_GetPkm(Field_GetDayCare(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))), slot));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetDaycarePokemonName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 slot = ScriptReadAny(vm, env);

    loadPokemonNicknameToStringBuffer(
        wordSet, index, DayCare_GetPkm(Field_GetDayCare(GSYS_GetField(FieldScriptEnv_GetGameSystem(env))), slot));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetNumber(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 number = ScriptReadAny(vm, env);
    u16 digits = ScriptReadAny(vm, env);

    WordSetNumber(wordSet, index, number, digits, 0, TRUE);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetPlaceName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadLocationNameToStringBuffer(wordSet, index, ZoneData_GetPlaceNameID(ScriptReadAny(vm, env)));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetTrendName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadSayingForDisplay(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetCountry(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadCountryToStringBuffer(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetHobbyName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadHobbyNameToStringBuffer(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetSurveyAnswer(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 answer = ScriptReadAny(vm, env);

    loadQuestionnaireAnswerToStringBuffer(wordSet, index, answer);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetPassPowerName(VM *vm, FieldScriptEnv *env) {
    u8 index = VM_Read8(vm);
    u16 passPower = ScriptReadAny(vm, env);

    loadPassPowerToStringBuffer(ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env)), index, passPower);
    return FALSE;
}

static BOOL WordSet_LoadTrainerClassFromScript(VM *vm, FieldScriptEnv *env, WordSetLoadByteFunction load) {
    u8 index = VM_Read8(vm);
    u16 value = ScriptReadAny(vm, env);

    load(ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env)), index, value);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetTrainerClassName(VM *vm, FieldScriptEnv *env) {
    return WordSet_LoadTrainerClassFromScript(vm, env, loadTrainerTypeText);
}

BOOL ScriptCommand_Word_WordSetTrainerClassNameWithArticle(VM *vm, FieldScriptEnv *env) {
    return WordSet_LoadTrainerClassFromScript(vm, env, loadTrainerTypeWithArticleToStringBuffer);
}

BOOL ScriptCommand_Word_WordSetPasserbyCount(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    TrainerGameInfoSave *info = getTrainerGameInfoAddress(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)));
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u8 index = VM_Read8(vm);

    WordSetNumber(wordSet, index, TrainerCard_GetPasserbyCount(info), 9, 1, TRUE);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetThankedCount(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    TrainerGameInfoSave *info = getTrainerGameInfoAddress(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)));
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u8 index = VM_Read8(vm);

    WordSetNumber(wordSet, index, TrainerCard_GetThankedCount(info), 9, 1, TRUE);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetMedalName(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 medal = ScriptReadAny(vm, env);

    loadMedalNameToStringBuffer(wordSet, index, medal);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetMedalRank(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

#ifdef BLACK2
    loadMedalRankToStringBuffer(wordSet, index, ScriptReadAny(vm, env), 23);
#else
    loadMedalRankToStringBuffer(wordSet, index, ScriptReadAny(vm, env), 22);
#endif
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetEmptyFileMessage(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 messageId = ScriptReadAny(vm, env);

    loadFromEmptyFile(wordSet, index, messageId);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetLoadAbility(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadAbilityNameToStringBuffer(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetLoadNature(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);

    loadNatureToStringBuffer(wordSet, index, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetFunfestMission(VM *vm, FieldScriptEnv *env) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    u8 index = VM_Read8(vm);
    u16 value = ScriptReadAny(vm, env);
    u16 arg = ScriptReadAny(vm, env);

    WordSet_LoadFestivalMission(wordSet, index, value, arg);
    return FALSE;
}

BOOL ScriptCommand_Word_WordSetLoadJoinAvenueName(VM *vm, FieldScriptEnv *env) {
    u16 name[22];
    StringBuf *stringBuf;
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));
    JoinAvenueInfo *info =
        JoinAvenue_GetInfo(SaveControl_GetJoinAvenue(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env))));
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    u8 index = VM_Read8(vm);

    JoinAvenue_GetParam(info, JOIN_AVENUE_INFO_NAME, name);
    stringBuf = GFL_StringBufCreate(21, heapId);
    GFL_StringBufLoadString(stringBuf, name);
    GFL_WordSetSetStringBuffer(wordSet, index, stringBuf, 2, 1, 2);
    GFL_StringBufFree(stringBuf);
    return FALSE;
}
