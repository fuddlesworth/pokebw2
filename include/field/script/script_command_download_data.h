#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_DOWNLOAD_DATA_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_DOWNLOAD_DATA_H

// Overlay 12's scrcmd_download_data.c (a descriptive name): script commands 0x2B2 to 0x2B7, which read the downloaded
// data the save keeps

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

// MemoryLinkCheckMusical's mode: whether the downloaded Musical props were added, or whether the Musical's program
// is at least the downloaded one
enum {
    MEMORY_LINK_MUSICAL_PROPS_ADDED,
    MEMORY_LINK_MUSICAL_PROGRAM_UP_TO_DATE,
};

BOOL ScriptCommand_DownloadData_MemoryLinkCheckFlag(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DownloadData_MemoryLinkGetVar(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DownloadData_MemoryLinkIsPlayerLinked(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DownloadData_WordSetMemoryLinkPlayerName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DownloadData_MemoryLinkCheckMusical(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_DownloadData_MemoryLinkAddMusicalProps(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_DOWNLOAD_DATA_H
