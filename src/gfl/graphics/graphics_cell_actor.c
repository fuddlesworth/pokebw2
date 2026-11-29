// The ROM names this file clact.c.
#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_cell_actor_itcm.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/graphics/graphics_vram_manager.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/mi.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"

// The OAM managers, renderer, units of actors and resources of the cell actor system

// A resource that is not loaded
#define CELL_ACTOR_RESOURCE_NONE 0xffffffff
// Positions that are not relative to a surface of the renderer
#define CELL_ACTOR_SURFACE_NONE 0xffff

struct CellActorCharResource {
    NNSG2dImageProxy proxy;
    void *data;
    // The characters a VRAM transfer cell animation sends from
    NNSG2dCharacterData *transferChar;
    VRAMAlloc allocMain;
    VRAMAlloc allocSub;
    // Whether data is someone else's, which freeing the resource leaves
    u32 extData : 1;
    u32 size : 30;
    u32 free : 1;
};

struct CellActorPlttResource {
    NNSG2dImagePaletteProxy proxy;
    u32 size : 31;
    u32 free : 1;
};

struct CellActorCellAnimResource {
    void *cellFile;
    void *animFile;
    NNSG2dCellDataBank *cells;
    NNSG2dAnimBankData *anims;
    BOOL free;
};

typedef struct {
    u16 charCount;
    u16 plttCount;
    u16 cellAnimCount;
    u16 spareCount;
    // Where in OBJ VRAM the resources go, in 32-byte units
    u16 offsetMain;
    u16 offsetSub;
} CellActorResourceManagerSetup;

typedef struct {
    NNSG2dOamRegisterFunction oamRegister;
    NNSG2dAffineRegisterFunction affineRegister;
    NNSG2dRndCellCullingFunction culling;
} CellActorSurfaceFuncs;

// A transfer of a VRAM transfer cell animation's characters, at the vertical blank
struct CellActorTransferTask {
    void *src;
    u32 dst;
    u32 size;
    u32 screen;
};

// The resources an actor is made with
typedef struct {
    u16 charIdx;
    u16 plttIdx;
    CellActorCharResource *chars;
    CellActorPlttResource *pltt;
    NNSG2dCellDataBank *cells;
    NNSG2dAnimBankData *anims;
    NNSG2dMultiCellDataBank *mcBank;
    NNSG2dAnimBankData *mcAnims;
    NNSG2dCharacterData *transferChar;
} CellActorResourceSetup;

// What the renderers pass the OAM-draw callback of a surface for each OAM; the first fields alias the start of the
// renderer core (NNSG2dRndCoreInstance), so skip is its draw-enable flag and oam the OAM being drawn
typedef struct {
    u8 unk0[0x30];
    BOOL skip;
    fx32 zFor3DSoftwareSprite;
    GXOamAttr oam;
} CellActorDrawState;

CellActorSystem *g_CellActorSystem;

void CellActorRenderer_InitForSystem(CellActorRenderer *renderer, const CellActorSystemSetup *setup, HeapID heapId);
static void CellActorSystem_SetUpdating(BOOL updating);
static BOOL CellActorSystem_IsUpdating(void);
static void CellActorSystem_SetOamReady(BOOL ready);
static BOOL CellActorSystem_IsOamReady(void);
static void CellActorSystem_ResetOamBuffersIfReady(void);
static void CellActorSystem_DrawUnits(void);
static void CellActorUnit_Link(CellActorUnit *unit);
static void CellActorUnit_Unlink(CellActorUnit *unit);
static void CellActorOamManager_InitAll(CellActorOamManager *mans, u8 fromMain, u8 numberMain, u8 fromSub,
                                        u8 numberSub);
static void CellActorOamManager_ShutdownAll(CellActorOamManager *mans);
static void CellActorOamManager_ApplyAll(CellActorOamManager *mans);
static void CellActorOamManager_ResetAll(CellActorOamManager *mans);
static void CellActorOamManager_Init(CellActorOamManager *man, u8 from, u8 num, u32 type);
static void CellActorOamManager_Apply(CellActorOamManager *man);
static void CellActorOamManager_Reset(CellActorOamManager *man);
static void CellActorRenderer_Init(CellActorRenderer *renderer, const CellActorSurfaceSetup *setups, u16 count,
                                   HeapID heapId);
static void CellActorRenderer_Free(CellActorRenderer *renderer);
static void CellActorRenderer_SetCullCallback(CellActorRenderer *renderer, BOOL cull);
static void CellActorSurface_Init(NNSG2dRenderSurface *surface, const CellActorSurfaceSetup *setup);
static void CellActorSurface_SetType(NNSG2dRenderSurface *surface, u32 screen);
static BOOL CellActorOamManager_EntryOam(CellActorOamManager *man, const GXOamAttr *oam, u16 affineIdx, u16 palette,
                                         u32 mode);
static BOOL CellActorOam_EntryMain(const GXOamAttr *oam, u16 affineIdx, BOOL doubleAffine);
static BOOL CellActorOam_EntrySub(const GXOamAttr *oam, u16 affineIdx, BOOL doubleAffine);
static u16 CellActorAffine_EntryMain(const MtxFx22 *mtx);
static u16 CellActorAffine_EntrySub(const MtxFx22 *mtx);
static BOOL CellActor_IsCellInViewTransformed(const NNSG2dCellData *cell, const MtxFx32 *mtx,
                                              const NNSG2dViewRect *view);
static BOOL CellActor_IsCellInView(const NNSG2dCellData *cell, const MtxFx32 *mtx, const NNSG2dViewRect *view);
static void CellActor_CullOam(CellActorDrawState *state, const NNSG2dViewRect *view, u32 cell, u32 oamIdx,
                              const MtxFx32 *mtx);
static BOOL CellActor_IsRectInView(fx32 posX, fx32 posY, fx32 left, fx32 right, fx32 top, fx32 bottom,
                                   const MtxFx32 *mtx, const NNSG2dViewRect *view);
static void CellActorTransfer_Init(CellActorTransfer *transfer, u8 count, HeapID heapId);
static void CellActorTransfer_Free(CellActorTransfer *transfer);
static void CellActorTransfer_AllocTasks(CellActorTransfer *transfer, u32 count, HeapID heapId);
static void CellActorTransfer_FreeTasks(CellActorTransfer *transfer);
static void CellActorTransfer_RunTasks(CellActorTransfer *transfer);
static CellActorTransferTask *CellActorTransfer_FindFreeTask(CellActorTransfer *transfer);
static BOOL CellActorTransfer_Request(NNS_GFD_DST_TYPE type, u32 dstAddr, void *src, u32 size);
static void CellActorTransferTask_Set(CellActorTransferTask *task, u32 screen, u32 dst, void *src, u32 size);
static void CellActorTransferTask_Run(CellActorTransferTask *task);
static CellActor *CellActorUnit_FindFreeActor(CellActorUnit *unit);
static void CellActorUnit_InsertActor(CellActorUnit *unit, CellActor *actor);
static void CellActorUnit_RemoveActor(CellActorUnit *unit, CellActor *actor);
static CellActor *CellActorUnit_FindInsertPositionFromHead(CellActor *head, u8 priority);
static CellActor *CellActorUnit_FindInsertPositionFromTail(CellActor *tail, u8 priority);
static void CellActor_Reset(CellActor *actor);
static void CellActor_ApplySetup(CellActor *actor, const CellActorSetup *setup, u16 surface);
static void CellActor_ApplyResource(CellActor *actor, const CellActorResourceSetup *res);
static void CellActor_GetSurfaceOffset(CellActor *actor, u32 surface, CellActorPosition *offset);
static void CellActorResourceSetup_Init(CellActorResourceSetup *res, u16 charIdx, u16 plttIdx,
                                        CellActorCharResource *chars, CellActorPlttResource *pltt,
                                        NNSG2dCellDataBank *cells, NNSG2dAnimBankData *anims);
static CellActor *CellActor_CreateFromResource(CellActorUnit *unit, const CellActorSetup *setup,
                                               const CellActorResourceSetup *res, u16 surface, HeapID heapId);
static CellActor *CellActor_CreateExFromResource(CellActorUnit *unit, const CellActorSetupEx *setup,
                                                 const CellActorResourceSetup *res, u16 surface, HeapID heapId);
static void CellActorAnim_Init(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId);
static void CellActorAnim_Free(CellActorAnim *anim);
static u32 CellActorAnim_GetType(const CellActorResourceSetup *res);
static void CellActorAnim_InitCell(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId);
static void CellActorAnim_InitVramTransfer(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId);
static void CellActorAnim_InitMultiCell(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId);
static void CellActorAnim_FreeCell(CellActorAnim *anim);
static void CellActorAnim_FreeVramTransfer(CellActorAnim *anim);
static void CellActorAnim_FreeMultiCell(CellActorAnim *anim);
static void CellActorAnim_SetSequence(CellActorAnim *anim, u16 sequence);
static void CellActorAnim_SetSequenceCell(CellActorAnim *anim, u16 sequence);
static void CellActorAnim_SetSequenceVramTransfer(CellActorAnim *anim, u16 sequence);
static void setSequenceToMultiCellAnim(CellActorAnim *anim, u16 sequence);
static void CellActorAnim_SetTime(CellActorAnim *anim, fx32 time);
static void CellActorAnim_TickCell(CellActorAnim *anim, fx32 frames);
static void CellActorAnim_TickVramTransfer(CellActorAnim *anim, fx32 frames);
static void CellActorAnim_TickMultiCell(CellActorAnim *anim, fx32 frames);
static NNSG2dAnimController *CellActorAnim_GetControl(CellActorAnim *anim);
static NNSG2dAnimController *CellActorAnim_GetControlCell(CellActorAnim *anim);
static NNSG2dAnimController *CellActorAnim_GetControlVramTransfer(CellActorAnim *anim);
static NNSG2dAnimController *CellActorAnim_GetControlMultiCell(CellActorAnim *anim);
static NNSG2dAnimController *CellActorAnim_GetControl2(CellActorAnim *anim);
static NNSG2dAnimController *CellActorAnim_GetControl2Cell(CellActorAnim *anim);
static NNSG2dAnimController *CellActorAnim_GetControl2VramTransfer(CellActorAnim *anim);
static NNSG2dAnimController *CellActorAnim_GetControl2MultiCell(CellActorAnim *anim);
static void CellActorAnim_SetFrame(CellActorAnim *anim, u16 frame);
static void CellActorAnim_SetFrameCell(CellActorAnim *anim, u16 frame);
static void CellActorAnim_SetFrameVramTransfer(CellActorAnim *anim, u16 frame);
static void CellActorAnim_SetFrameMultiCell(CellActorAnim *anim, u16 frame);
static void CellActorAnim_SetSpeedCell(CellActorAnim *anim, fx32 speed);
static void CellActorAnim_SetSpeedVramTransfer(CellActorAnim *anim, fx32 speed);
static void CellActorAnim_SetSpeedMultiCell(CellActorAnim *anim, fx32 speed);
static void CellActorAnim_Restart(CellActorAnim *anim);
static void CellActorAnim_RestartCell(CellActorAnim *anim);
static void CellActorAnim_RestartVramTransfer(CellActorAnim *anim);
static void CellActorAnim_RestartMultiCell(CellActorAnim *anim);
static const NNSG2dUserExAnimSequenceAttr *CellActorAnim_GetUserExSequenceAttributeCell(CellActorAnim *anim,
                                                                                        u32 sequence);
static const NNSG2dUserExAnimSequenceAttr *CellActorAnim_GetUserExSequenceAttributeVramTransfer(CellActorAnim *anim,
                                                                                                u32 sequence);
static const NNSG2dUserExAnimSequenceAttr *CellActorAnim_GetUserExSequenceAttributeMultiCell(CellActorAnim *anim,
                                                                                             u32 sequence);
static const NNSG2dUserExCellAttrBank *CellActorAnim_GetUserExCellAttributeBankCell(CellActorAnim *anim);
static const NNSG2dUserExCellAttrBank *CellActorAnim_GetUserExCellAttributeBankVramTransfer(CellActorAnim *anim);
static const NNSG2dUserExCellAttrBank *CellActorAnim_GetUserExCellAttributeBankMultiCell(CellActorAnim *anim);
static u32 CellActorAnim_GetSequenceCount(CellActorAnim *anim);
static u32 CellActorAnim_GetSequenceCountCell(CellActorAnim *anim);
static u32 CellActorAnim_GetSequenceCountVramTransfer(CellActorAnim *anim);
static u32 CellActorAnim_GetSequenceCountMultiCell(CellActorAnim *anim);
static void CellActorAnim_SetCallback(CellActorAnim *anim, const CellActorCallback *callback);
static void CellActorAnim_ClearCallback(CellActorAnim *anim);
static void CellActorVRAMManager_Init(CellActorResourceManager *man, HeapID heapId,
                                      const BGSystemVRAMConfig *vramConfig, const CellActorResourceManagerSetup *setup);
