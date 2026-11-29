#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_SCRIPT_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_SCRIPT_H

// Overlay 209's sta_act_script.c: runs the program's scripts, up to 10 at once, each in a VM with the commands of
// script_command.c, and the tasks the commands start

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nnsys/fnd.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

#define STAGE_SCRIPT_MAX 10

// StageScript.flags
#define STAGE_SCRIPT_FLAG_END 0x1
// Runs in step with the other synced scripts, waiting for them at STAGE_SCRIPT_FLAG_WAIT_SYNC
#define STAGE_SCRIPT_FLAG_SYNC 0x2
#define STAGE_SCRIPT_FLAG_WAIT_SYNC 0x4
// The script owns its file, which is freed with it
#define STAGE_SCRIPT_FLAG_OWN_FILE 0x8

typedef struct {
    StaActScriptSys *sys;
    VM *vm;
    const void *data;
    void *file;
    // Frames the script has run
    u32 frame;
    // Frames until the script runs again
    u16 wait;
    u16 flags;
    // The Pokémon the script moves
    u8 pokemonNumber;
    u8 index;
} StageScript;

// A task a script command started, and its work, which is freed with it
typedef struct {
    NNSFndLink link;
    void *work;
    TCB *tcb;
} StageScriptTask;

struct StaActScriptSys {
    HeapID heapId;
    TCBManager *tcbManager;
    void *tcbWork;
    StageScript *scripts[STAGE_SCRIPT_MAX];
    StaActing *stage;
    NNSFndList tasks;
};

StaActScriptSys *StageScript_InitSystem(HeapID heapId, StaActing *stage);
void StageScript_TermSystem(StaActScriptSys *sys);
void StageScript_UpdateSystem(StaActScriptSys *sys);
StageScript *StageScript_CreateScript(StaActScriptSys *sys, const void *data, BOOL sync);
// Runs the script at an index of a file of scripts, a table of their offsets, which the script frees
void StageScript_CreateScriptFile(StaActScriptSys *sys, u32 *file, u32 index, u8 pokemonNumber);
u8 StageScript_GetScriptNumber(StaActScriptSys *sys);
StageScriptTask *StageScript_AddTask(StaActScriptSys *sys, TCBFunction func, void *work, u32 priority);
void StageScript_DelTask(StaActScriptSys *sys, StageScriptTask *task);

// script_command.c's commands
extern VMCommand STAGE_SCRIPT_COMMANDS[];
#define STAGE_SCRIPT_COMMAND_COUNT 54

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_SCRIPT_H
