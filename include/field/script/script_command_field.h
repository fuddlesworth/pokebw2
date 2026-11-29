#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_H

// Overlay 36's scrcmd_field.c (a descriptive name): script commands of the field, its subscreen and a check of a
// sentence's two words against two set phrases. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "field/script/script.h"
#include "struct_decls.h"

BOOL ScriptCommand_Field_FieldSubscreenChange(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Field_FieldSubscreenReturn(VM *vm, FieldScriptEnv *env);
// FIELD_SCRIPT_SUB_EVENT_FINISH_FUNCS's entry for the subscreen
BOOL FieldScriptSubEventFinish_Subscreen(FinishScriptSubEventsWork *work, u32 *state);
BOOL ScriptCommand_Field_CheckEasyChatWordPair(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_H