static void CellActorResourceManager_Free(CellActorResourceManager *man);
static BOOL CellActor_VramTypeIncludes(u32 vramType, u32 which);
static void *CellActor_ReadCharFile(ArcTool *arc, u32 fileId, BOOL compressed, HeapID heapId);
static CellActorCharResource *CellActorCharResource_AllocArray(HeapID heapId, u32 count);
static void CellActorResourceManager_SetupChars(CellActorResourceManager *man, u32 idx, NNSG2dCharacterData *charData,
                                                NNSG2dCellDataBank *transferCells, u32 vramType);
static void CellActorCharResource_FreeArray(CellActorCharResource *chars);
static void CellActor_SetCharMapping(NNSG2dCharacterData *charData, NNS_G2D_VRAM_TYPE type);
static CellActorPlttResource *CellActorPlttResource_AllocArray(HeapID heapId, u32 count);
static void CellActorResourceManager_SetupPlttRange(CellActorResourceManager *man, u32 idx, void *file, u32 vramType,
                                                    u16 offset, u16 start, u16 count);
static void CellActorResourceManager_SetupPlttEx(CellActorResourceManager *man, u32 idx, void *file, u32 vramType,
                                                 u16 offset);
static void CellActorPlttResource_FreeArray(CellActorPlttResource *pltts);
static CellActorCellAnimResource *CellActorCellAnimResource_AllocArray(HeapID heapId, u32 count);
static BOOL CellActorResourceManager_SetupCellAnims(CellActorResourceManager *man, u32 idx, void *cellFile,
                                                    void *animFile);
static void CellActorCellAnimResource_FreeArray(CellActorCellAnimResource *cellAnims);
static void CellActorResourceManager_SetupCharsFromFile(CellActorResourceManager *man, u32 idx, void *file,
                                                        u32 vramType, NNSG2dCellDataBank *transferCells);

// MWCC sorts a file's data by size, in an order that depends on where each object is declared; these are declared in
// the order that lays them out as in the ROM
static const u16 sSurfaceTypes[2] = { NNS_G2D_SURFACETYPE_MAIN2D, NNS_G2D_SURFACETYPE_SUB2D };
// Unused
const u16 gCellActorVramTypes[2] = { NNS_G2D_VRAM_TYPE_2DMAIN, NNS_G2D_VRAM_TYPE_2DSUB };
static void (*const sTransferFuncs[2])(const void *src, u32 offset, u32 size) = {
    GX_LoadOBJ,
    GXS_LoadOBJ,
};
// Global, as only functions that are never compiled read them
const NNSG2dUserExAnimSequenceAttr *(*const gCellActorAnimGetSequenceAttributeFuncs[3])(CellActorAnim *anim,
                                                                                        u32 sequence) = {
    CellActorAnim_GetUserExSequenceAttributeCell,
    CellActorAnim_GetUserExSequenceAttributeVramTransfer,
    CellActorAnim_GetUserExSequenceAttributeMultiCell,
};
static NNSG2dAnimController *(*const sAnimGetControlFuncs[3])(CellActorAnim *anim) = {
    CellActorAnim_GetControl2Cell,
    CellActorAnim_GetControl2VramTransfer,
    CellActorAnim_GetControl2MultiCell,
};
static void (*const sAnimFreeFuncs[3])(CellActorAnim *anim) = {
    CellActorAnim_FreeCell,
    CellActorAnim_FreeVramTransfer,
    CellActorAnim_FreeMultiCell,
};
static const NNSG2dRndCellCullingFunction sCullingFuncs[3] = {
    CellActor_IsCellInViewTransformed,
    CellActor_IsCellInView,
    NULL,
};
static NNSG2dAnimController *(*const sAnimGetControlFuncs2[3])(CellActorAnim *anim) = {
    CellActorAnim_GetControlCell,
    CellActorAnim_GetControlVramTransfer,
    CellActorAnim_GetControlMultiCell,
};
const NNSG2dUserExCellAttrBank *(*const gCellActorAnimGetCellAttributeFuncs[3])(CellActorAnim *anim) = {
    CellActorAnim_GetUserExCellAttributeBankCell,
    CellActorAnim_GetUserExCellAttributeBankVramTransfer,
    CellActorAnim_GetUserExCellAttributeBankMultiCell,
};
static void (*const sAnimSetFrameFuncs[3])(CellActorAnim *anim, u16 frame) = {
    CellActorAnim_SetFrameCell,
    CellActorAnim_SetFrameVramTransfer,
    CellActorAnim_SetFrameMultiCell,
};
static void (*const sAnimInitFuncs[3])(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId) = {
    CellActorAnim_InitCell,
    CellActorAnim_InitVramTransfer,
    CellActorAnim_InitMultiCell,
};
static u32 (*const sAnimGetSequenceCountFuncs[3])(CellActorAnim *anim) = {
    CellActorAnim_GetSequenceCountCell,
    CellActorAnim_GetSequenceCountVramTransfer,
    CellActorAnim_GetSequenceCountMultiCell,
};
static void (*const sAnimSetSequenceFuncs[3])(CellActorAnim *anim, u16 sequence) = {
    CellActorAnim_SetSequenceCell,
    CellActorAnim_SetSequenceVramTransfer,
    setSequenceToMultiCellAnim,
};
static const CellActorSurfaceFuncs sSurfaceFuncs[2] = {
    { CellActorOam_EntryMain, CellActorAffine_EntryMain, NULL },
    { CellActorOam_EntrySub, CellActorAffine_EntrySub, NULL },
};
static const NNSG2dCharacterData sCharDataTemplate = { 0xffff, 0xffff, GX_TEXFMT_PLTT16, 0, 0, 0, NULL };
static void (*const sAnimTickFuncs[3])(CellActorAnim *anim, fx32 frames) = {
    CellActorAnim_TickCell,
    CellActorAnim_TickVramTransfer,
    CellActorAnim_TickMultiCell,
};
const CellActorSystemSetup gCellActorSystemSetupSplitScreens = {
    0, 0, 0, 512, 4, 124, 4, 124, 0, 32, 32, 32, 32, 16, 16
};
static void (*sAnimSetSpeedFuncs[3])(CellActorAnim *anim, fx32 speed) = {
    CellActorAnim_SetSpeedCell,
    CellActorAnim_SetSpeedVramTransfer,
    CellActorAnim_SetSpeedMultiCell,
};
static void (*sAnimRestartFuncs[3])(CellActorAnim *anim) = {
    CellActorAnim_RestartCell,
    CellActorAnim_RestartVramTransfer,
    CellActorAnim_RestartMultiCell,
};
const CellActorSystemSetup gCellActorSystemSetupJoinedScreens = { 0, 0,  0,  192, 4,  124, 4, 124,
                                                                  0, 32, 32, 32,  32, 16,  16 };
static void (*renderers[4])(CellActorUnit *unit) = {
    mainRenderer,
    visibleAnimRenderer,
    sharedParamsRenderer,
    sharedParamsVisibleAnimRenderer,
};
// The surfaces of the system's renderer, at the positions CellActorSystem_Create is given
static CellActorSurfaceSetup sSurfaceSetups[2] = {
    { 0, 0, 256, 192, 0, 0 },
    { 0, 0, 256, 192, 1, 0 },
};

static inline void CellActor_SetVec(NNSG2dFVec2 *vec, s16 x, s16 y) {
    vec->x = x << FX32_SHIFT;
    vec->y = y << FX32_SHIFT;
}

static inline void CellActor_RunTransfers(CellActorTransfer *transfer) {
    if (transfer->active) {
        CellActorTransfer_RunTasks(transfer);
    }
}

// The most characters a VRAM transfer cell animation of the bank sends at once
static inline u32 CellActor_GetTransferSize(const NNSG2dCellDataBank *bank) {
    BOOL has = TRUE;
    const NNSG2dVramTransferData *data = bank->pVramTransferData;

    if (data == NULL) {
        has = FALSE;
    }
    return has ? data->szByteMax : 0;
}

static inline u32 CellActor_FindFreeChar(const CellActorResourceManager *man) {
    u32 i;

    for (i = 0; i < man->charCount; i++) {
        if (man->chars[i].free) {
            return i;
        }
    }
    return CELL_ACTOR_RESOURCE_NONE;
}

static inline u32 CellActor_FindFreePltt(const CellActorResourceManager *man) {
    u32 i;

    for (i = 0; i < man->plttCount; i++) {
        if (man->pltts[i].free) {
            return i;
        }
    }
    return CELL_ACTOR_RESOURCE_NONE;
}

static inline u32 CellActor_FindFreeCellAnim(const CellActorResourceManager *man) {
    u32 i;

    for (i = 0; i < man->cellAnimCount; i++) {
        if (man->cellAnims[i].free) {
            return i;
        }
    }
    return CELL_ACTOR_RESOURCE_NONE;
}

void CellActorSystem_Create(const CellActorSystemSetup *setup, const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    CellActorResourceManagerSetup resourceSetup;
    int i = 0;

    g_CellActorSystem = GFL_HeapAllocate(heapId, sizeof(CellActorSystem), FALSE, "clact.c", 671);
    MI_CpuFill8(g_CellActorSystem, 0, sizeof(CellActorSystem));
    resourceSetup.charCount = setup->charCount;
    resourceSetup.plttCount = setup->plttCount;
    resourceSetup.cellAnimCount = setup->cellAnimCount;
    resourceSetup.spareCount = setup->spareCount;
    resourceSetup.offsetMain = setup->charOffsetMain;
    resourceSetup.offsetSub = setup->charOffsetSub;
    CellActorVRAMManager_Init(&g_CellActorSystem->res, heapId, vramConfig, &resourceSetup);
    CellActorOamManager_InitAll(g_CellActorSystem->oamMans, setup->oamStartMain, setup->oamCountMain,
                                setup->oamStartSub, setup->oamCountSub);
    CellActorRenderer_InitForSystem(&g_CellActorSystem->renderer, setup, heapId);
    CellActorTransfer_Init(&g_CellActorSystem->transfer, setup->transferCount, heapId);
    for (; i < 2; i++) {
        g_CellActorSystem->palettes[i] = 0;
    }
    CellActorSystem_SetUpdating(TRUE);
    CellActorSystem_SetOamReady(TRUE);
}

void CellActorSystem_Delete(void) {
    CellActorSystem_SetUpdating(FALSE);
    CellActorOamManager_ShutdownAll(g_CellActorSystem->oamMans);
    CellActorRenderer_Free(&g_CellActorSystem->renderer);
    CellActorTransfer_Free(&g_CellActorSystem->transfer);
    CellActorResourceManager_Free(&g_CellActorSystem->res);
    GFL_HeapFree(g_CellActorSystem);
    g_CellActorSystem = NULL;
}

void CellActorSystem_Draw(void) {
    if (g_CellActorSystem != NULL) {
        CellActorSystem_SetUpdating(FALSE);
        CellActorSystem_ResetOamBuffersIfReady();
        CellActorSystem_DrawUnits();
        if (g_CellActorSystem->transfer.active) {
            NNS_G2dUpdateCellTransferStateManager();
        }
        CellActorSystem_SetUpdating(TRUE);
    }
}

void CellActorSystem_VBlank(void) {
    if (g_CellActorSystem != NULL && CellActorSystem_IsUpdating()) {
        CellActorOamManager_ApplyAll(g_CellActorSystem->oamMans);
        CellActor_RunTransfers(&g_CellActorSystem->transfer);
        CellActorSystem_SetOamReady(TRUE);
    }
}

void CellActorSystem_ResetOamBuffers(void) {
    if (g_CellActorSystem != NULL) {
        CellActorSystem_SetUpdating(FALSE);
        CellActorSystem_ResetOamBuffersIfReady();
        CellActorSystem_SetUpdating(TRUE);
    }
}

u32 CellActorSystem_LoadChars(ArcTool *arc, u32 fileId, BOOL compressed, u32 vramType, HeapID heapId) {
    u32 idx = CellActor_FindFreeChar(&g_CellActorSystem->res);

    if (idx != CELL_ACTOR_RESOURCE_NONE) {
        CellActorCharResource *res = &g_CellActorSystem->res.chars[idx];
        void *data = CellActor_ReadCharFile(arc, fileId, compressed, HEAPID_TAIL(heapId));

        CellActorResourceManager_SetupCharsFromFile(&g_CellActorSystem->res, idx, data, vramType, NULL);
        GFL_HeapFree(data);
        res->data = NULL;
        res->extData = FALSE;
        return idx;
    }
    return CELL_ACTOR_RESOURCE_NONE;
}

