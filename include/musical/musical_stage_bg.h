#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_BG_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_BG_H

// Overlay 209's sta_act_bg.c: the stage's background, an animated 3D model of the musical's archive

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

struct StageBg {
    HeapID heapId;
    // NULL in the photo
    StageActing *stage;
    // How far the stage has scrolled, in pixels
    u16 scroll;
    u8 unkA[0x12];
    // The model's resource, NULL until a background is loaded
    G3DResource *mdlResource;
    G3DResource *animResource[3];
    G3DModel *mdl;
    G3DAnimation *anms[3];
    G3DActor *actor;
};

StageBg *StageBg_InitSystem(HeapID heapId, StageActing *stage);
void StageBg_TermSystem(StageBg *bg);
void StageBg_UpdateSystem(StageBg *bg);
void StageBg_DrawSystem(StageBg *bg);
void StageBg_LoadBg(StageBg *bg, u8 bgNumber);
void StageBg_SetScrollOffset(StageBg *bg, u16 scroll);

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_BG_H
