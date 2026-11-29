#ifndef POKEBW2_ENTRALINK_FUNFEST_FUNFEST_SCRIPT_COMMAND_FUNFEST_H
#define POKEBW2_ENTRALINK_FUNFEST_FUNFEST_SCRIPT_COMMAND_FUNFEST_H

// Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"

BOOL ScriptCommand_Funfest_FunfestBGMReturn(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestMissionStart(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestMissionBroadcast(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestActorDelete(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestGetGenericInfo(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestGetItemExchangeInfo(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestGetItemSaleInfo(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestGetPokemonQuizInfo(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestGetPokemonQuizSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_FunfestGetPokemonQuizBogusSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_IsFunfestMissionAvailable(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Funfest_HasPassPower(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_ENTRALINK_FUNFEST_FUNFEST_SCRIPT_COMMAND_FUNFEST_H