u32 CellActorSystem_AllocChars(u32 size, u32 vramType, HeapID heapId) {
    u32 idx = CellActor_FindFreeChar(&g_CellActorSystem->res);
    CellActorCharResource *res;
    NNSG2dCharacterData charData;

    if (idx == CELL_ACTOR_RESOURCE_NONE) {
        return CELL_ACTOR_RESOURCE_NONE;
    }
    res = &g_CellActorSystem->res.chars[idx];
    charData = sCharDataTemplate;
    charData.mappingType = GX_GetOBJVRamModeChar();
    charData.szByte = size;
    charData.pRawData = GFL_HeapAllocate(HEAPID_TAIL(heapId), size, TRUE, "clact.c", 992);
    CellActorResourceManager_SetupChars(&g_CellActorSystem->res, idx, &charData, NULL, vramType);
    res->free = FALSE;
    res->data = NULL;
    res->extData = FALSE;
    GFL_HeapFree(charData.pRawData);
    return idx;
}

void CellActorSystem_FreeChars(u32 chars) {
    if (!GFL_VRAMManagerAllocIsInvalid(&g_CellActorSystem->res.chars[chars].allocMain)) {
        GFL_VRAMManagerDeAlloc(g_CellActorSystem->res.vramManagerMain, &g_CellActorSystem->res.chars[chars].allocMain);
    }
    if (!GFL_VRAMManagerAllocIsInvalid(&g_CellActorSystem->res.chars[chars].allocSub)) {
        GFL_VRAMManagerDeAlloc(g_CellActorSystem->res.vramManagerSub, &g_CellActorSystem->res.chars[chars].allocSub);
    }
    if (g_CellActorSystem->res.chars[chars].data != NULL) {
        if (g_CellActorSystem->res.chars[chars].extData == FALSE) {
            GFL_HeapFree(g_CellActorSystem->res.chars[chars].data);
        } else {
            g_CellActorSystem->res.chars[chars].extData = FALSE;
        }
        g_CellActorSystem->res.chars[chars].data = NULL;
    }
    g_CellActorSystem->res.chars[chars].free = TRUE;
    g_CellActorSystem->res.chars[chars].size = 0;
}

void CellActorSystem_ReplaceCharData(u32 chars, NNSG2dCharacterData *character) {
    if (NNS_G2dIsImageReadyToUse(&g_CellActorSystem->res.chars[chars].proxy, NNS_G2D_VRAM_TYPE_2DMAIN)) {
        u32 addr = NNS_G2dGetImageLocation(&g_CellActorSystem->res.chars[chars].proxy, NNS_G2D_VRAM_TYPE_2DMAIN);

        DC_FlushRange(character->pRawData, character->szByte);
        GX_LoadOBJ(character->pRawData, addr, character->szByte);
    }
    if (NNS_G2dIsImageReadyToUse(&g_CellActorSystem->res.chars[chars].proxy, NNS_G2D_VRAM_TYPE_2DSUB)) {
        u32 addr = NNS_G2dGetImageLocation(&g_CellActorSystem->res.chars[chars].proxy, NNS_G2D_VRAM_TYPE_2DSUB);

        DC_FlushRange(character->pRawData, character->szByte);
        GXS_LoadOBJ(character->pRawData, addr, character->szByte);
    }
}

void CellActorSystem_WriteCharData(u32 chars, void *src, u32 size, u32 offset, u32 vramType) {
    if (vramType == CELL_ACTOR_VRAM_MAIN || vramType == CELL_ACTOR_VRAM_BOTH) {
        if (NNS_G2dIsImageReadyToUse(&g_CellActorSystem->res.chars[chars].proxy, NNS_G2D_VRAM_TYPE_2DMAIN)) {
            u32 addr = NNS_G2dGetImageLocation(&g_CellActorSystem->res.chars[chars].proxy, NNS_G2D_VRAM_TYPE_2DMAIN);

            DC_FlushRange(src, size);
            GX_LoadOBJ(src, addr + offset, size);
        }
    }
    if (vramType == CELL_ACTOR_VRAM_SUB || vramType == CELL_ACTOR_VRAM_BOTH) {
        if (NNS_G2dIsImageReadyToUse(&g_CellActorSystem->res.chars[chars].proxy, NNS_G2D_VRAM_TYPE_2DSUB)) {
            u32 addr = NNS_G2dGetImageLocation(&g_CellActorSystem->res.chars[chars].proxy, NNS_G2D_VRAM_TYPE_2DSUB);

            DC_FlushRange(src, size);
            GXS_LoadOBJ(src, addr + offset, size);
        }
    }
}

void CellActorSystem_GetCharProxy(u32 chars, NNSG2dImageProxy *proxy) {
    *proxy = g_CellActorSystem->res.chars[chars].proxy;
}

u32 CellActorSystem_GetCharVramAddr(u32 chars, BOOL sub) {
    NNSG2dImageProxy proxy;
    NNS_G2D_VRAM_TYPE type = NNS_G2D_VRAM_TYPE_2DMAIN;

    if (sub) {
        type = NNS_G2D_VRAM_TYPE_2DSUB;
    }
    CellActorSystem_GetCharProxy(chars, &proxy);
    return NNS_G2dGetImageLocation(&proxy, type);
}

u32 CellActorSystem_LoadPltt(ArcTool *arc, u32 fileId, u32 vramType, u16 offset, HeapID heapId) {
    return CellActorSystem_LoadPlttRange(arc, fileId, vramType, offset, 0, 0, heapId);
}

u32 CellActorSystem_LoadPlttRange(ArcTool *arc, u32 fileId, u32 vramType, u16 offset, u16 start, u16 count,
                                  HeapID heapId) {
    u32 idx = CellActor_FindFreePltt(&g_CellActorSystem->res);

    if (idx != CELL_ACTOR_RESOURCE_NONE) {
        void *data = GFL_ArcToolReadHeapNew(arc, fileId, HEAPID_TAIL(heapId));

        CellActorResourceManager_SetupPlttRange(&g_CellActorSystem->res, idx, data, vramType, offset, start, count);
        GFL_HeapFree(data);
        return idx;
    }
    return idx;
}

u32 CellActorSystem_LoadPlttEx(ArcTool *arc, u32 fileId, u32 vramType, u16 offset, HeapID heapId) {
    u32 idx = CellActor_FindFreePltt(&g_CellActorSystem->res);

    if (idx != CELL_ACTOR_RESOURCE_NONE) {
        void *data = GFL_ArcToolReadHeapNew(arc, fileId, HEAPID_TAIL(heapId));

        CellActorResourceManager_SetupPlttEx(&g_CellActorSystem->res, idx, data, vramType, offset);
        GFL_HeapFree(data);
        return idx;
    }
    return idx;
}

void CellActorSystem_FreePltt(u32 palette) {
    g_CellActorSystem->res.pltts[palette].free = TRUE;
    g_CellActorSystem->res.pltts[palette].size = 0;
}

void CellActorSystem_ReplacePlttData(u32 palette, NNSG2dPaletteData *data, u32 count) {
    u32 size = count * 32;

    if (count == 0) {
        size = data->szByte;
    }
    if (NNS_G2dIsImagePaletteReadyToUse(&g_CellActorSystem->res.pltts[palette].proxy, NNS_G2D_VRAM_TYPE_2DMAIN)) {
        u32 addr =
            NNS_G2dGetImagePaletteLocation(&g_CellActorSystem->res.pltts[palette].proxy, NNS_G2D_VRAM_TYPE_2DMAIN);

        DC_FlushRange(data->pRawData, size);
        GX_LoadOBJPltt(data->pRawData, addr, size);
    }
    if (NNS_G2dIsImagePaletteReadyToUse(&g_CellActorSystem->res.pltts[palette].proxy, NNS_G2D_VRAM_TYPE_2DSUB)) {
        u32 addr =
            NNS_G2dGetImagePaletteLocation(&g_CellActorSystem->res.pltts[palette].proxy, NNS_G2D_VRAM_TYPE_2DSUB);

        DC_FlushRange(data->pRawData, size);
        GXS_LoadOBJPltt(data->pRawData, addr, size);
    }
}

void CellActorSystem_GetPlttProxy(u32 palette, NNSG2dImagePaletteProxy *proxy) {
    *proxy = g_CellActorSystem->res.pltts[palette].proxy;
}

u32 CellActorSystem_GetPlttVramAddr(u32 palette, BOOL sub) {
    NNSG2dImagePaletteProxy proxy;
    NNS_G2D_VRAM_TYPE type = NNS_G2D_VRAM_TYPE_2DMAIN;

    if (sub) {
        type = NNS_G2D_VRAM_TYPE_2DSUB;
    }
    CellActorSystem_GetPlttProxy(palette, &proxy);
    return NNS_G2dGetImagePaletteLocation(&proxy, type);
}

u32 CellActorSystem_LoadCellAnims(ArcTool *arc, u32 cellFileId, u32 animFileId, HeapID heapId) {
    u32 idx = CellActor_FindFreeCellAnim(&g_CellActorSystem->res);
    CellActorCellAnimResource *cellAnims = g_CellActorSystem->res.cellAnims;
    CellActorCellAnimResource *res = &cellAnims[idx];

    // BUG: this does not check that a cell animation was free, and writes before the array when none is
#ifdef BUGFIX
    if (idx == CELL_ACTOR_RESOURCE_NONE) {
        return CELL_ACTOR_RESOURCE_NONE;
    }
#endif
    cellAnims[idx].cellFile = GFL_ArcToolReadHeapNew(arc, cellFileId, heapId);
    res->animFile = GFL_ArcToolReadHeapNew(arc, animFileId, heapId);
    CellActorResourceManager_SetupCellAnims(&g_CellActorSystem->res, idx, cellAnims[idx].cellFile, res->animFile);
    return idx;
}

void CellActorSystem_FreeCellAnims(u32 cellAnims) {
    CellActorCellAnimResource *res = &g_CellActorSystem->res.cellAnims[cellAnims];

    if (res->cellFile != NULL) {
        GFL_HeapFree(res->cellFile);
        res->cellFile = NULL;
    }
    if (res->animFile != NULL) {
        GFL_HeapFree(res->animFile);
        res->animFile = NULL;
    }
    res->free = TRUE;
}

CellActorRenderer *CellActorRenderer_Create(const CellActorSurfaceSetup *setups, u16 count, HeapID heapId) {
    CellActorRenderer *renderer = GFL_HeapAllocate(heapId, sizeof(CellActorRenderer), TRUE, "clact.c", 1611);

    CellActorRenderer_Init(renderer, setups, count, heapId);
    return renderer;
}

void CellActorRenderer_Delete(CellActorRenderer *renderer) {
    CellActorRenderer_Free(renderer);
    GFL_HeapFree(renderer);
}

void CellActorRenderer_SetSurfacePosition(CellActorRenderer *renderer, u32 surface, const CellActorPosition *pos) {
    CellActor_SetVec(&renderer->surfaces[surface].viewRect.posTopLeft, pos->x, pos->y);
}

void CellActorRenderer_GetSurfacePosition(CellActorRenderer *renderer, u32 surface, CellActorPosition *pos) {
    const NNSG2dFVec2 *vec = &renderer->surfaces[surface].viewRect.posTopLeft;

    pos->x = vec->x >> FX32_SHIFT;
    pos->y = vec->y >> FX32_SHIFT;
}

void CellActorRenderer_SetCulling(CellActorRenderer *renderer, BOOL cull) {
    CellActorRenderer_SetCullCallback(renderer, cull);
}

CellActorUnit *CellActorUnit_Create(u16 count, u8 priority, HeapID heapId) {
    CellActorUnit *unit;
    int i = 0;

    unit = GFL_HeapAllocate(heapId, sizeof(CellActorUnit), FALSE, "clact.c", 1795);
    MI_CpuFill8(unit, 0, sizeof(CellActorUnit));
    unit->actors = GFL_HeapAllocate(heapId, count * sizeof(CellActor), FALSE, "clact.c", 1799);
    unit->count = count;
    unit->priority = priority;
    for (; i < count; i++) {
        CellActor_Reset(&unit->actors[i]);
    }
    CellActorUnit_UseSystemRenderer(unit);
    CellActorUnit_SetActive(unit, TRUE);
    CellActorUnit_Link(unit);
    return unit;
}

void CellActorUnit_Delete(CellActorUnit *unit) {
    int i;

    CellActorUnit_Unlink(unit);
    for (i = 0; i < unit->count; i++) {
        if (unit->actors[i].next != NULL) {
            CellActor_Delete(&unit->actors[i]);
        }
    }
    GFL_HeapFree(unit->actors);
    GFL_HeapFree(unit);
}

