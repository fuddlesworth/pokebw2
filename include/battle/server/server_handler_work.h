#ifndef POKEBW2_BATTLE_SERVER_SERVER_HANDLER_WORK_H
#define POKEBW2_BATTLE_SERVER_SERVER_HANDLER_WORK_H

// Overlay 167's btl_handler_work.c, named descriptively: the stack of the handler commands' work, with the state of
// the event that pushed them. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it
// has them

#include "types.h"
#include "struct_decls.h"

struct BattleActionState {
    union {
        u32 raw;
        struct {
            u32 useItemNumber : 10;
            // The top of the work stack, and where PushState saved it
            u32 workPosition : 9;
            u32 savedPosition : 9;
            u32 previousResult : 1;
            u32 result : 1;
            u32 used : 1;
            u32 unk31 : 1;
        };
    };
    // The stack of the handler commands' work
    u8 work[500];
};

void InitState(BattleActionState *state);
u32 PushState(BattleActionState *state, u32 command);
u32 PushStateUseItem(BattleActionState *state, u16 item, u32 command);
void PopState(BattleActionState *state, u32 value, u32 command);
u16 GetUseItemNumber(BattleActionState *state);
BOOL IsUsed(BattleActionState *state);
void SetResult(BattleActionState *state, BOOL result);
BOOL GetPreviousResult(BattleActionState *state);
BOOL GetResult(BattleActionState *state);
void *PushWork(BattleActionState *state, u32 command, u32 monId);
void PopWork(BattleActionState *state, void *work);

#endif // POKEBW2_BATTLE_SERVER_SERVER_HANDLER_WORK_H
