#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_WORD_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_WORD_H

// Overlay 36's scrcmd_word.c: the script commands that set the words of messages. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except our descriptive ones of commands 0x207, 0x208, 0x275
// and 0x298

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_Word_WordSetPlayerName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetLoadRivalName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetItemName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetItemNameWithArticle(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetItemNameEx(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetTMMoveName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetMoveName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetPokemonTypeName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetPokemonSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetPokemonSpeciesWithArticle(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetItemPocketName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetPartyPokemonSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetPartyPokemonName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetDaycarePokemonSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetDaycarePokemonName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetNumber(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetPlaceName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetTrendName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetCountry(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetHobbyName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetSurveyAnswer(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetPassPowerName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetTrainerClassName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetTrainerClassNameWithArticle(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetPasserbyCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetThankedCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetMedalName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetMedalRank(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetEmptyFileMessage(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetLoadAbility(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetLoadNature(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetFunfestMission(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Word_WordSetLoadJoinAvenueName(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_WORD_H