void CellActorUnit_SetActive(CellActorUnit *unit, BOOL active) {
    unit->active = active;
}

BOOL CellActorUnit_IsActive(CellActorUnit *unit) {
    return unit->active;
}

void CellActorUnit_SetVisibleAnimOnly(CellActorUnit *unit, BOOL visibleAnimOnly) {
    unit->visibleAnimOnly = visibleAnimOnly;
}

void CellActorUnit_SetSharedParams(CellActorUnit *unit, BOOL sharedParams) {
    unit->sharedParams = sharedParams;
}

void CellActorUnit_SetRenderer(CellActorUnit *unit, CellActorRenderer *renderer) {
    unit->renderer = renderer;
    unit->rendererType = 1;
}

void CellActorUnit_UseSystemRenderer(CellActorUnit *unit) {
    unit->renderer = &g_CellActorSystem->renderer;
    unit->rendererType = 0;
}

CellActor *CellActor_Create(CellActorUnit *unit, u32 chars, u32 palette, u32 cellAnims, const CellActorSetup *setup,
                            u16 surface, HeapID heapId) {
    CellActorResourceSetup res;

    CellActorResourceSetup_Init(
        &res, chars, palette, &g_CellActorSystem->res.chars[chars], &g_CellActorSystem->res.pltts[palette],
        g_CellActorSystem->res.cellAnims[cellAnims].cells, g_CellActorSystem->res.cellAnims[cellAnims].anims);
    return CellActor_CreateFromResource(unit, setup, &res, surface, heapId);
}

CellActor *CellActor_CreateEx(CellActorUnit *unit, u32 chars, u32 palette, u32 cellAnims, const CellActorSetupEx *setup,
                              u16 surface, HeapID heapId) {
    CellActorResourceSetup res;

    CellActorResourceSetup_Init(
        &res, chars, palette, &g_CellActorSystem->res.chars[chars], &g_CellActorSystem->res.pltts[palette],
        g_CellActorSystem->res.cellAnims[cellAnims].cells, g_CellActorSystem->res.cellAnims[cellAnims].anims);
    return CellActor_CreateExFromResource(unit, setup, &res, surface, heapId);
}

void CellActor_Delete(CellActor *actor) {
    CellActorUnit_RemoveActor(actor->unit, actor);
    CellActorAnim_Free(&actor->anim);
    CellActor_Reset(actor);
}

void CellActor_SetVisible(CellActor *actor, BOOL visible) {
    actor->visible = visible;
}

BOOL CellActor_IsVisible(CellActor *actor) {
    return actor->visible;
}

void CellActor_SetSurfacePosition(CellActor *actor, const CellActorPosition *pos, u16 surface) {
    CellActorPosition offset;
    CellActorPosition actorPosition;

    CellActor_GetSurfaceOffset(actor, surface, &offset);
    actorPosition.x = pos->x + offset.x;
    actorPosition.y = pos->y + offset.y;
    CellActor_SetPosition(actor, &actorPosition);
}

void CellActor_GetSurfacePosition(CellActor *actor, CellActorPosition *pos, u16 surface) {
    CellActorPosition offset;

    CellActor_GetSurfaceOffset(actor, surface, &offset);
    CellActor_GetPosition(actor, pos);
    pos->x -= offset.x;
    pos->y -= offset.y;
}

void CellActor_SetSurfacePositionAxis(CellActor *actor, s16 value, u16 surface, u32 axis) {
    CellActorPosition offset;

    CellActor_GetSurfaceOffset(actor, surface, &offset);
    if (axis == 0) {
        value += offset.x;
    } else {
        value += offset.y;
    }
    CellActor_SetPositionAxis(actor, value, axis);
}

s16 CellActor_GetSurfacePositionAxis(CellActor *actor, u16 surface, u32 axis) {
    CellActorPosition offset;
    s16 value;

    CellActor_GetSurfaceOffset(actor, surface, &offset);
    value = CellActor_GetPositionAxis(actor, axis);
    if (axis == 0) {
        return value - offset.x;
    }
    return value - offset.y;
}

void CellActor_SetPosition(CellActor *actor, const CellActorPosition *pos) {
    actor->pos = *pos;
}

void CellActor_GetPosition(const CellActor *actor, CellActorPosition *pos) {
    *pos = actor->pos;
}

void CellActor_SetPositionAxis(CellActor *actor, s16 value, u32 axis) {
    if (axis == 0) {
        actor->pos.x = value;
    } else {
        actor->pos.y = value;
    }
}

s16 CellActor_GetPositionAxis(CellActor *actor, u32 axis) {
    if (axis == 0) {
        return actor->pos.x;
    }
    return actor->pos.y;
}

void CellActor_SetAffineMode(CellActor *actor, u32 affineMode) {
    actor->affineMode = affineMode;
}

void CellActor_SetAffineCenter(CellActor *actor, const CellActorPosition *center) {
    actor->affineCenter = *center;
}

void CellActor_SetAffineCenterAxis(CellActor *actor, s16 value, u32 axis) {
    if (axis == 0) {
        actor->affineCenter.x = value;
    } else {
        actor->affineCenter.y = value;
    }
}

void CellActor_SetScale(CellActor *actor, const CellActorScale *scale) {
    actor->scale = *scale;
}

void CellActor_GetScale(CellActor *actor, CellActorScale *scale) {
    *scale = actor->scale;
}

void CellActor_SetScaleAxis(CellActor *actor, fx32 value, u32 axis) {
    if (axis == 0) {
        actor->scale.x = value;
    } else {
        actor->scale.y = value;
    }
}

fx32 CellActor_GetScaleAxis(CellActor *actor, u32 axis) {
    if (axis == 0) {
        return actor->scale.x;
    }
    return actor->scale.y;
}

void CellActor_SetRotation(CellActor *actor, u16 rotation) {
    actor->rotation = rotation;
}

u16 CellActor_GetRotation(CellActor *actor) {
    return actor->rotation;
}

void CellActor_SetFlip(CellActor *actor, u32 axis, BOOL flip) {
    u32 bit = 1;

    if (axis) {
        bit = 2;
    }
    if (flip == FALSE) {
        actor->flip &= ~bit;
    } else {
        actor->flip |= bit;
    }
}

BOOL CellActor_GetFlip(CellActor *actor, u32 axis) {
    BOOL flip = FALSE;

    if (axis == 0) {
        if (actor->flip & 1) {
            flip = TRUE;
        }
    } else if (actor->flip & 2) {
        flip = TRUE;
    }
    return flip;
}

void CellActor_SetObjMode(CellActor *actor, u32 mode) {
    actor->objMode = mode;
    if (mode == GX_OAM_MODE_NORMAL) {
        if (actor->overwrite & NNS_G2D_RND_OVERWRITE_OBJMODE) {
            actor->overwrite ^= NNS_G2D_RND_OVERWRITE_OBJMODE;
        }
    } else {
        actor->overwrite |= NNS_G2D_RND_OVERWRITE_OBJMODE;
    }
}

u32 CellActor_GetObjMode(CellActor *actor) {
    return actor->objMode;
}

void CellActor_SetPalette(CellActor *actor, u32 palette, u32 paletteMode) {
    actor->palette = palette;
    actor->paletteMode = paletteMode;
}

u8 CellActor_GetPalette(CellActor *actor) {
    return actor->palette;
}

void CellActor_SetPlttProxy(CellActor *actor, const NNSG2dImagePaletteProxy *proxy) {
    NNS_G2dIsImagePaletteReadyToUse(proxy, NNS_G2D_VRAM_TYPE_2DMAIN);
    NNS_G2dIsImagePaletteReadyToUse(proxy, NNS_G2D_VRAM_TYPE_2DSUB);
    actor->pltProxy = *proxy;
}

void CellActor_GetPlttProxy(CellActor *actor, NNSG2dImagePaletteProxy *proxy) {
    *proxy = actor->pltProxy;
}

void CellActor_SetImageProxy(CellActor *actor, const NNSG2dImageProxy *proxy) {
    NNS_G2dIsImageReadyToUse(proxy, NNS_G2D_VRAM_TYPE_2DMAIN);
    NNS_G2dIsImageReadyToUse(proxy, NNS_G2D_VRAM_TYPE_2DSUB);
    actor->imgProxy = *proxy;
}

void CellActor_GetImageProxy(CellActor *actor, NNSG2dImageProxy *proxy) {
    *proxy = actor->imgProxy;
}

u16 CellActor_GetCharIdx(CellActor *actor) {
    return actor->charIdx;
}

u16 CellActor_GetPlttIdx(CellActor *actor) {
    return actor->plttIdx;
}

void CellActor_SetPriority(CellActor *actor, u8 priority) {
    actor->priority = priority;
    CellActorUnit_RemoveActor(actor->unit, actor);
    CellActorUnit_InsertActor(actor->unit, actor);
}

u8 CellActor_GetPriority(CellActor *actor) {
    return actor->priority;
}

void CellActor_SetBgPriority(CellActor *actor, u32 bgPriority) {
    actor->bgPriority = bgPriority;
}

u8 CellActor_GetBgPriority(CellActor *actor) {
    return actor->bgPriority;
}

void CellActor_SetSequence(CellActor *actor, u16 sequence) {
    actor->sequence = sequence;
    CellActorAnim_SetSequence(&actor->anim, sequence);
    CellActor_StartAnim(actor);
}

u16 CellActor_GetSequence(CellActor *actor) {
    return actor->sequence;
}

u16 CellActor_GetSequenceCount(CellActor *actor) {
    return CellActorAnim_GetSequenceCount(&actor->anim);
}

void CellActor_ChangeSequence(CellActor *actor, u16 sequence) {
    if (sequence != actor->sequence) {
        CellActor_SetSequence(actor, sequence);
        CellActor_StartAnim(actor);
    }
}

void CellActor_SetAnimTime(CellActor *actor, fx32 time) {
    CellActorAnim_SetTime(&actor->anim, time);
}

void CellActor_SetAnimSpeed(CellActor *actor, fx32 speed) {
    CellActorAnim_SetSpeed(&actor->anim, speed);
    CellActorAnim_Tick(&actor->anim, FX32_ONE);
}

fx32 CellActor_GetAnimTime(CellActor *actor) {
    return CellActorAnim_GetControl2(&actor->anim)->currentTime;
}

void CellActor_SetAnimFrame(CellActor *actor, u16 frame) {
    CellActorAnim_SetFrame(&actor->anim, frame);
}

u16 CellActor_GetAnimFrame(CellActor *actor) {
    return NNS_G2dGetAnimCtrlCurrentFrame(CellActorAnim_GetControl2(&actor->anim));
}

void CellActor_SetAutoAnim(CellActor *actor, BOOL autoAnim) {
    actor->autoAnim = autoAnim;
}

BOOL CellActor_IsAutoAnim(CellActor *actor) {
    return actor->autoAnim;
}

void CellActor_SetAutoAnimSpeed(CellActor *actor, fx32 speed) {
    actor->autoAnimSpeed = speed;
}

void CellActor_StartAnim(CellActor *actor) {
    CellActorAnim_GetControl(&actor->anim)->bActive = TRUE;
}

void CellActor_StopAnim(CellActor *actor) {
    CellActorAnim_GetControl(&actor->anim)->bActive = FALSE;
}

BOOL CellActor_IsAnimActive(CellActor *actor) {
    return CellActorAnim_GetControl2(&actor->anim)->bActive;
}

void CellActor_RestartAnim(CellActor *actor) {
    CellActorAnim_GetControl(&actor->anim)->bActive = TRUE;
    CellActorAnim_Restart(&actor->anim);
}

void CellActor_SetPlayMode(CellActor *actor, u32 playMode) {
    NNSG2dAnimController *animCtrl;

    actor->playMode = playMode;
    animCtrl = CellActorAnim_GetControl(&actor->anim);
    if (playMode == 0) {
        animCtrl->bReverse = FALSE;
        animCtrl->overriddenPlayMode = 0;
    } else {
        animCtrl->overriddenPlayMode = playMode;
    }
}

void CellActor_SetAnimCallback(CellActor *actor, const CellActorCallback *callback) {
    CellActorAnim_SetCallback(&actor->anim, callback);
}

void CellActor_ClearAnimCallback(CellActor *actor) {
    CellActorAnim_ClearCallback(&actor->anim);
}

void CellActor_SetDrawAnim(CellActor *actor, BOOL drawAnim) {
    if (drawAnim) {
        actor->cellOnly = 0;
    } else {
        actor->cellOnly = 1;
    }
}

// The user extended attributes of the actor's animations and cells, which nothing calls
static const NNSG2dUserExAnimSequenceAttr *CellActor_GetUserExAnimSequenceAttribute(CellActor *actor, u32 sequence) {
    return gCellActorAnimGetSequenceAttributeFuncs[actor->anim.type](&actor->anim, sequence);
}

