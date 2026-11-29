#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_LIGHT_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_LIGHT_H

// Overlay 209's sta_act_light.c: the stage's spotlights, cell actors drawn over the stage, and the one that follows
// the Pokémon in the limelight

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "struct_decls.h"

struct StageLight {
    // The light's kind, 0 for none
    u32 type;
    GXRgb color;
    u8 alpha;
    VecFx32 pos;
    u32 paramA;
    u32 paramB;
    CellActor *actor;
};

struct StageLightSystem {
    HeapID heapId;
    // NULL when the lights don't follow a stage, as in the photo
    StageActing *stage;
    StageLight lights[4];
    // Whether the light that follows the Pokémon in the limelight is shown
    BOOL followActive;
    u8 unk8C[0x18];
    CellActor *followActor;
    CellActorUnit *cellActorUnit;
    u32 palette;
    u32 chars;
    u32 cellAnims;
};

StageLightSystem *StageLight_InitSystem(HeapID heapId, StageActing *stage);
void StageLight_TermSystem(StageLightSystem *sys);
void StageLight_UpdateSystem(StageLightSystem *sys);
void StageLight_DrawSystem(StageLightSystem *sys);
StageLight *StageLight_AddLight(StageLightSystem *sys, u32 type);
void StageLight_DelLight(StageLightSystem *sys, StageLight *light);
void StageLight_SetPosition(StageLightSystem *sys, StageLight *light, VecFx32 *pos);
void StageLight_GetPosition(StageLightSystem *sys, StageLight *light, VecFx32 *pos);
void StageLight_SetColor(StageLightSystem *sys, StageLight *light, GXRgb color, u8 alpha);
void StageLight_SetElemB(StageLightSystem *sys, StageLight *light, u32 paramA, u32 paramB);

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_LIGHT_H
