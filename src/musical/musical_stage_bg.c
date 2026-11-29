// The ROM names this file sta_act_bg.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "musical/musical_stage_bg.h"
#include "nitro/fx.h"

// Overlay 209's sta_act_bg.c: the stage's background, a 3D model with three animations, from ARCID_MUSICAL's
// files 30 (the models), 36, 41 and 46 (their animations) on

#define STAGE_BG_FILE_MODEL 30
#define STAGE_BG_FILE_ANIM1 36
#define STAGE_BG_FILE_ANIM2 46
#define STAGE_BG_FILE_ANIM3 41

static void StageBg_UnloadBg(StaActBg *bg);

static SRTMatrix sStageBgMatrix = {
    { FX32_CONST(16), FX32_CONST(3), FX32_CONST(-6) },
    { FX32_CONST(0.2), FX32_CONST(0.2), FX32_CONST(0.2) },
};

StaActBg *StageBg_InitSystem(HeapID heapId, StaActing *stage) {
    StaActBg *bg = GFL_HeapAllocate(heapId, sizeof(StaActBg), FALSE, "sta_act_bg.c", 81);

    bg->heapId = heapId;
    bg->stage = stage;
    bg->scroll = 0;
    bg->mdlResource = NULL;
    return bg;
}

void StageBg_TermSystem(StaActBg *bg) {
    if (bg->mdlResource != NULL) {
        StageBg_UnloadBg(bg);
    }
    GFL_HeapFree(bg);
}

void StageBg_UpdateSystem(StaActBg *bg) {
    u8 i;

    if (bg->mdlResource != NULL) {
        for (i = 0; i < 3; i++) {
            GFL_G3DActorStepAnimFrameLoop(bg->actor, i, FX32_ONE);
        }
    }
}

void StageBg_DrawSystem(StaActBg *bg) {
    if (bg->mdlResource != NULL) {
        MTX_Identity33_(&sStageBgMatrix.rotation);
        GFL_G3DSystemDrawObj(bg->actor, &sStageBgMatrix);
    }
}

void StageBg_LoadBg(StaActBg *bg, u8 bgNumber) {
    u8 i;

    if (bg->mdlResource != NULL) {
        StageBg_UnloadBg(bg);
    }
    bg->mdlResource = GFL_G3DSystemReadArcSystemResource(ARCID_MUSICAL, bgNumber + STAGE_BG_FILE_MODEL);
    bg->animResource[0] = GFL_G3DSystemReadArcSystemResource(ARCID_MUSICAL, bgNumber + STAGE_BG_FILE_ANIM1);
    bg->animResource[1] = GFL_G3DSystemReadArcSystemResource(ARCID_MUSICAL, bgNumber + STAGE_BG_FILE_ANIM2);
    bg->animResource[2] = GFL_G3DSystemReadArcSystemResource(ARCID_MUSICAL, bgNumber + STAGE_BG_FILE_ANIM3);
    if (GFL_G3DResourceUploadTexData(bg->mdlResource)) {
        bg->mdl = GFL_G3DMdlCreate(bg->mdlResource, 0, bg->mdlResource);
        for (i = 0; i < 3; i++) {
            bg->anms[i] = GFL_G3DAnimCreate(bg->mdl, bg->animResource[i], 0);
        }
        bg->actor = GFL_G3DActorCreate(bg->mdl, bg->anms, 3);
        for (i = 0; i < 3; i++) {
            GFL_G3DActorBindAnim(bg->actor, i);
        }
    }
}

static void StageBg_UnloadBg(StaActBg *bg) {
    u8 i;

    GFL_G3DActorFree(bg->actor);
    for (i = 0; i < 3; i++) {
        GFL_G3DAnimFree(bg->anms[i]);
    }
    GFL_G3DMdlFree(bg->mdl);
    for (i = 0; i < 3; i++) {
        GFL_G3DResourceFree(bg->animResource[i]);
    }
    GFL_G3DResourceFreeTexData(bg->mdlResource);
    GFL_G3DResourceFree(bg->mdlResource);
    bg->mdlResource = NULL;
}

void StageBg_SetScrollOffset(StaActBg *bg, u16 scroll) {
    bg->scroll = scroll;
}