static const NNSG2dUserExCellAttrBank *CellActor_GetUserExCellAttributeBank(CellActor *actor) {
    return gCellActorAnimGetCellAttributeFuncs[actor->anim.type](&actor->anim);
}

void CellActorRenderer_InitForSystem(CellActorRenderer *renderer, const CellActorSystemSetup *setup, HeapID heapId) {
    sSurfaceSetups[0].x = setup->mainX;
    sSurfaceSetups[0].y = setup->mainY;
    sSurfaceSetups[1].x = setup->subX;
    sSurfaceSetups[1].y = setup->subY;
    CellActorRenderer_Init(renderer, sSurfaceSetups, 2, heapId);
}

static void CellActorSystem_SetUpdating(BOOL updating) {
    if (g_CellActorSystem != NULL) {
        g_CellActorSystem->updating = updating;
    }
}

static BOOL CellActorSystem_IsUpdating(void) {
    if (g_CellActorSystem != NULL) {
        return g_CellActorSystem->updating;
    }
    return FALSE;
}

static void CellActorSystem_SetOamReady(BOOL ready) {
    if (g_CellActorSystem != NULL) {
        g_CellActorSystem->oamReady = ready;
    }
}

static BOOL CellActorSystem_IsOamReady(void) {
    if (g_CellActorSystem != NULL) {
        return g_CellActorSystem->oamReady;
    }
    return FALSE;
}

static void CellActorSystem_ResetOamBuffersIfReady(void) {
    if (g_CellActorSystem != NULL && CellActorSystem_IsOamReady()) {
        CellActorOamManager_ResetAll(g_CellActorSystem->oamMans);
        CellActorSystem_SetOamReady(FALSE);
    }
}

static void CellActorSystem_DrawUnits(void) {
    CellActorUnit *unit = g_CellActorSystem->units;

    if (unit != NULL) {
        do {
            if (unit->active && unit->actorList != NULL) {
                renderers[unit->visibleAnimOnly + unit->sharedParams * 2](unit);
            }
            unit = unit->next;
        } while (unit != g_CellActorSystem->units);
    }
}

static void CellActorUnit_Link(CellActorUnit *unit) {
    CellActorUnit *cur;

    if (g_CellActorSystem->units == NULL) {
        g_CellActorSystem->units = unit;
        g_CellActorSystem->units->next = unit;
        g_CellActorSystem->units->prev = unit;
        return;
    }
    cur = g_CellActorSystem->units;
    do {
        if (cur->priority > unit->priority) {
            break;
        }
        cur = cur->next;
    } while (cur != g_CellActorSystem->units);
    cur = cur->prev;
    unit->prev = cur;
    unit->next = cur->next;
    cur->next->prev = unit;
    cur->next = unit;
}

static void CellActorUnit_Unlink(CellActorUnit *unit) {
    if (g_CellActorSystem->units == unit) {
        if (unit->next == unit) {
            g_CellActorSystem->units = NULL;
        } else {
            g_CellActorSystem->units = unit->next;
        }
    }
    unit->next->prev = unit->prev;
    unit->prev->next = unit->next;
    unit->next = NULL;
    unit->prev = NULL;
}

static void CellActorOamManager_InitAll(CellActorOamManager *mans, u8 fromMain, u8 numberMain, u8 fromSub,
                                        u8 numberSub) {
    NNS_G2dInitOamManagerModule();
    CellActorOamManager_Init(&mans[0], fromMain, numberMain, NNS_G2D_OAMTYPE_MAIN);
    CellActorOamManager_Init(&mans[1], fromSub, numberSub, NNS_G2D_OAMTYPE_SUB);
}

static void CellActorOamManager_ShutdownAll(CellActorOamManager *mans) {
    CellActorOamManager_ResetAll(mans);
    CellActorOamManager_ApplyAll(mans);
    NNS_G2dInitOamManagerModule();
}

static void CellActorOamManager_ApplyAll(CellActorOamManager *mans) {
    int i;

    for (i = 0; i < 2; i++) {
        CellActorOamManager_Apply(&mans[i]);
    }
}

static void CellActorOamManager_ResetAll(CellActorOamManager *mans) {
    int i;

    for (i = 0; i < 2; i++) {
        CellActorOamManager_Reset(&mans[i]);
    }
}

static void CellActorOamManager_Init(CellActorOamManager *man, u8 from, u8 num, u32 type) {
    if (num == 0) {
        man->active = FALSE;
    } else {
        NNS_G2dGetNewOamManagerInstanceAsFastTransferMode(&man->man, from, num, type);
        man->active = TRUE;
    }
}

static void CellActorOamManager_Apply(CellActorOamManager *man) {
    if (man->active) {
        NNS_G2dApplyOamManagerToHW(&man->man);
    }
}

static void CellActorOamManager_Reset(CellActorOamManager *man) {
    if (man->active) {
        NNS_G2dResetOamManagerBuffer(&man->man);
    }
}

static void CellActorRenderer_Init(CellActorRenderer *renderer, const CellActorSurfaceSetup *setups, u16 count,
                                   HeapID heapId) {
    u32 i;

    NNS_G2dInitRenderer(&renderer->renderer);
    renderer->renderer.spriteZoffsetStep = 1;
    renderer->surfaces = GFL_HeapAllocate(heapId, count * sizeof(NNSG2dRenderSurface), FALSE, "clact.c", 4124);
    renderer->surfaceCount = count;
    for (i = 0; i < count; i++) {
        CellActorSurface_Init(&renderer->surfaces[i], &setups[i]);
        NNS_G2dAddRendererTargetSurface(&renderer->renderer, &renderer->surfaces[i]);
    }
    if (renderer->surfaceCount == 1) {
        renderer->opzHint = NNS_G2D_RDR_OPZHINT_LOCK_PARAMS;
    }
}

static void CellActorRenderer_Free(CellActorRenderer *renderer) {
    GFL_HeapFree(renderer->surfaces);
}

static void CellActorRenderer_SetCullCallback(CellActorRenderer *renderer, BOOL cull) {
    int i;
    void *callback;

    if (cull) {
        callback = CellActor_CullOam;
    } else {
        callback = NULL;
        renderer->renderer.rendererCore.bDrawEnable = TRUE;
    }
    for (i = 0; i < renderer->surfaceCount; i++) {
        renderer->surfaces[i].pBeforeDrawOamBackFunc = callback;
    }
}

static void CellActorSurface_Init(NNSG2dRenderSurface *surface, const CellActorSurfaceSetup *setup) {
    CellActorSurfaceFuncs funcs;

    NNS_G2dInitRenderSurface(surface);
    CellActor_SetVec(&surface->viewRect.posTopLeft, setup->x, setup->y);
    CellActor_SetVec(&surface->viewRect.sizeView, setup->w, setup->h);
    CellActorSurface_SetType(surface, setup->screen);
    funcs = sSurfaceFuncs[setup->screen];
    funcs.culling = sCullingFuncs[setup->culling];
    surface->pFuncOamRegister = funcs.oamRegister;
    surface->pFuncOamAffineRegister = funcs.affineRegister;
    surface->pFuncVisibilityCulling = funcs.culling;
}

static void CellActorSurface_SetType(NNSG2dRenderSurface *surface, u32 screen) {
    surface->type = sSurfaceTypes[screen];
}

static BOOL CellActorOamManager_EntryOam(CellActorOamManager *man, const GXOamAttr *oam, u16 affineIdx, u16 palette,
                                         u32 mode) {
    GXOamAttr attr;

    MI_CpuCopy8(oam, &attr, sizeof(GXOamAttr));
    if (mode == 0) {
        attr.cParam += palette;
    } else if (mode == 1) {
        attr.cParam = palette;
    }
    return NNS_G2dEntryOamManagerOamWithAffineIdx(&man->man, &attr, affineIdx);
}

static BOOL CellActorOam_EntryMain(const GXOamAttr *oam, u16 affineIdx, BOOL doubleAffine) {
    return CellActorOamManager_EntryOam(&g_CellActorSystem->oamMans[0], oam, affineIdx, g_CellActorSystem->palettes[0],
                                        g_CellActorSystem->paletteMode);
}

static BOOL CellActorOam_EntrySub(const GXOamAttr *oam, u16 affineIdx, BOOL doubleAffine) {
    return CellActorOamManager_EntryOam(&g_CellActorSystem->oamMans[1], oam, affineIdx, g_CellActorSystem->palettes[1],
                                        g_CellActorSystem->paletteMode);
}

static u16 CellActorAffine_EntryMain(const MtxFx22 *mtx) {
    return NNS_G2dEntryOamManagerAffine(&g_CellActorSystem->oamMans[0].man, mtx);
}

static u16 CellActorAffine_EntrySub(const MtxFx22 *mtx) {
    return NNS_G2dEntryOamManagerAffine(&g_CellActorSystem->oamMans[1].man, mtx);
}

// Whether a cell's bounding rect, or circle, is in view, its corners transformed by the matrix
static BOOL CellActor_IsCellInViewTransformed(const NNSG2dCellData *cell, const MtxFx32 *mtx,
                                              const NNSG2dViewRect *view) {
    fx32 tmp;
    const NNSG2dCellBoundingRectS16 *rect = &((const NNSG2dCellDataWithBR *)cell)->boundingRect;
    u32 r = NNSi_G2dGetCellBoundingSphereR(cell);
    fx32 posX = mtx->_20 - view->posTopLeft.x;
    fx32 posY = mtx->_21 - view->posTopLeft.y;
    fx32 maxY;
    fx32 minX;
    fx32 maxX;
    fx32 minY;
    fx32 top;
    fx32 bottom;
    fx32 left;
    fx32 right;

    if (((cell->cellAttr >> NNS_G2D_CELL_HAS_BR_SHIFT) & 1) == 1) {
        minY = rect->minY << FX32_SHIFT;
        maxY = rect->maxY << FX32_SHIFT;
        minX = rect->minX << FX32_SHIFT;
        maxX = rect->maxX << FX32_SHIFT;
    } else {
        minY = -r << FX32_SHIFT;
        maxY = r << FX32_SHIFT;
        minX = minY;
        maxX = maxY;
    }
    top = posY + (FX_MulFunc(minY, mtx->_01) + FX_MulFunc(minY, mtx->_11));
    bottom = posY + (FX_MulFunc(maxY, mtx->_01) + FX_MulFunc(maxY, mtx->_11));
    left = posX + (FX_MulFunc(minX, mtx->_00) + FX_MulFunc(minX, mtx->_10));
    right = posX + (FX_MulFunc(maxX, mtx->_00) + FX_MulFunc(maxX, mtx->_10));
    if (bottom < top) {
        tmp = bottom;
        bottom = top;
        top = tmp;
    }
    if (right < left) {
        tmp = right;
        right = left;
        left = tmp;
    }
    if (bottom > 0 && top < view->sizeView.y && right > 0 && left < view->sizeView.x) {
        return TRUE;
    }
    return FALSE;
}

// The same, untransformed
static BOOL CellActor_IsCellInView(const NNSG2dCellData *cell, const MtxFx32 *mtx, const NNSG2dViewRect *view) {
    const NNSG2dCellBoundingRectS16 *rect = &((const NNSG2dCellDataWithBR *)cell)->boundingRect;
    u32 r = NNSi_G2dGetCellBoundingSphereR(cell);
    fx32 posX = mtx->_20 - view->posTopLeft.x;
    fx32 posY = mtx->_21 - view->posTopLeft.y;
    fx32 minY;
    fx32 maxY;
    fx32 minX;
    fx32 maxX;

    if (((cell->cellAttr >> NNS_G2D_CELL_HAS_BR_SHIFT) & 1) == 1) {
        minY = rect->minY << FX32_SHIFT;
        maxY = rect->maxY << FX32_SHIFT;
        minX = rect->minX << FX32_SHIFT;
        maxX = rect->maxX << FX32_SHIFT;
    } else {
        minY = -r << FX32_SHIFT;
        maxY = r << FX32_SHIFT;
        minX = minY;
        maxX = maxY;
    }
    minY += posY;
    maxY += posY;
    minX += posX;
    maxX += posX;
    if (maxY > 0 && minY < view->sizeView.y && maxX > 0 && minX < view->sizeView.x) {
        return TRUE;
    }
    return FALSE;
}

// An OAM's x or y, sign extended from its 9 or 8 bits: one past the right or bottom of the screen wraps around to the
// left or top
static inline s16 CellActor_WrapOamX(s16 x) {
    if (x > 0xff) {
        x |= 0xff00;
    }
    return x;
}

