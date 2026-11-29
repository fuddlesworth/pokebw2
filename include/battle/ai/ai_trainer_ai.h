#ifndef POKEBW2_BATTLE_AI_AI_TRAINER_AI_H
#define POKEBW2_BATTLE_AI_AI_TRAINER_AI_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "struct_decls.h"

// The trainer AI, which scores each of the Pokemon's moves by running an AI script for every flag in its AI flags,
// and chooses the move with the highest score
#define OVERLAY_TRAINER_AI OVERLAY_ID(170)

// The move that TrainerAI_GetChosenMove returns when the AI decides to flee
#define TRAI_MOVE_FLEE 4

VM *TrainerAI_CreateVM(BattleMainModule *mainModule, BattleServerFlow *serverFlow, BattlePokemonCon *pokemonCon,
                       u32 aiFlags, HeapID heapId);
void TrainerAI_DeleteVM(VM *vm);
// usableMoves has one entry per move slot, 0 if the move can't be chosen
void TrainerAI_Setup(VM *vm, const u8 *usableMoves, u8 attackerPosition);
// Returns TRUE if the AI ran out of time, and has to continue in the next call
BOOL TrainerAI_Think(VM *vm);
u8 TrainerAI_GetChosenMove(VM *vm);
u8 TrainerAI_GetChosenTarget(VM *vm);

#endif // POKEBW2_BATTLE_AI_AI_TRAINER_AI_H
