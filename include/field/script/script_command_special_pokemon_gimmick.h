#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_SPECIAL_POKEMON_GIMMICK_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_SPECIAL_POKEMON_GIMMICK_H

// Overlay 12's scrcmd_sp_poke_gimmick.c (a guess after overlay 129's file): the script commands of the special Pokémon.
// ScriptCommand_SpecialPokemonGimmick_PokemonPartyFindEx is swan's name (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_SpecialPokemonGimmick_SpecialPokemonJump(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_SpecialPokemonGimmick_SpecialPokemonAppear(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_SpecialPokemonGimmick_SpecialPokemonWaitAnimEnd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_SpecialPokemonGimmick_SpecialPokemonWaitFrame(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_SpecialPokemonGimmick_PokemonPartyFindEx(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_SpecialPokemonGimmick_SetSpecialTransferUsed(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_SpecialPokemonGimmick_ReadSaveByte(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_SPECIAL_POKEMON_GIMMICK_H