static inline s16 CellActor_WrapOamY(s16 y) {
    if (y > 0x7f) {
        y |= 0xff00;
    }
    return y;
}

// Called by the renderers before each OAM: skips one that is out of view
static void CellActor_CullOam(CellActorDrawState *state, const NNSG2dViewRect *view, u32 cell, u32 oamIdx,
                              const MtxFx32 *mtx) {
    GXOamAttr *oam = &state->oam;
    GXOamShape shape = oam->attr01 & GX_OAM_ATTR01_SHAPE_MASK;
    fx32 left = CellActor_WrapOamX(oam->x) << FX32_SHIFT;
    fx32 right = (CellActor_WrapOamX(oam->x) + NNS_G2dGetOamSizeX(&shape)) << FX32_SHIFT;
    fx32 top = CellActor_WrapOamY(oam->y) << FX32_SHIFT;
    fx32 bottom = (CellActor_WrapOamY(oam->y) + NNS_G2dGetOamSizeY(&shape)) << FX32_SHIFT;

    if (CellActor_IsRectInView(mtx->_20 - view->posTopLeft.x, mtx->_21 - view->posTopLeft.y, left, right, top, bottom,
                               mtx, view)) {
        state->skip = TRUE;
    } else {
        state->skip = FALSE;
    }
}

static inline void CellActor_UpdateMinMax(fx32 value, fx32 *min, fx32 *max) {
    if (value < *min) {
        *min = value;
    } else if (value > *max) {
        *max = value;
    }
}

// Whether a rect is in view, its corners transformed by the matrix
static BOOL CellActor_IsRectInView(fx32 posX, fx32 posY, fx32 left, fx32 right, fx32 top, fx32 bottom,
                                   const MtxFx32 *mtx, const NNSG2dViewRect *view) {
    fx32 minX;
    fx32 maxX;
    fx32 minY;
    fx32 maxY;

    minX = FX_MulFunc(left, mtx->_00) + FX_MulFunc(top, mtx->_10);
    maxX = minX;
    CellActor_UpdateMinMax(FX_MulFunc(left, mtx->_00) + FX_MulFunc(bottom, mtx->_10), &minX, &maxX);
    CellActor_UpdateMinMax(FX_MulFunc(right, mtx->_00) + FX_MulFunc(top, mtx->_10), &minX, &maxX);
    CellActor_UpdateMinMax(FX_MulFunc(right, mtx->_00) + FX_MulFunc(bottom, mtx->_10), &minX, &maxX);
    minY = FX_MulFunc(left, mtx->_01) + FX_MulFunc(top, mtx->_11);
    maxY = minY;
    CellActor_UpdateMinMax(FX_MulFunc(left, mtx->_01) + FX_MulFunc(bottom, mtx->_11), &minY, &maxY);
    CellActor_UpdateMinMax(FX_MulFunc(right, mtx->_01) + FX_MulFunc(top, mtx->_11), &minY, &maxY);
    CellActor_UpdateMinMax(FX_MulFunc(right, mtx->_01) + FX_MulFunc(bottom, mtx->_11), &minY, &maxY);
    minX += posX;
    maxX += posX;
    minY += posY;
    maxY += posY;
    if (maxY > 0 && minY < view->sizeView.y && maxX > 0 && minX < view->sizeView.x) {
        return TRUE;
    }
    return FALSE;
}

static void CellActorTransfer_Init(CellActorTransfer *transfer, u8 count, HeapID heapId) {
    if (count == 0) {
        transfer->active = FALSE;
        return;
    }
    transfer->count = count;
    transfer->states = GFL_HeapAllocate(heapId, count * sizeof(NNSG2dCellTransferState), FALSE, "clact.c", 4976);
    NNS_G2dInitCellTransferStateManager(transfer->states, count, CellActorTransfer_Request);
    CellActorTransfer_AllocTasks(transfer, count, heapId);
    transfer->active = TRUE;
}

static void CellActorTransfer_Free(CellActorTransfer *transfer) {
    if (transfer->active) {
        GFL_HeapFree(transfer->states);
        transfer->states = NULL;
        CellActorTransfer_FreeTasks(transfer);
        transfer->active = FALSE;
    }
}

static void CellActorTransfer_AllocTasks(CellActorTransfer *transfer, u32 count, HeapID heapId) {
    u32 i = 0;

    transfer->tasks = GFL_HeapAllocate(heapId, count * sizeof(CellActorTransferTask), FALSE, "clact.c", 5044);
    for (; i < transfer->count; i++) {
        MI_CpuFill8(&transfer->tasks[i], 0, sizeof(CellActorTransferTask));
    }
}

static void CellActorTransfer_FreeTasks(CellActorTransfer *transfer) {
    GFL_HeapFree(transfer->tasks);
    transfer->tasks = NULL;
}

static void CellActorTransfer_RunTasks(CellActorTransfer *transfer) {
    u32 i;

    for (i = 0; i < transfer->count; i++) {
        if (transfer->tasks[i].src != NULL) {
            CellActorTransferTask_Run(&transfer->tasks[i]);
            MI_CpuFill8(&transfer->tasks[i], 0, sizeof(CellActorTransferTask));
        }
    }
}

static CellActorTransferTask *CellActorTransfer_FindFreeTask(CellActorTransfer *transfer) {
    u32 i;

    for (i = 0; i < transfer->count; i++) {
        if (transfer->tasks[i].src == NULL) {
            return &transfer->tasks[i];
        }
    }
    return NULL;
}

static BOOL CellActorTransfer_Request(NNS_GFD_DST_TYPE type, u32 dstAddr, void *src, u32 size) {
    CellActorTransferTask *task = CellActorTransfer_FindFreeTask(&g_CellActorSystem->transfer);
    u32 screen;

    if (type == NNS_GFD_DST_2D_OBJ_CHAR_MAIN) {
        screen = 0;
    } else if (type == NNS_GFD_DST_2D_OBJ_CHAR_SUB) {
        screen = 1;
    }
    if (size != 0) {
        CellActorTransferTask_Set(task, screen, dstAddr, src, size);
    }
    return TRUE;
}

static void CellActorTransferTask_Set(CellActorTransferTask *task, u32 screen, u32 dst, void *src, u32 size) {
    task->screen = screen;
    task->dst = dst;
    task->src = src;
    task->size = size;
}

static void CellActorTransferTask_Run(CellActorTransferTask *task) {
    DC_FlushRange(task->src, task->size);
    sTransferFuncs[task->screen](task->src, task->dst, task->size);
}

static CellActor *CellActorUnit_FindFreeActor(CellActorUnit *unit) {
    int i;

    for (i = 0; i < unit->count; i++) {
        if (unit->actors[i].next == NULL) {
            return &unit->actors[i];
        }
    }
    GFL_ASSERT(0);
    return NULL;
}

static void CellActorUnit_InsertActor(CellActorUnit *unit, CellActor *actor) {
    CellActor *pos;
    u8 priority;
    u8 headPriority;

    if (unit->actorList == NULL) {
        unit->actorList = actor;
        actor->next = actor;
        unit->actorList->prev = actor;
        return;
    }
    priority = CellActor_GetPriority(actor);
    headPriority = CellActor_GetPriority(unit->actorList);
    if (priority < headPriority) {
        pos = unit->actorList->prev;
        unit->actorList = actor;
    } else if ((u8)((headPriority + CellActor_GetPriority(unit->actorList->prev)) / 2) >= priority) {
        pos = CellActorUnit_FindInsertPositionFromHead(unit->actorList, priority);
    } else {
        pos = CellActorUnit_FindInsertPositionFromTail(unit->actorList->prev, priority);
    }
    actor->prev = pos;
    actor->next = pos->next;
    pos->next->prev = actor;
    pos->next = actor;
}

static void CellActorUnit_RemoveActor(CellActorUnit *unit, CellActor *actor) {
    if (unit->actorList == actor) {
        if (actor->next == actor) {
            unit->actorList = NULL;
        } else {
            unit->actorList = actor->next;
        }
    }
    actor->next->prev = actor->prev;
    actor->prev->next = actor->next;
    actor->next = NULL;
    actor->prev = NULL;
}

static CellActor *CellActorUnit_FindInsertPositionFromHead(CellActor *head, u8 priority) {
    CellActor *cur = head;

    do {
        if (CellActor_GetPriority(cur) > priority) {
            return cur->prev;
        }
        cur = cur->next;
    } while (cur != head);
    return head->prev;
}

static CellActor *CellActorUnit_FindInsertPositionFromTail(CellActor *tail, u8 priority) {
    CellActor *cur = tail;

    do {
        if (CellActor_GetPriority(cur) <= priority) {
            return cur;
        }
        cur = cur->prev;
    } while (cur != tail);
    return tail->next;
}

static void CellActor_Reset(CellActor *actor) {
    MI_CpuFill8(actor, 0, sizeof(CellActor));
    actor->autoAnimSpeed = FX32_ONE;
    NNS_G2dInitImageProxy(&actor->imgProxy);
    NNS_G2dInitImagePaletteProxy(&actor->pltProxy);
    actor->scale.x = FX32_ONE;
    actor->overwrite |= NNS_G2D_RND_OVERWRITE_PRIORITY;
    actor->scale.y = FX32_ONE;
    actor->paletteMode = 0;
    actor->affineMode = 0;
}

static void CellActor_ApplySetup(CellActor *actor, const CellActorSetup *setup, u16 surface) {
    CellActor_SetSurfacePositionAxis(actor, setup->x, surface, 0);
    CellActor_SetSurfacePositionAxis(actor, setup->y, surface, 1);
    actor->priority = setup->priority;
    CellActor_SetBgPriority(actor, setup->bgPriority);
    CellActor_SetSequence(actor, setup->sequence);
    CellActor_StartAnim(actor);
}

static void CellActor_ApplyResource(CellActor *actor, const CellActorResourceSetup *res) {
    CellActor_SetImageProxy(actor, &res->chars->proxy);
    CellActor_SetPlttProxy(actor, &res->pltt->proxy);
    actor->charIdx = res->charIdx;
    actor->plttIdx = res->plttIdx;
}

static void CellActor_GetSurfaceOffset(CellActor *actor, u32 surface, CellActorPosition *offset) {
    if (surface != CELL_ACTOR_SURFACE_NONE) {
        CellActorRenderer_GetSurfacePosition(actor->unit->renderer, surface, offset);
    } else {
        offset->x = 0;
        offset->y = 0;
    }
}

static void CellActorResourceSetup_Init(CellActorResourceSetup *res, u16 charIdx, u16 plttIdx,
                                        CellActorCharResource *chars, CellActorPlttResource *pltt,
                                        NNSG2dCellDataBank *cells, NNSG2dAnimBankData *anims) {
    res->charIdx = charIdx;
    res->plttIdx = plttIdx;
    res->pltt = pltt;
    res->chars = chars;
    res->cells = cells;
    res->anims = anims;
    res->mcBank = NULL;
    res->mcAnims = NULL;
    res->transferChar = NULL;
}

static CellActor *CellActor_CreateFromResource(CellActorUnit *unit, const CellActorSetup *setup,
                                               const CellActorResourceSetup *res, u16 surface, HeapID heapId) {
    CellActor *actor = CellActorUnit_FindFreeActor(unit);

    actor->unit = unit;
    CellActorAnim_Init(&actor->anim, res, heapId);
    CellActor_ApplySetup(actor, setup, surface);
    CellActor_ApplyResource(actor, res);
    CellActorUnit_InsertActor(unit, actor);
    CellActor_SetVisible(actor, TRUE);
    return actor;
}

static CellActor *CellActor_CreateExFromResource(CellActorUnit *unit, const CellActorSetupEx *setup,
                                                 const CellActorResourceSetup *res, u16 surface, HeapID heapId) {
    CellActor *actor = CellActor_CreateFromResource(unit, &setup->base, res, surface, heapId);

    CellActor_SetAffineCenterAxis(actor, setup->affineCenter.x, 0);
    // BUG: the y of the affine center is set to its x
#ifdef BUGFIX
    CellActor_SetAffineCenterAxis(actor, setup->affineCenter.y, 1);
#else
    CellActor_SetAffineCenterAxis(actor, setup->affineCenter.x, 1);
#endif
    CellActor_SetScaleAxis(actor, setup->scaleX, 0);
    CellActor_SetScaleAxis(actor, setup->scaleY, 1);
    CellActor_SetRotation(actor, setup->rotation);
    CellActor_SetAffineMode(actor, setup->affineMode);
    return actor;
}

static void CellActorAnim_Init(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId) {
    anim->type = CellActorAnim_GetType(res);
    sAnimInitFuncs[anim->type](anim, res, heapId);
}

static void CellActorAnim_Free(CellActorAnim *anim) {
    sAnimFreeFuncs[anim->type](anim);
    MI_CpuFill8(anim, 0, sizeof(CellActorAnim));
}

