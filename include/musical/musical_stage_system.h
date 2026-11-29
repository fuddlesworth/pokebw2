#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_SYSTEM_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_SYSTEM_H

// Overlay 12's musical_stage_sys.c: the proc that runs overlay 209's stage, and the Pokémon on it

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

struct MusicalStageParam {
    // Overlay 211's communication work
    MusicalCommFunctionWork *comm;
    MusicalPokemon *pokes[4];
    MusicalProgram *program;
    Ov210Work *ov210;
    u32 unk1C;
};

MusicalStageParam *MusicalStageParam_Create(HeapID heapId, MusicalCommFunctionWork *comm);
void MusicalStageParam_Free(MusicalStageParam *param);
// Puts a Pokémon on the stage
void MusicalStageParam_SetPlayerPokemon(MusicalStageParam *param, u8 pos, MusicalPokemon *pokemon);
void MusicalStageParam_CreateNpcPokemon(MusicalStageParam *param, u8 pos, u16 species, u8 form, u32 personality,
                                        u16 handPropUse, HeapID heapId);
void MusicalStageParam_SetCommPokemon(MusicalStageParam *param, u8 pos, MusicalPokemon *pokemon);
void MusicalStageParam_SetEquip(MusicalStageParam *param, u8 pos, u8 slot, u16 itemId, s16 rotation, u8 order);

extern GameProcFunctions MUSICAL_STAGE_PROC_FUNCTIONS;

// Overlay 209's stage (sta_acting.c), whose main function returns TRUE once the show has faded out
StageActing *StageActing_Init(MusicalStageParam *param, HeapID heapId);
void StageActing_Term(StageActing *stage);
BOOL StageActing_Main(StageActing *stage);

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_SYSTEM_H