static u32 CellActorAnim_GetType(const CellActorResourceSetup *res) {
    if (res->transferChar != NULL) {
        return CELL_ACTOR_ANIM_VRAM_TRANSFER;
    }
    if (res->mcBank != NULL) {
        return CELL_ACTOR_ANIM_MULTICELL;
    }
    return CELL_ACTOR_ANIM_CELL;
}

static void CellActorAnim_InitCell(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId) {
    anim->cells = res->cells;
    anim->anims = res->anims;
    NNS_G2dInitCellAnimation(&anim->cellAnim, NNS_G2dGetAnimSequenceByIdx(anim->anims, 0), anim->cells);
}

static void CellActorAnim_InitVramTransfer(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId) {
    NNSG2dCharacterData *transferChar;
    const NNSG2dAnimSequence *seq;

    anim->cells = res->cells;
    anim->anims = res->anims;
    anim->transferHandle = NNS_G2dGetNewCellTransferStateHandle();
    transferChar = res->transferChar;
    seq = NNS_G2dGetAnimSequenceByIdx(anim->anims, 0);
    NNS_G2dInitCellAnimationVramTransfered(&anim->cellAnim, seq, anim->cells, anim->transferHandle,
                                           NNS_G2D_VRAM_ADDR_NONE,
                                           NNS_G2dGetImageLocation(&res->chars->proxy, NNS_G2D_VRAM_TYPE_2DMAIN),
                                           NNS_G2dGetImageLocation(&res->chars->proxy, NNS_G2D_VRAM_TYPE_2DSUB),
                                           transferChar->pRawData, NULL, transferChar->szByte);
}

static void CellActorAnim_InitMultiCell(CellActorAnim *anim, const CellActorResourceSetup *res, HeapID heapId) {
    anim->cells = res->cells;
    anim->anims = res->anims;
    anim->mcBank = res->mcBank;
    anim->mcAnims = res->mcAnims;
    anim->mcWork = GFL_HeapAllocate(heapId, NNS_G2dGetMCWorkAreaSize(anim->mcBank, NNS_G2D_MCTYPE_SHARE_CELLANIM),
                                    FALSE, "clact.c", 6175);
    NNS_G2dInitMCAnimationInstance(&anim->mcAnim, anim->mcWork, anim->anims, anim->cells, anim->mcBank,
                                   NNS_G2D_MCTYPE_SHARE_CELLANIM);
    NNS_G2dSetAnimSequenceToMCAnimation(&anim->mcAnim, NNS_G2dGetAnimSequenceByIdx(anim->mcAnims, 0));
}

static void CellActorAnim_FreeCell(CellActorAnim *anim) {
    MI_CpuFill8(anim, 0, sizeof(CellActorAnim));
}

static void CellActorAnim_FreeVramTransfer(CellActorAnim *anim) {
    NNS_G2dFreeCellTransferStateHandle(anim->transferHandle);
    MI_CpuFill8(anim, 0, sizeof(CellActorAnim));
}

static void CellActorAnim_FreeMultiCell(CellActorAnim *anim) {
    GFL_HeapFree(anim->mcWork);
    MI_CpuFill8(anim, 0, sizeof(CellActorAnim));
}

static void CellActorAnim_SetSequence(CellActorAnim *anim, u16 sequence) {
    sAnimSetSequenceFuncs[anim->type](anim, sequence);
}

static void CellActorAnim_SetSequenceCell(CellActorAnim *anim, u16 sequence) {
    NNS_G2dSetCellAnimationSequence(&anim->cellAnim, NNS_G2dGetAnimSequenceByIdx(anim->anims, sequence));
}

static void CellActorAnim_SetSequenceVramTransfer(CellActorAnim *anim, u16 sequence) {
    NNS_G2dSetCellAnimationSequence(&anim->cellAnim, NNS_G2dGetAnimSequenceByIdx(anim->anims, sequence));
}

static void setSequenceToMultiCellAnim(CellActorAnim *anim, u16 sequence) {
    NNS_G2dSetAnimSequenceToMCAnimation(&anim->mcAnim, NNS_G2dGetAnimSequenceByIdx(anim->mcAnims, sequence));
}

static void CellActorAnim_SetTime(CellActorAnim *anim, fx32 time) {
    CellActorAnim_GetControl(anim)->currentTime = time;
    CellActorAnim_Tick(anim, 0);
}

void CellActorAnim_Tick(CellActorAnim *anim, fx32 frames) {
    sAnimTickFuncs[anim->type](anim, frames);
}

static void CellActorAnim_TickCell(CellActorAnim *anim, fx32 frames) {
    NNS_G2dTickCellAnimation(&anim->cellAnim, frames);
}

static void CellActorAnim_TickVramTransfer(CellActorAnim *anim, fx32 frames) {
    NNS_G2dTickCellAnimation(&anim->cellAnim, frames);
}

static void CellActorAnim_TickMultiCell(CellActorAnim *anim, fx32 frames) {
    NNS_G2dTickMCAnimation(&anim->mcAnim, frames);
}

static NNSG2dAnimController *CellActorAnim_GetControl(CellActorAnim *anim) {
    return sAnimGetControlFuncs2[anim->type](anim);
}

static NNSG2dAnimController *CellActorAnim_GetControlCell(CellActorAnim *anim) {
    return &anim->cellAnim.animCtrl;
}

static NNSG2dAnimController *CellActorAnim_GetControlVramTransfer(CellActorAnim *anim) {
    return &anim->cellAnim.animCtrl;
}

static NNSG2dAnimController *CellActorAnim_GetControlMultiCell(CellActorAnim *anim) {
    return &anim->mcAnim.animCtrl;
}

static NNSG2dAnimController *CellActorAnim_GetControl2(CellActorAnim *anim) {
    return sAnimGetControlFuncs[anim->type](anim);
}

static NNSG2dAnimController *CellActorAnim_GetControl2Cell(CellActorAnim *anim) {
    return &anim->cellAnim.animCtrl;
}

static NNSG2dAnimController *CellActorAnim_GetControl2VramTransfer(CellActorAnim *anim) {
    return &anim->cellAnim.animCtrl;
}

static NNSG2dAnimController *CellActorAnim_GetControl2MultiCell(CellActorAnim *anim) {
    return &anim->mcAnim.animCtrl;
}

static void CellActorAnim_SetFrame(CellActorAnim *anim, u16 frame) {
    sAnimSetFrameFuncs[anim->type](anim, frame);
}

static void CellActorAnim_SetFrameCell(CellActorAnim *anim, u16 frame) {
    NNS_G2dSetCellAnimationCurrentFrame(&anim->cellAnim, frame);
}

static void CellActorAnim_SetFrameVramTransfer(CellActorAnim *anim, u16 frame) {
    NNS_G2dSetCellAnimationCurrentFrame(&anim->cellAnim, frame);
}

static void CellActorAnim_SetFrameMultiCell(CellActorAnim *anim, u16 frame) {
    NNS_G2dSetMCAnimationCurrentFrame(&anim->mcAnim, frame);
}

void CellActorAnim_SetSpeed(CellActorAnim *anim, fx32 speed) {
    sAnimSetSpeedFuncs[anim->type](anim, speed);
}

static void CellActorAnim_SetSpeedCell(CellActorAnim *anim, fx32 speed) {
    NNS_G2dSetCellAnimationSpeed(&anim->cellAnim, speed);
}

static void CellActorAnim_SetSpeedVramTransfer(CellActorAnim *anim, fx32 speed) {
    NNS_G2dSetCellAnimationSpeed(&anim->cellAnim, speed);
}

static void CellActorAnim_SetSpeedMultiCell(CellActorAnim *anim, fx32 speed) {
    NNS_G2dSetMCAnimationSpeed(&anim->mcAnim, speed);
}

static void CellActorAnim_Restart(CellActorAnim *anim) {
    sAnimRestartFuncs[anim->type](anim);
}

static void CellActorAnim_RestartCell(CellActorAnim *anim) {
    NNS_G2dRestartCellAnimation(&anim->cellAnim);
}

static void CellActorAnim_RestartVramTransfer(CellActorAnim *anim) {
    NNS_G2dRestartCellAnimation(&anim->cellAnim);
}

static void CellActorAnim_RestartMultiCell(CellActorAnim *anim) {
    CellActorAnim_RestartCell(anim);
    NNS_G2dResetMCCellAnimationAll(&anim->mcAnim.multiCellInstance);
}

static const NNSG2dUserExAnimSequenceAttr *CellActorAnim_GetUserExSequenceAttributeCell(CellActorAnim *anim,
                                                                                        u32 sequence) {
    const NNSG2dUserExAnimAttrBank *bank = NNS_G2dGetUserExAnimAttrBank(anim->anims);

    if (bank != NULL) {
        return NNS_G2dGetUserExAnimSequenceAttr(bank, sequence);
    }
    return NULL;
}

static const NNSG2dUserExAnimSequenceAttr *CellActorAnim_GetUserExSequenceAttributeVramTransfer(CellActorAnim *anim,
                                                                                                u32 sequence) {
    const NNSG2dUserExAnimAttrBank *bank = NNS_G2dGetUserExAnimAttrBank(anim->anims);

    if (bank != NULL) {
        return NNS_G2dGetUserExAnimSequenceAttr(bank, sequence);
    }
    return NULL;
}

static const NNSG2dUserExAnimSequenceAttr *CellActorAnim_GetUserExSequenceAttributeMultiCell(CellActorAnim *anim,
                                                                                             u32 sequence) {
    const NNSG2dUserExAnimAttrBank *bank = NNS_G2dGetUserExAnimAttrBank(anim->mcAnims);

    if (bank != NULL) {
        return NNS_G2dGetUserExAnimSequenceAttr(bank, sequence);
    }
    return NULL;
}

static const NNSG2dUserExCellAttrBank *CellActorAnim_GetUserExCellAttributeBankCell(CellActorAnim *anim) {
    return NNS_G2dGetUserExCellAttrBankFromCellBank(anim->cells);
}

static const NNSG2dUserExCellAttrBank *CellActorAnim_GetUserExCellAttributeBankVramTransfer(CellActorAnim *anim) {
    return NNS_G2dGetUserExCellAttrBankFromCellBank(anim->cells);
}

static const NNSG2dUserExCellAttrBank *CellActorAnim_GetUserExCellAttributeBankMultiCell(CellActorAnim *anim) {
    return NNS_G2dGetUserExCellAttrBankFromMCBank(anim->mcBank);
}

static u32 CellActorAnim_GetSequenceCount(CellActorAnim *anim) {
    return sAnimGetSequenceCountFuncs[anim->type](anim);
}

static u32 CellActorAnim_GetSequenceCountCell(CellActorAnim *anim) {
    return anim->anims->numSequences;
}

static u32 CellActorAnim_GetSequenceCountVramTransfer(CellActorAnim *anim) {
    return anim->anims->numSequences;
}

static u32 CellActorAnim_GetSequenceCountMultiCell(CellActorAnim *anim) {
    return anim->mcAnims->numSequences;
}

static void CellActorAnim_SetCallback(CellActorAnim *anim, const CellActorCallback *callback) {
    NNSG2dAnimController *animCtrl = CellActorAnim_GetControl(anim);

    switch (callback->type) {
    case CELL_ACTOR_CALLBACK_LAST_FRAME:
        NNS_G2dSetAnimCtrlCallBackFunctor(animCtrl, NNS_G2D_ANMCALLBACKTYPE_LAST_FRM, callback->param, callback->func);
        break;
    case CELL_ACTOR_CALLBACK_EVERY_FRAME:
        NNS_G2dSetAnimCtrlCallBackFunctor(animCtrl, NNS_G2D_ANMCALLBACKTYPE_EVER_FRM, callback->param, callback->func);
        break;
    case CELL_ACTOR_CALLBACK_FRAME:
        NNS_G2dSetAnimCtrlCallBackFunctorAtAnimFrame(animCtrl, callback->param, callback->func, callback->frame);
        break;
    }
}

static void CellActorAnim_ClearCallback(CellActorAnim *anim) {
    NNS_G2dSetAnimCtrlCallBackFunctor(CellActorAnim_GetControl(anim), NNS_G2D_ANMCALLBACKTYPE_NONE, 0, NULL);
}

static void CellActorVRAMManager_Init(CellActorResourceManager *man, HeapID heapId,
                                      const BGSystemVRAMConfig *vramConfig,
                                      const CellActorResourceManagerSetup *setup) {
    man->vramManagerMain = GFL_VRAMManagerCreate(heapId, VRAM_MANAGER_TYPE_OBJ, vramConfig->objMain,
                                                 setup->offsetMain << 5, vramConfig->objMappingMain);
    man->vramManagerSub = GFL_VRAMManagerCreate(heapId, VRAM_MANAGER_TYPE_OBJ, vramConfig->objSub,
                                                setup->offsetSub << 5, vramConfig->objMappingSub);
    man->chars = CellActorCharResource_AllocArray(heapId, setup->charCount);
    man->pltts = CellActorPlttResource_AllocArray(heapId, setup->plttCount);
    man->cellAnims = CellActorCellAnimResource_AllocArray(heapId, setup->cellAnimCount);
    man->charCount = setup->charCount;
    man->plttCount = setup->plttCount;
    man->cellAnimCount = setup->cellAnimCount;
    man->spareCount = setup->spareCount;
    man->offsetMain = setup->offsetMain;
    man->offsetSub = setup->offsetSub;
}

static void CellActorResourceManager_Free(CellActorResourceManager *man) {
    u32 i;

    for (i = 0; i < man->charCount; i++) {
        if (!man->chars[i].free) {
            CellActorSystem_FreeChars(i);
        }
    }
    for (i = 0; i < man->cellAnimCount; i++) {
        if (man->cellAnims[i].free == FALSE) {
            CellActorSystem_FreeCellAnims(i);
        }
    }
    for (i = 0; i < man->plttCount; i++) {
        if (!man->pltts[i].free) {
            CellActorSystem_FreePltt(i);
        }
    }
    CellActorCharResource_FreeArray(man->chars);
    CellActorPlttResource_FreeArray(man->pltts);
    CellActorCellAnimResource_FreeArray(man->cellAnims);
    GFL_VRAMManagerFree(man->vramManagerSub);
    GFL_VRAMManagerFree(man->vramManagerMain);
    man->vramManagerMain = NULL;
    man->vramManagerSub = NULL;
    man->chars = NULL;
    man->pltts = NULL;
    man->cellAnims = NULL;
}

static BOOL CellActor_VramTypeIncludes(u32 vramType, u32 which) {
    if (vramType == CELL_ACTOR_VRAM_BOTH || which == CELL_ACTOR_VRAM_BOTH) {
        return TRUE;
    }
    if (vramType == which) {
        return TRUE;
    }
    return FALSE;
}

static void *CellActor_ReadCharFile(ArcTool *arc, u32 fileId, BOOL compressed, HeapID heapId) {
    void *data;

    if (compressed) {
        void *file = GFL_ArcToolReadHeapNew(arc, fileId, HEAPID_TAIL(heapId));

        data = GFL_HeapAllocate(heapId, *(u32 *)file >> 8, FALSE, "clact.c", 7335);
        MI_UncompressLZ8(file, data);
        GFL_HeapFree(file);
    } else {
        data = GFL_ArcToolReadHeapNew(arc, fileId, HEAPID_TAIL(heapId));
    }
    return data;
}

static CellActorCharResource *CellActorCharResource_AllocArray(HeapID heapId, u32 count) {
    CellActorCharResource *chars =
        GFL_HeapAllocate(heapId, count * sizeof(CellActorCharResource), FALSE, "clact.c", 7360);
    u32 i = 0;

    for (; i < count; i++) {
        chars[i].free = TRUE;
        GFL_VRAMManagerAllocInit(&chars[i].allocMain);
        GFL_VRAMManagerAllocInit(&chars[i].allocSub);
    }
    return chars;
}

static void CellActorResourceManager_SetupChars(CellActorResourceManager *man, u32 idx, NNSG2dCharacterData *charData,
                                                NNSG2dCellDataBank *transferCells, u32 vramType) {
    CellActorCharResource *res = &man->chars[idx];
    u32 size;
    BOOL vramTransfer;

    if (transferCells == NULL) {
        size = charData->szByte;
        vramTransfer = FALSE;
    } else {
        size = CellActor_GetTransferSize(transferCells);
        vramTransfer = TRUE;
    }
    NNS_G2dInitImageProxy(&res->proxy);
    if (CellActor_VramTypeIncludes(vramType, CELL_ACTOR_VRAM_MAIN) &&
        GFL_VRAMManagerAlloc(man->vramManagerMain, size, &res->allocMain)) {
        u32 addr = GFL_VRAMManagerGetAllocAddress(man->vramManagerMain, &res->allocMain);

        CellActor_SetCharMapping(charData, NNS_G2D_VRAM_TYPE_2DMAIN);
        if (vramTransfer) {
            NNS_G2dLoadImageVramTransfer(charData, addr, NNS_G2D_VRAM_TYPE_2DMAIN, &res->proxy);
        } else if (charData->mappingType != GX_OBJVRAMMODE_CHAR_2D) {
            NNS_G2dLoadImage1DMapping(charData, addr, NNS_G2D_VRAM_TYPE_2DMAIN, &res->proxy);
        } else {
            NNS_G2dLoadImage2DMapping(charData, addr, NNS_G2D_VRAM_TYPE_2DMAIN, &res->proxy);
        }
    }
    if (CellActor_VramTypeIncludes(vramType, CELL_ACTOR_VRAM_SUB) &&
        GFL_VRAMManagerAlloc(man->vramManagerSub, size, &res->allocSub)) {
        u32 addr = GFL_VRAMManagerGetAllocAddress(man->vramManagerSub, &res->allocSub);

        CellActor_SetCharMapping(charData, NNS_G2D_VRAM_TYPE_2DSUB);
        if (vramTransfer) {
            NNS_G2dLoadImageVramTransfer(charData, addr, NNS_G2D_VRAM_TYPE_2DSUB, &res->proxy);
        } else if (charData->mappingType != GX_OBJVRAMMODE_CHAR_2D) {
            NNS_G2dLoadImage1DMapping(charData, addr, NNS_G2D_VRAM_TYPE_2DSUB, &res->proxy);
        } else {
            NNS_G2dLoadImage2DMapping(charData, addr, NNS_G2D_VRAM_TYPE_2DSUB, &res->proxy);
        }
    }
    if (!vramTransfer) {
        charData = NULL;
    }
    res->transferChar = charData;
    res->size = size;
}

static void CellActorCharResource_FreeArray(CellActorCharResource *chars) {
    GFL_HeapFree(chars);
}

// Makes the characters' mapping the engine's, which loading them follows
static void CellActor_SetCharMapping(NNSG2dCharacterData *charData, NNS_G2D_VRAM_TYPE type) {
    u32 mapping = type == NNS_G2D_VRAM_TYPE_2DMAIN ? GX_GetOBJVRamModeChar() : GXS_GetOBJVRamModeChar();

    if (charData->mappingType != mapping) {
        charData->mappingType = mapping;
    }
}

static CellActorPlttResource *CellActorPlttResource_AllocArray(HeapID heapId, u32 count) {
    CellActorPlttResource *pltts =
        GFL_HeapAllocate(heapId, count * sizeof(CellActorPlttResource), FALSE, "clact.c", 7514);
    u32 i = 0;

    for (; i < count; i++) {
        pltts[i].free = TRUE;
    }
    return pltts;
}

static void CellActorResourceManager_SetupPlttRange(CellActorResourceManager *man, u32 idx, void *file, u32 vramType,
                                                    u16 offset, u16 start, u16 count) {
    CellActorPlttResource *res = &man->pltts[idx];
    u32 limit = 0x200;
    BOOL extended;
    int maxPalettes;
    NNSG2dPaletteData *pltt;
    NNSG2dPaletteCompressInfo *cmpInfo;

    if (offset < limit) {
        extended = FALSE;
        maxPalettes = 16;
    } else {
        offset -= 0x200;
        extended = TRUE;
        maxPalettes = 256;
        limit = 0x2000;
    }
    NNS_G2dGetUnpackedPaletteCompressInfo(file, &cmpInfo);
    if (NNS_G2dGetUnpackedPaletteData(file, &pltt)) {
        u32 banks;

        NNS_G2dInitImagePaletteProxy(&res->proxy);
        if (start != 0 && start * 32 < pltt->szByte) {
            pltt->pRawData = (u8 *)pltt->pRawData + start * 32;
            pltt->szByte -= start * 32;
        }
        if (count != 0 && start + count <= maxPalettes && count * 32 < pltt->szByte) {
            pltt->szByte = count * 32;
        }
        if (offset != 0 && pltt->szByte + offset > limit) {
            pltt->szByte = limit - offset;
        }
        if (CellActor_VramTypeIncludes(vramType, CELL_ACTOR_VRAM_MAIN)) {
            banks = GX_GetBankForOBJExtPltt();
            if (extended) {
                GX_SetBankForLCDC(banks);
            }
            NNS_G2dLoadPalette(pltt, offset, NNS_G2D_VRAM_TYPE_2DMAIN, &res->proxy);
            if (extended) {
                GX_SetBankForOBJExtPltt(banks);
            }
        }
        if (CellActor_VramTypeIncludes(vramType, CELL_ACTOR_VRAM_SUB)) {
            banks = GX_GetBankForSubOBJExtPltt();
            if (extended) {
                GX_SetBankForLCDC(banks);
            }
            NNS_G2dLoadPalette(pltt, offset, NNS_G2D_VRAM_TYPE_2DSUB, &res->proxy);
            if (extended) {
                GX_SetBankForSubOBJExtPltt(banks);
            }
        }
        man->pltts[idx].free = FALSE;
        man->pltts[idx].size = pltt->szByte;
    }
}

static void CellActorResourceManager_SetupPlttEx(CellActorResourceManager *man, u32 idx, void *file, u32 vramType,
                                                 u16 offset) {
    CellActorPlttResource *res = &man->pltts[idx];
    BOOL extended;
    NNSG2dPaletteData *pltt;
    NNSG2dPaletteCompressInfo *cmpInfo;

    if (offset < 0x200) {
        extended = FALSE;
    } else {
        extended = TRUE;
        offset -= 0x200;
    }
    NNS_G2dGetUnpackedPaletteCompressInfo(file, &cmpInfo);
    if (NNS_G2dGetUnpackedPaletteData(file, &pltt)) {
        NNS_G2dInitImagePaletteProxy(&res->proxy);
        if (CellActor_VramTypeIncludes(vramType, CELL_ACTOR_VRAM_MAIN)) {
            u32 banks = GX_GetBankForOBJExtPltt();

            if (extended) {
                GX_SetBankForLCDC(banks);
            }
            NNS_G2dLoadPaletteEx(pltt, cmpInfo, offset, NNS_G2D_VRAM_TYPE_2DMAIN, &res->proxy);
            if (extended) {
                GX_SetBankForOBJExtPltt(banks);
            }
        }
        if (CellActor_VramTypeIncludes(vramType, CELL_ACTOR_VRAM_SUB)) {
            u32 banks = GX_GetBankForSubOBJExtPltt();

            if (extended) {
                GX_SetBankForLCDC(banks);
            }
            NNS_G2dLoadPaletteEx(pltt, cmpInfo, offset, NNS_G2D_VRAM_TYPE_2DSUB, &res->proxy);
            if (extended) {
                GX_SetBankForSubOBJExtPltt(banks);
            }
        }
        man->pltts[idx].free = FALSE;
    }
}

static void CellActorPlttResource_FreeArray(CellActorPlttResource *pltts) {
    GFL_HeapFree(pltts);
}

static CellActorCellAnimResource *CellActorCellAnimResource_AllocArray(HeapID heapId, u32 count) {
    CellActorCellAnimResource *cellAnims =
        GFL_HeapAllocate(heapId, count * sizeof(CellActorCellAnimResource), FALSE, "clact.c", 7752);
    u32 i = 0;

    for (; i < count; i++) {
        cellAnims[i].free = TRUE;
    }
    return cellAnims;
}

static BOOL CellActorResourceManager_SetupCellAnims(CellActorResourceManager *man, u32 idx, void *cellFile,
                                                    void *animFile) {
    CellActorCellAnimResource *res = &man->cellAnims[idx];

    if (NNS_G2dGetUnpackedCellBank(cellFile, &res->cells) && NNS_G2dGetUnpackedAnimBank(animFile, &res->anims)) {
        res->free = FALSE;
        return TRUE;
    }
    return FALSE;
}

static void CellActorCellAnimResource_FreeArray(CellActorCellAnimResource *cellAnims) {
    GFL_HeapFree(cellAnims);
}

static void CellActorResourceManager_SetupCharsFromFile(CellActorResourceManager *man, u32 idx, void *file,
                                                        u32 vramType, NNSG2dCellDataBank *transferCells) {
    NNSG2dCharacterData *charData;

    if (NNS_G2dGetUnpackedCharacterData(file, &charData)) {
        CellActorResourceManager_SetupChars(man, idx, charData, transferCells, vramType);
        man->chars[idx].free = FALSE;
    }
}
