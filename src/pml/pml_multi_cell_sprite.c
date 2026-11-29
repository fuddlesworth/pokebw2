// The ROM names this file mcss.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "math.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/mi.h"
#include "nnsys/g2d.h"
#include "nnsys/g3d.h"
#include "pml/pml_multi_cell_sprite.h"
#include "system/ui/ui_palette_anim.h"

// MULTI_CELL_SPRITE, the multi-cell sprite system: each sprite is a multi-cell animation whose cells are drawn as
// textured quads of one image in texture VRAM, described by the sprite's bin file, with a shadow drawn from the same
// quads. The file's name is the ROM's string, from GFL_HeapAllocate's calls. The MULTI_CELL_SPRITE* names are swan's.
// The functions that fill in a sprite's files, after MultiCellSprite_MulVecMtx44, are a file of their own, mcss_tool.c:
// the `.data` has this file's name before their table, where a file's literals come after its tables

// The bin file: each cell's quads, then some bytes that the battle reads
typedef struct {
    fx32 x;
    fx32 y;
    fx32 width;
    fx32 height;
    fx32 s;
    fx32 t;
} MultiCellSpriteQuad;

typedef struct {
    MultiCellSpriteQuad quad;
    // Drawn when its width is not 0, before the first quad or after it
    MultiCellSpriteQuad quad2;
} MultiCellSpriteCell;

typedef struct {
    u32 count;
    // The size of the sprite's image, and its offset from the origin
    u16 width;
    u16 height;
    s16 offsetX;
    s16 offsetY;
    MultiCellSpriteCell cells[];
} MultiCellSpriteBin;

typedef struct {
    // How many cells keep animating while the idle animation stops the others, listed in idleNodes (0xff: no idle)
    u8 idleNodeCount;
    u8 stopCellFlags;
    u8 idleNodes[];
} MultiCellSpriteBinTail;

struct MultiCellSpriteSystem {
    // The archive that MultiCellSpriteSystem_OpenArc opened, which the sprites of that archive are read from
    ArcTool *arc;
    u32 arcId;
    // Runs the sprites' loads when set, and the V-blank's tasks otherwise
    TCBManager *tcbManager;
    // The load of the shadows' palette
    TCB *shadowTcb;
    int count;
    MULTI_CELL_SPRITE **multiCellSprite;
    NNSG2dImagePaletteProxy shadowPltt;
    // Whether the sprites that ask for it are drawn with an orthographic projection of their own
    u32 ortho : 1;
    // Halves the depth of that projection
    u32 orthoNear : 1;
    u32 texBase;
    u32 plttBase;
    MultiCellSpriteLoadCallback loadCallback;
    u32 loadCallbackWork;
    u32 heapId;
    // The scale of the multi-cell's own offset
    fx32 offsetScale;
    // How far apart in depth the cells are drawn, 0 for the default
    fx32 cellDepth;
};

struct MULTI_CELL_SPRITE {
    // The tasks that load the sprite's graphics, its fading palette and its blended palette
    TCB *loadTcb;
    TCB *fadeTcb;
    TCB *blendTcb;
    void *cellFile;
    NNSG2dCellDataBank *cellBank;
    void *mcFile;
    NNSG2dMultiCellDataBank *mcBank;
    void *animFile;
    NNSG2dAnimBankData *animBank;
    void *mcAnimFile;
    NNSG2dAnimBankData *mcAnimBank;
    MultiCellSpriteBin *bin;
    MultiCellSpriteBinTail *binTail;
    NNSG2dMultiCellAnimation mcAnim;
    void *mcWork;
    NNSG2dImageProxy imageProxy;
    NNSG2dImagePaletteProxy plttProxy;
    // The sprite's colors, and the colors that MultiCellSprite_BlendPalette blended them into
    u16 *pltt;
    u16 *blendedPltt;
    int plttSize;
    VecFx32 pos;
    VecFx32 scale;
    // Only z is used, as the sprite's rotation
    VecFx32 rotation;
    VecFx32 shadowScale;
    VecFx32 shadowScaleOffset;
    // Added to the position, and multiplied into the scale
    VecFx32 positionOffset;
    VecFx32 scaleOffset;
    // The palette's fade: its level, the level it ends at, the frames until its next step and between steps
    s8 fadeLevel;
    s8 fadeEnd;
    s8 fadeWaitCount;
    s8 fadeWait;
    s32 fadeStep;
    u32 fadeColor;
    u32 alpha : 8;
    u32 flipV : 1;
    // MULTI_CELL_SPRITE_PAUSE_PAUSED and MULTI_CELL_SPRITE_PAUSE_FROZEN
    u32 pause : 2;
    u32 hidden : 1;
    u32 fading : 1;
    u32 loaded : 1;
    // 0x20 for half the sprite's alpha
    u32 shadowAlpha : 9;
    u32 noShadow : 1;
    u32 mosaic : 4;
    u32 blended : 1;
    u32 ortho : 1;
    // Draws the cells from the last, and the second quads after the first
    u32 reverse : 1;
    u32 unk140_31 : 1;
    // Set as the animation ends, to restart it at the next update
    u32 restart : 1;
    // Its slot in the system
    u32 index;
    u32 heapId;
    MultiCellSpriteLoadInfo info;
    fx32 animSpeed;
    u16 shadowRotX;
    u16 shadowRotZ;
    VecFx32 shadowOffset;
};

// The shadows' palette, and where it goes in texture palette VRAM
#define MULTI_CELL_SPRITE_SHADOW_PLTT 355
#define MULTI_CELL_SPRITE_SHADOW_PLTT_ADDR 0x1100

// Where the sprites' texture images and palettes start in texture VRAM, unless MultiCellSpriteSystem_SetTexBase and
// MultiCellSpriteSystem_SetPlttBase move them, and each sprite's share of them
#define MULTI_CELL_SPRITE_TEX_BASE 0x24000
#define MULTI_CELL_SPRITE_PLTT_BASE 0x1000
#define MULTI_CELL_SPRITE_TEX_SIZE 0x4000
#define MULTI_CELL_SPRITE_PLTT_SIZE 0x20

// The matrix stack's slots of a sprite's matrix and its shadow's
#define MULTI_CELL_SPRITE_MTX_SPRITE 29
#define MULTI_CELL_SPRITE_MTX_SHADOW 30

// The bits of a sprite's pause: MultiCellSprite_PauseAnimation's and MultiCellSprite_FreezeAnimation's
#define MULTI_CELL_SPRITE_PAUSE_PAUSED 1
#define MULTI_CELL_SPRITE_PAUSE_FROZEN 2

#define MULTI_CELL_SPRITE_ALPHA_MAX 31
#define MULTI_CELL_SPRITE_SHADOW_ALPHA_HALF 0x20
#define MULTI_CELL_SPRITE_MOSAIC_MAX 15

// The scanlines in which a V-blank task may load to VRAM
#define MULTI_CELL_SPRITE_LOAD_LINE_MIN 192
#define MULTI_CELL_SPRITE_LOAD_LINE_MAX 200

static void MultiCellSprite_DrawQuad(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite, fx32 x, fx32 y,
                                     fx32 width, fx32 height, fx32 s, fx32 t, const NNSG2dAnimDataSRT *cellSrt,
                                     const NNSG2dAnimDataSRT *mcSrt, NNSG2dImagePaletteProxy *shadowPltt, int node,
                                     BOOL ortho, fx32 *z, u8 flip);
static void LoadMultiCellSpriteGraphicsData(MultiCellSpriteSystem *system, int index,
                                            const MultiCellSpriteLoadInfo *info);
static void LoadMultiCellSpriteGraphicsDataArc(MultiCellSpriteSystem *system, int index,
                                               const MultiCellSpriteLoadInfo *info);
static void MultiCellSprite_LoadTask(TCB *tcb, void *data);
static void MultiCellSprite_PaletteTask(TCB *tcb, void *data);
static void MultiCellSprite_InitMCAnim(MULTI_CELL_SPRITE *multiCellSprite, u32 mcType);
static void MultiCellSprite_SetMaterial(void);
static void MultiCellSprite_UpdatePaletteFade(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite);
static void MultiCellSprite_FreeFiles(MULTI_CELL_SPRITE *multiCellSprite);
static void MultiCellSprite_RemoveLoadTask(TCB *tcb);
static void MultiCellSprite_RemovePaletteTask(TCB *tcb);
static void MultiCellSprite_MakeMosaic(MULTI_CELL_SPRITE *multiCellSprite, MultiCellSpriteLoad *load);
static void MultiCellSprite_MulVecMtx44(const VecFx32 *vec, const MtxFx44 *mtx, VecFx32 *dest, fx32 *w);

MultiCellSpriteSystem *MultiCellSpriteSystem_Create(u32 capacity, HeapID heapId) {
    MultiCellSpriteSystem *system = GFL_HeapAllocate(heapId, sizeof(MultiCellSpriteSystem), TRUE, "mcss.c", 122);
    MultiCellSpriteLoad *load;

    system->count = capacity;
    system->heapId = heapId;
    system->offsetScale = FX32_ONE;
    system->multiCellSprite = GFL_HeapAllocate(heapId, capacity * sizeof(MULTI_CELL_SPRITE *), TRUE, "mcss.c", 129);
    system->texBase = MULTI_CELL_SPRITE_TEX_BASE;
    system->plttBase = MULTI_CELL_SPRITE_PLTT_BASE;
    NNS_G2dInitImagePaletteProxy(&system->shadowPltt);

    load = GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(MultiCellSpriteLoad), TRUE, "mcss.c", 144);
    load->system = system;
    load->plttProxy = &system->shadowPltt;
    load->plttAddr = MULTI_CELL_SPRITE_SHADOW_PLTT_ADDR;
    load->plttFile = GFL_G2DIOReadNCLR(ARCID_BTLV, MULTI_CELL_SPRITE_SHADOW_PLTT, &load->pltt, HEAPID_TAIL(heapId));
    system->shadowTcb = GFL_VBlankTCBAdd(MultiCellSprite_LoadTask, load, 0);
    return system;
}

void MultiCellSpriteSystem_Free(MultiCellSpriteSystem *system) {
    int i;

    MultiCellSpriteSystem_CloseArc(system);
    if (system->shadowTcb != NULL) {
        MultiCellSpriteLoad *load = GFL_TCBGetData(system->shadowTcb);

        GFL_HeapFree(load->pltt->pRawData);
        GFL_HeapFree(load->pltt);
        GFL_HeapFree(load);
        GFL_TCBRemove(system->shadowTcb);
        system->shadowTcb = NULL;
    }
    for (i = 0; i < system->count; i++) {
        if (system->multiCellSprite[i] != NULL) {
            MultiCellSpriteSystem_Remove(system, system->multiCellSprite[i]);
        }
    }
    GFL_HeapFree(system->multiCellSprite);
    GFL_HeapFree(system);
}

void MultiCellSpriteSystem_Update(MultiCellSpriteSystem *system) {
    int i;

    for (i = 0; i < system->count; i++) {
        if (system->multiCellSprite[i] != NULL) {
            if (system->multiCellSprite[i]->pause == 0) {
                NNS_G2dTickMCAnimation(&system->multiCellSprite[i]->mcAnim, system->multiCellSprite[i]->animSpeed);
            }
            if (system->multiCellSprite[i]->fading) {
                MultiCellSprite_UpdatePaletteFade(system, system->multiCellSprite[i]);
            }
            if (system->multiCellSprite[i]->restart == TRUE) {
                MultiCellSprite_RestartAnimation(system->multiCellSprite[i]);
                NNS_G2dTickMCAnimation(&system->multiCellSprite[i]->mcAnim, 0);
                system->multiCellSprite[i]->restart = FALSE;
            }
        }
    }
}

void MultiCellSpriteSystem_OpenArc(MultiCellSpriteSystem *system, u32 arcId) {
    if (system->arc == NULL) {
        system->arcId = arcId;
        system->arc = GFL_ArcSystemCreateFileHandle(arcId, system->heapId);
    }
}

void MultiCellSpriteSystem_CloseArc(MultiCellSpriteSystem *system) {
    if (system->arc != NULL) {
        GFL_ArcToolFree(system->arc);
        system->arcId = 0;
        system->arc = NULL;
    }
}

void MultiCellSpriteSystem_SetTCBManager(MultiCellSpriteSystem *system, TCBManager *tcbManager) {
    system->tcbManager = tcbManager;
}

void MultiCellSpriteSystem_SetLoadCallback(MultiCellSpriteSystem *system, MultiCellSpriteLoadCallback callback,
                                           u32 work) {
    system->loadCallback = callback;
    system->loadCallbackWork = work;
}

void MultiCellSprite_Reload(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite,
                            const MultiCellSpriteLoadInfo *info) {
    MultiCellSprite_FreeFiles(multiCellSprite);
    multiCellSprite->info = *info;
    LoadMultiCellSpriteGraphicsData(system, multiCellSprite->index, info);
}

// The current frame of an animation, as the SRT it may hold
static inline void MultiCellSprite_GetAnimSrt(const NNSG2dAnimController *animCtrl, NNSG2dAnimDataSRT *srt) {
    switch ((u16)animCtrl->pAnimSequence->animType) {
    case NNS_G2D_ANIMELEMENT_INDEX:
        srt->index = *(u16 *)animCtrl->pCurrent->pContent;
        srt->rotZ = 0;
        srt->sx = FX32_ONE;
        srt->sy = FX32_ONE;
        srt->px = 0;
        srt->py = 0;
        break;
    case NNS_G2D_ANIMELEMENT_INDEX_SRT:
        *srt = *(NNSG2dAnimDataSRT *)animCtrl->pCurrent->pContent;
        break;
    case NNS_G2D_ANIMELEMENT_INDEX_T: {
        NNSG2dAnimDataT *data = animCtrl->pCurrent->pContent;

        srt->index = data->index;
        srt->rotZ = 0;
        srt->sx = FX32_ONE;
        srt->sy = FX32_ONE;
        srt->px = data->px;
        srt->py = data->py;
        break;
    }
    }
}

void MultiCellSpriteSystem_Draw(MultiCellSpriteSystem *system) {
    MULTI_CELL_SPRITE *multiCellSprite;
    NNSG2dImageProxy *imageProxy;
    int i;
    int j;
    NNSG2dMCCellAnimation **cellAnims;
    NNSG2dAnimDataSRT mcSrt;
    NNSG2dAnimDataSRT cellSrt;
    VecFx32 pos;
    MtxFx44 billboard;
    MtxFx43 invCamera;
    MtxFx33 rotation;
    fx32 x;
    fx32 y;
    u16 rot;
    u8 flip;
    BOOL ortho;

    NNS_G3dGeFlushBuffer();
    G3_PushMtx();
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    G3_StoreMtx(0);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    MTX_Inverse43(&NNS_G3dGlb.cameraMtx, &invCamera);
    MI_Copy36B(&invCamera, &rotation);
    MTX_Copy33To44_(&rotation, &billboard);

    for (i = 0; i < system->count; i++) {
        NNSG2dMultiCellAnimation *mcAnim;
        fx32 z;

        if (system->multiCellSprite[i] == NULL || system->multiCellSprite[i]->hidden ||
            system->multiCellSprite[i]->loaded != TRUE) {
            continue;
        }
        z = 0;
        ortho = system->ortho ? system->multiCellSprite[i]->ortho : FALSE;
        multiCellSprite = system->multiCellSprite[i];
        imageProxy = &multiCellSprite->imageProxy;
        if (ortho == FALSE) {
            G3i_LookAt_(&NNS_G3dGlb.camPos, &NNS_G3dGlb.camUp, &NNS_G3dGlb.camTarget, TRUE, NULL);
        } else {
            VecFx32 camPos = { 0, 0, 0 };
            VecFx32 camUp = { 0, FX32_ONE, 0 };
            VecFx32 camTarget = { 0, 0, -FX32_ONE };

            G3i_LookAt_(&camPos, &camUp, &camTarget, TRUE, NULL);
        }
        mcAnim = &multiCellSprite->mcAnim;
        cellAnims = (NNSG2dMCCellAnimation **)&multiCellSprite->mcAnim.multiCellInstance.pCellAnimInstasnces;
        MultiCellSprite_GetAnimSrt(&mcAnim->animCtrl, &mcSrt);
        pos.x = multiCellSprite->pos.x + multiCellSprite->positionOffset.x;
        pos.y = multiCellSprite->pos.y + multiCellSprite->positionOffset.y;
        pos.z = multiCellSprite->pos.z + multiCellSprite->positionOffset.z;
        if (ortho == FALSE) {
            x = FX_Mul(mcSrt.px << 8, system->offsetScale);
            y = FX_Mul(-mcSrt.py << 8, system->offsetScale);
        } else {
            fx32 scaleX = FX_Mul(multiCellSprite->scale.x, multiCellSprite->scaleOffset.x);
            fx32 scaleY = FX_Mul(multiCellSprite->scale.y, multiCellSprite->scaleOffset.y);
            fx32 offsetX;
            fx32 offsetY;
            MtxFx44 viewProj;
            fx32 w;

            MTX_Copy43To44_(&NNS_G3dGlb.cameraMtx, &viewProj);
            MTX_Concat44(&viewProj, &NNS_G3dGlb.projMtx, &viewProj);
            MultiCellSprite_MulVecMtx44(&pos, &viewProj, &pos, &w);
            pos.x = FX_Mul(FX_Div(pos.x, w), 128 * FX32_ONE);
            pos.y = FX_Mul(FX_Div(pos.y, w), 96 * FX32_ONE);
            pos.z = -pos.z;
            offsetX = FX32_CONST(mcSrt.px);
            offsetY = FX32_CONST(-mcSrt.py);
            x = FX_Mul(offsetX, scaleX / 16);
            y = FX_Mul(offsetY, scaleY / 16);
        }
        G3_Translate(pos.x, pos.y, pos.z);
        if (ortho == FALSE) {
            G3_MultMtx44(&billboard);
        }
        rot = mcSrt.rotZ + (multiCellSprite->rotation.z >> FX32_SHIFT);
        G3_Translate(x, y, 0);
        flip = 0;
        G3_RotZ(-FX_SinIdx(rot), FX_CosIdx(rot));
        G3_Scale(FX_Mul(FX_Mul(mcSrt.sx, multiCellSprite->scale.x), multiCellSprite->scaleOffset.x),
                 FX_Mul(FX_Mul(mcSrt.sy, multiCellSprite->scale.y), multiCellSprite->scaleOffset.y), FX32_ONE);
        if (multiCellSprite->scale.x < 0) {
            flip++;
        }
        G3_StoreMtx(MULTI_CELL_SPRITE_MTX_SPRITE);

        // The shadow's matrix
        G3i_LookAt_(&NNS_G3dGlb.camPos, &NNS_G3dGlb.camUp, &NNS_G3dGlb.camTarget, TRUE, NULL);
        G3_Translate(multiCellSprite->pos.x + multiCellSprite->positionOffset.x + multiCellSprite->shadowOffset.x,
                     multiCellSprite->pos.y + multiCellSprite->shadowOffset.y,
                     multiCellSprite->pos.z + multiCellSprite->positionOffset.z + multiCellSprite->shadowOffset.z);
        G3_RotX(FX_SinIdx(multiCellSprite->shadowRotX), FX_CosIdx(multiCellSprite->shadowRotX));
        G3_Translate(FX_Mul(FX_Mul(mcSrt.px << 8, system->offsetScale), multiCellSprite->shadowScale.x),
                     FX_Mul(FX_Mul(-mcSrt.py << 8, system->offsetScale), multiCellSprite->shadowScale.y), 0);
        G3_RotZ(-FX_SinIdx(multiCellSprite->shadowRotZ), FX_CosIdx(multiCellSprite->shadowRotZ));
        G3_RotZ(-FX_SinIdx(rot), FX_CosIdx(rot));
        G3_Scale(FX_Mul(FX_Mul(FX_Mul(mcSrt.sx, multiCellSprite->shadowScale.x), multiCellSprite->shadowScaleOffset.x),
                        multiCellSprite->scaleOffset.x),
                 FX_Mul(FX_Mul(FX_Mul(mcSrt.sy, multiCellSprite->shadowScale.y), multiCellSprite->shadowScaleOffset.y),
                        multiCellSprite->scaleOffset.y),
                 FX32_ONE);
        G3_StoreMtx(MULTI_CELL_SPRITE_MTX_SHADOW);

        MultiCellSprite_SetMaterial();
        G3_TexImageParam(imageProxy->attr.fmt, GX_TEXGEN_TEXCOORD, imageProxy->attr.sizeS, imageProxy->attr.sizeT,
                         GX_TEXREPEAT_ST, GX_TEXFLIP_ST, imageProxy->attr.plttUse,
                         imageProxy->vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_3DMAIN]);

        for (j = 0; j < multiCellSprite->mcAnim.pMultiCellDataBank->pMultiCellDataArray[mcSrt.index].numNodes; j++) {
            NNSG2dMCCellAnimation *cellAnim;
            const MultiCellSpriteCell *cell;
            int node;

            if (multiCellSprite->alpha != MULTI_CELL_SPRITE_ALPHA_MAX || multiCellSprite->reverse) {
                node = multiCellSprite->mcAnim.pMultiCellDataBank->pMultiCellDataArray[mcSrt.index].numNodes - 1 - j;
            } else {
                node = j;
            }
            cellAnim = &(*cellAnims)[(multiCellSprite->mcAnim.pMultiCellDataBank->pMultiCellDataArray[mcSrt.index]
                                          .pHierDataArray[node]
                                          .nodeAttr &
                                      0xff00) >>
                                     8];
            MultiCellSprite_GetAnimSrt(&cellAnim->cellAnim.animCtrl, &cellSrt);
            cell = &multiCellSprite->bin->cells[cellSrt.index];
            if (cell->quad2.width != 0 && multiCellSprite->reverse == FALSE) {
                if (multiCellSprite->flipV) {
                    MultiCellSprite_DrawQuad(system, multiCellSprite, cell->quad2.x, cell->quad2.y, cell->quad2.width,
                                             cell->quad2.height, cell->quad2.s, cell->quad2.t + cell->quad2.height,
                                             &cellSrt, &mcSrt, &system->shadowPltt, node, ortho, &z, flip);
                } else {
                    MultiCellSprite_DrawQuad(system, multiCellSprite, cell->quad2.x, cell->quad2.y, cell->quad2.width,
                                             cell->quad2.height, cell->quad2.s, cell->quad2.t, &cellSrt, &mcSrt,
                                             &system->shadowPltt, node, ortho, &z, flip);
                }
            }
            MultiCellSprite_DrawQuad(system, multiCellSprite, cell->quad.x, cell->quad.y, cell->quad.width,
                                     cell->quad.height, cell->quad.s, cell->quad.t, &cellSrt, &mcSrt,
                                     &system->shadowPltt, node, ortho, &z, flip);
            if (cell->quad2.width != 0 && multiCellSprite->reverse == TRUE) {
                if (multiCellSprite->flipV) {
                    MultiCellSprite_DrawQuad(system, multiCellSprite, cell->quad2.x, cell->quad2.y, cell->quad2.width,
                                             cell->quad2.height, cell->quad2.s, cell->quad2.t + cell->quad2.height,
                                             &cellSrt, &mcSrt, &system->shadowPltt, node, ortho, &z, flip);
                } else {
                    MultiCellSprite_DrawQuad(system, multiCellSprite, cell->quad2.x, cell->quad2.y, cell->quad2.width,
                                             cell->quad2.height, cell->quad2.s, cell->quad2.t, &cellSrt, &mcSrt,
                                             &system->shadowPltt, node, ortho, &z, flip);
                }
            }
        }
    }
    G3_PopMtx(1);
}

// Draws a quad of a cell and its shadow, and steps the depth for the next
static void MultiCellSprite_DrawQuad(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite, fx32 x, fx32 y,
                                     fx32 width, fx32 height, fx32 s, fx32 t, const NNSG2dAnimDataSRT *cellSrt,
                                     const NNSG2dAnimDataSRT *mcSrt, NNSG2dImagePaletteProxy *shadowPltt, int node,
                                     BOOL ortho, fx32 *z, u8 flip) {
    u8 shadowAlpha;
    fx32 nodeX;
    fx32 nodeY;
    u32 texCoord0;
    u32 texCoord1;
    u32 texCoord2;
    u32 texCoord3;
    int polygonId;

    shadowAlpha = multiCellSprite->shadowAlpha == MULTI_CELL_SPRITE_SHADOW_ALPHA_HALF ? multiCellSprite->alpha / 2
                                                                                      : multiCellSprite->shadowAlpha;
    if (multiCellSprite->alpha == MULTI_CELL_SPRITE_ALPHA_MAX || multiCellSprite->unk140_31) {
        polygonId = 0;
    } else {
        polygonId = node;
        if (polygonId > 63) {
            polygonId = 63;
        }
    }
    if (ortho) {
        G3i_OrthoW_(FX32_CONST(96), FX32_CONST(-96), FX32_CONST(-128), FX32_CONST(128), FX32_ONE,
                    FX32_ONE * (system->orthoNear ? 512 : 1024), FX32_ONE, TRUE, NULL);
        G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    }
    G3_RestoreMtx(MULTI_CELL_SPRITE_MTX_SPRITE);
    G3_TexPlttBase(multiCellSprite->plttProxy.vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_3DMAIN],
                   multiCellSprite->plttProxy.fmt);
    G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, polygonId, multiCellSprite->alpha, 0);
    nodeX = (cellSrt->px +
             multiCellSprite->mcAnim.pMultiCellDataBank->pMultiCellDataArray[mcSrt->index].pHierDataArray[node].pos.x)
            << 8;
    nodeY = -(cellSrt->py +
              multiCellSprite->mcAnim.pMultiCellDataBank->pMultiCellDataArray[mcSrt->index].pHierDataArray[node].pos.y)
            << 8;
    G3_Translate(nodeX, nodeY, *z);
    G3_RotZ(-FX_SinIdx(cellSrt->rotZ), FX_CosIdx(cellSrt->rotZ));
    if (flip == 0) {
        G3_Scale(cellSrt->sx, cellSrt->sy, FX32_ONE);
        G3_Translate(x, y, 0);
        G3_Scale(width, height, FX32_ONE);
    } else if (flip & 1) {
        G3_Scale(-cellSrt->sx, cellSrt->sy, FX32_ONE);
        G3_Translate(-x, y, 0);
        G3_Scale(width, height, FX32_ONE);
        G3_Translate(-0x100, 0, 0);
        s = FX32_CONST(512) - s - width;
    }
    // The packed texture coordinates are written again for the shadow's quad
    G3_Begin(GX_BEGIN_QUADS);
    texCoord0 = GX_ST(s, t);
    reg_G3_TEXCOORD = texCoord0;
    G3_Vtx(0, 0, 0);
    texCoord1 = GX_ST(s, t + height);
    reg_G3_TEXCOORD = texCoord1;
    G3_Vtx(0, -0x100, 0);
    texCoord2 = GX_ST(s + width, t + height);
    reg_G3_TEXCOORD = texCoord2;
    G3_Vtx(0x100, -0x100, 0);
    texCoord3 = GX_ST(s + width, t);
    reg_G3_TEXCOORD = texCoord3;
    G3_Vtx(0x100, 0, 0);
    G3_End();
    G3_MtxMode(GX_MTXMODE_PROJECTION);
    G3_RestoreMtx(0);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_RestoreMtx(MULTI_CELL_SPRITE_MTX_SHADOW);

    if (multiCellSprite->noShadow == FALSE && shadowAlpha != 0) {
        G3_TexPlttBase(shadowPltt->vramLocation.baseAddrOfVram[NNS_G2D_VRAM_TYPE_3DMAIN], shadowPltt->fmt);
        G3_PolygonAttr(GX_LIGHTMASK_NONE, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, 1, shadowAlpha, 0);
        G3_Translate(nodeX, nodeY, 0);
        G3_RotZ(-FX_SinIdx(cellSrt->rotZ), FX_CosIdx(cellSrt->rotZ));
        G3_Scale(cellSrt->sx, cellSrt->sy, FX32_ONE);
        G3_Translate(x, y, 0);
        G3_Scale(width, height, FX32_ONE);
        G3_Begin(GX_BEGIN_QUADS);
        reg_G3_TEXCOORD = texCoord0;
        G3_Vtx(0, 0, 0);
        reg_G3_TEXCOORD = texCoord1;
        G3_Vtx(0, -0x100, 0);
        reg_G3_TEXCOORD = texCoord2;
        G3_Vtx(0x100, -0x100, 0);
        reg_G3_TEXCOORD = texCoord3;
        G3_Vtx(0x100, 0, 0);
        G3_End();
    }

    if (ortho == FALSE) {
        if (system->cellDepth == 0) {
            *z -= ((multiCellSprite->alpha != MULTI_CELL_SPRITE_ALPHA_MAX) | multiCellSprite->reverse) ? -0x100 : 0x100;
        } else {
            *z -= ((multiCellSprite->alpha != MULTI_CELL_SPRITE_ALPHA_MAX) | multiCellSprite->reverse)
                      ? -system->cellDepth
                      : system->cellDepth;
        }
    } else if (system->orthoNear) {
        *z -= ((multiCellSprite->alpha != MULTI_CELL_SPRITE_ALPHA_MAX) | multiCellSprite->reverse) ? -0x100 : 0x100;
    } else {
        *z -= ((multiCellSprite->alpha != MULTI_CELL_SPRITE_ALPHA_MAX) | multiCellSprite->reverse) ? -0x400 : 0x400;
    }
}

MULTI_CELL_SPRITE *MultiCellSpriteSystem_Add(MultiCellSpriteSystem *system, fx32 x, fx32 y, fx32 z,
                                             const MultiCellSpriteLoadInfo *info) {
    int i;

    for (i = 0; i < system->count; i++) {
        if (system->multiCellSprite[i] == NULL) {
            system->multiCellSprite[i] =
                GFL_HeapAllocate(system->heapId, sizeof(MULTI_CELL_SPRITE), TRUE, "mcss.c", 908);
            system->multiCellSprite[i]->index = i;
            system->multiCellSprite[i]->heapId = system->heapId;
            system->multiCellSprite[i]->pos.x = x;
            system->multiCellSprite[i]->pos.y = y;
            system->multiCellSprite[i]->pos.z = z;
            system->multiCellSprite[i]->scale.x = FX32_ONE;
            system->multiCellSprite[i]->scale.y = FX32_ONE;
            system->multiCellSprite[i]->scale.z = FX32_ONE;
            system->multiCellSprite[i]->positionOffset.x = 0;
            system->multiCellSprite[i]->positionOffset.y = 0;
            system->multiCellSprite[i]->positionOffset.z = 0;
            system->multiCellSprite[i]->scaleOffset.x = FX32_ONE;
            system->multiCellSprite[i]->scaleOffset.y = FX32_ONE;
            system->multiCellSprite[i]->scaleOffset.z = FX32_ONE;
            system->multiCellSprite[i]->alpha = MULTI_CELL_SPRITE_ALPHA_MAX;
            system->multiCellSprite[i]->shadowAlpha = MULTI_CELL_SPRITE_SHADOW_ALPHA_HALF;
            system->multiCellSprite[i]->hidden = FALSE;
            system->multiCellSprite[i]->shadowRotX = 0xc400;
            system->multiCellSprite[i]->shadowRotZ = 0;
            system->multiCellSprite[i]->shadowOffset.x = 0;
            system->multiCellSprite[i]->shadowOffset.y = 0;
            system->multiCellSprite[i]->shadowOffset.z = -FX32_ONE;
            system->multiCellSprite[i]->shadowScaleOffset.x = FX32_ONE;
            system->multiCellSprite[i]->shadowScaleOffset.y = FX32_ONE;
            system->multiCellSprite[i]->shadowScaleOffset.z = FX32_ONE;
            system->multiCellSprite[i]->info = *info;
            system->multiCellSprite[i]->animSpeed = FX32_ONE;
            system->multiCellSprite[i]->ortho = TRUE;
            LoadMultiCellSpriteGraphicsData(system, i, info);
            break;
        }
    }
    return system->multiCellSprite[i];
}

void MultiCellSpriteSystem_Remove(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite) {
    MultiCellSprite_FreeFiles(multiCellSprite);
    if (multiCellSprite->loadTcb != NULL) {
        MultiCellSprite_RemoveLoadTask(multiCellSprite->loadTcb);
        multiCellSprite->loadTcb = NULL;
    }
    if (multiCellSprite->fadeTcb != NULL) {
        MultiCellSprite_RemovePaletteTask(multiCellSprite->fadeTcb);
        multiCellSprite->fadeTcb = NULL;
    }
    if (multiCellSprite->blendTcb != NULL) {
        MultiCellSprite_RemovePaletteTask(multiCellSprite->blendTcb);
        multiCellSprite->blendTcb = NULL;
    }
    system->multiCellSprite[multiCellSprite->index] = NULL;
    GFL_HeapFree(multiCellSprite);
}

void MultiCellSpriteSystem_EnableOrtho(MultiCellSpriteSystem *system) {
    system->ortho = TRUE;
}

void MultiCellSpriteSystem_DisableOrtho(MultiCellSpriteSystem *system) {
    system->ortho = FALSE;
}

void MultiCellSprite_EnableOrtho(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->ortho = TRUE;
}

void MultiCellSprite_DisableOrtho(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->ortho = FALSE;
}

void MultiCellSprite_GetPosition(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *position) {
    position->x = multiCellSprite->pos.x;
    position->y = multiCellSprite->pos.y;
    position->z = multiCellSprite->pos.z;
}

void MultiCellSprite_SetPosition(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *position) {
    multiCellSprite->pos.x = position->x;
    multiCellSprite->pos.y = position->y;
    multiCellSprite->pos.z = position->z;
}

void MultiCellSprite_GetPositionOffset(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *out) {
    out->x = multiCellSprite->positionOffset.x;
    out->y = multiCellSprite->positionOffset.y;
    out->z = multiCellSprite->positionOffset.z;
}

void MultiCellSprite_SetPositionOffset(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *offset) {
    multiCellSprite->positionOffset.x = offset->x;
    multiCellSprite->positionOffset.y = offset->y;
    multiCellSprite->positionOffset.z = offset->z;
}

void MultiCellSprite_GetScale(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *out) {
    out->x = multiCellSprite->scale.x;
    out->y = multiCellSprite->scale.y;
    out->z = multiCellSprite->scale.z;
}

void MultiCellSprite_SetScale(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *scale) {
    multiCellSprite->scale.x = scale->x;
    multiCellSprite->scale.y = scale->y;
    multiCellSprite->scale.z = scale->z;
}

void MultiCellSprite_GetScaleOffset(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *out) {
    out->x = multiCellSprite->scaleOffset.x;
    out->y = multiCellSprite->scaleOffset.y;
    out->z = multiCellSprite->scaleOffset.z;
}

void MultiCellSprite_SetScaleOffset(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *offset) {
    multiCellSprite->scaleOffset.x = offset->x;
    multiCellSprite->scaleOffset.y = offset->y;
    multiCellSprite->scaleOffset.z = offset->z;
}

void MultiCellSprite_GetRotation(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *out) {
    out->x = multiCellSprite->rotation.x;
    out->y = multiCellSprite->rotation.y;
    out->z = multiCellSprite->rotation.z;
}

void MultiCellSprite_SetRotation(MULTI_CELL_SPRITE *multiCellSprite, const VecFx32 *in) {
    multiCellSprite->rotation.x = in->x;
    multiCellSprite->rotation.y = in->y;
    multiCellSprite->rotation.z = in->z;
}

void MultiCellSprite_SetShadowScale(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *scale) {
    multiCellSprite->shadowScale.x = scale->x;
    multiCellSprite->shadowScale.y = scale->y;
    multiCellSprite->shadowScale.z = scale->z;
}

void MultiCellSprite_GetShadowScaleOffset(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *out) {
    out->x = multiCellSprite->shadowScaleOffset.x;
    out->y = multiCellSprite->shadowScaleOffset.y;
    out->z = multiCellSprite->shadowScaleOffset.z;
}

void MultiCellSprite_SetShadowScaleOffset(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *in) {
    multiCellSprite->shadowScaleOffset.x = in->x;
    multiCellSprite->shadowScaleOffset.y = in->y;
    multiCellSprite->shadowScaleOffset.z = in->z;
}

void MultiCellSprite_SetShadowRotX(MULTI_CELL_SPRITE *multiCellSprite, u16 rotation) {
    multiCellSprite->shadowRotX = rotation;
}

void MultiCellSprite_SetShadowRotZ(MULTI_CELL_SPRITE *multiCellSprite, u16 value) {
    multiCellSprite->shadowRotZ = value;
}

void MultiCellSprite_SetShadowOffset(MULTI_CELL_SPRITE *multiCellSprite, VecFx32 *offset) {
    multiCellSprite->shadowOffset.x = offset->x;
    multiCellSprite->shadowOffset.y = offset->y;
    multiCellSprite->shadowOffset.z = offset->z;
}

void MultiCellSprite_EnableFlipV(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->flipV = TRUE;
}

void MultiCellSprite_DisableFlipV(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->flipV = FALSE;
}

void MultiCellSprite_ToggleFlipV(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->flipV ^= 1;
}

BOOL MultiCellSprite_IsPaused(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->pause;
}

void MultiCellSprite_PauseAnimation(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->pause |= MULTI_CELL_SPRITE_PAUSE_PAUSED;
}

void MultiCellSprite_FreezeAnimation(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->pause |= MULTI_CELL_SPRITE_PAUSE_FROZEN;
}

void MultiCellSprite_ResumeAnimation(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->pause &= ~MULTI_CELL_SPRITE_PAUSE_PAUSED;
}

void MultiCellSprite_UnfreezeAnimation(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->pause &= ~MULTI_CELL_SPRITE_PAUSE_FROZEN;
}

BOOL MultiCellSprite_IsHidden(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->hidden;
}

void MultiCellSprite_Hide(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->hidden = TRUE;
}

void MultiCellSprite_Show(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->hidden = FALSE;
}

void MultiCellSprite_ToggleHidden(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->hidden ^= 1;
}

NNSG2dMultiCellAnimation *MultiCellSprite_GetMultiCellAnimation(MULTI_CELL_SPRITE *multiCellSprite) {
    return &multiCellSprite->mcAnim;
}

u16 MultiCellSprite_GetAnimationCount(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->mcAnimBank->numSequences;
}

u8 MultiCellSprite_GetIdleNodeCount(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->binTail->idleNodeCount;
}

u16 MultiCellSprite_GetIdleNode(MULTI_CELL_SPRITE *multiCellSprite, u8 index) {
    return multiCellSprite->binTail->idleNodes[index];
}

u16 MultiCellSprite_GetWidth(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->bin->width;
}

u16 MultiCellSprite_GetHeight(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->bin->height;
}

s16 MultiCellSprite_GetOffsetX(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->bin->offsetX;
}

s16 MultiCellSprite_GetOffsetY(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->bin->offsetY;
}

u8 MultiCellSpriteSystem_GetStopCellFlags(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->binTail->stopCellFlags;
}

void MultiCellSprite_SetAnimationEndCallback(MULTI_CELL_SPRITE *multiCellSprite, u32 param,
                                             MultiCellSpriteAnimationCallback callback, u32 unused) {
    NNS_G2dSetAnimCtrlCallBackFunctor(&multiCellSprite->mcAnim.animCtrl, NNS_G2D_ANMCALLBACKTYPE_LAST_FRM, param,
                                      callback);
}

void MultiCellSprite_TraverseNodes(MULTI_CELL_SPRITE *multiCellSprite, u32 param,
                                   BOOL (*func)(u32 param, const NNSG2dMultiCellHierarchyData *node,
                                                NNSG2dCellAnimation *cellAnim, u16 nodeIdx)) {
    NNS_G2dTraverseMCNodes(&multiCellSprite->mcAnim.multiCellInstance, func, param);
}

void MultiCellSprite_StartFade(MULTI_CELL_SPRITE *multiCellSprite, u8 startLevel, u8 endLevel, s32 wait, u32 color) {
    multiCellSprite->fading = TRUE;
    multiCellSprite->fadeLevel = startLevel;
    multiCellSprite->fadeEnd = endLevel;
    multiCellSprite->fadeColor = color;
    multiCellSprite->fadeWaitCount = 0;
    if (wait < 0) {
        multiCellSprite->fadeWait = 0;
        multiCellSprite->fadeStep = -(wait - 1);
    } else {
        multiCellSprite->fadeWait = wait;
        multiCellSprite->fadeStep = 1;
    }
    if (startLevel > endLevel) {
        multiCellSprite->fadeStep *= -1;
    }
}

u8 MultiCellSprite_GetAlpha(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->alpha;
}

void MultiCellSprite_SetAlpha(MULTI_CELL_SPRITE *multiCellSprite, u8 alpha) {
    multiCellSprite->alpha = alpha;
}

void MultiCellSprite_SetShadowAlpha(MULTI_CELL_SPRITE *multiCellSprite, u32 alpha) {
    multiCellSprite->shadowAlpha = alpha;
}

void MultiCellSprite_SetNoShadow(MULTI_CELL_SPRITE *multiCellSprite, u32 noShadow) {
    multiCellSprite->noShadow = noShadow;
}

BOOL MultiCellSprite_IsFading(MULTI_CELL_SPRITE *multiCellSprite) {
    if (multiCellSprite->fading) {
        return TRUE;
    }
    return FALSE;
}

void MultiCellSpriteSystem_SetTexBase(MultiCellSpriteSystem *system, u32 characterOffset) {
    system->texBase = characterOffset;
}

void MultiCellSpriteSystem_SetPlttBase(MultiCellSpriteSystem *system, u32 paletteOffset) {
    system->plttBase = paletteOffset;
}

void MultiCellSprite_SetAnimation(MULTI_CELL_SPRITE *multiCellSprite, u32 animation) {
    const NNSG2dAnimSequence *seq = NNS_G2dGetAnimSequenceByIdx(multiCellSprite->mcAnimBank, animation);

    if (multiCellSprite->mcWork != NULL) {
        GFL_HeapFree(multiCellSprite->mcWork);
    }
    MultiCellSprite_InitMCAnim(multiCellSprite, NNS_G2D_MCTYPE_SHARE_CELLANIM);
    NNS_G2dSetAnimSequenceToMCAnimation(&multiCellSprite->mcAnim, seq);
    multiCellSprite->restart = FALSE;
}

u8 MultiCellSprite_GetMosaic(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->mosaic;
}

// Sets the size of the sprite's mosaic and loads its graphics again
void MultiCellSprite_SetMosaic(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite, int level) {
    if (multiCellSprite->mosaic != level) {
        if (level > MULTI_CELL_SPRITE_MOSAIC_MAX) {
            level = MULTI_CELL_SPRITE_MOSAIC_MAX;
        }
        multiCellSprite->mosaic = level;
        MultiCellSprite_FreeFiles(multiCellSprite);
        LoadMultiCellSpriteGraphicsData(system, multiCellSprite->index, &multiCellSprite->info);
    }
}

void MultiCellSpriteSystem_SetOffsetScale(MultiCellSpriteSystem *system, u32 offset) {
    system->offsetScale = offset;
}

void MultiCellSprite_SetAnimSpeed(MULTI_CELL_SPRITE *multiCellSprite, fx32 speed) {
    multiCellSprite->animSpeed = speed;
}

u16 MultiCellSprite_GetSequenceCount(MULTI_CELL_SPRITE *multiCellSprite) {
    return multiCellSprite->mcAnimBank->numSequences;
}

// Blends the sprite's colors with a color, for the fade to start from
void MultiCellSprite_BlendPalette(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite, u8 evy,
                                  u32 color) {
    MultiCellSpriteLoad *load = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId),
                                                 sizeof(MultiCellSpriteLoad), TRUE, "mcss.c", 1891);

    load->system = system;
    load->inTcbManager = system->tcbManager != NULL;
    load->multiCellSprite = multiCellSprite;
    load->plttProxy = &multiCellSprite->plttProxy;
    load->plttAddr = system->plttBase + multiCellSprite->index * MULTI_CELL_SPRITE_PLTT_SIZE;
    load->pltt = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId), sizeof(NNSG2dPaletteData), FALSE,
                                  "mcss.c", 1899);
    load->pltt->fmt = multiCellSprite->plttProxy.fmt;
    load->pltt->bExtendedPlt = FALSE;
    load->pltt->szByte = multiCellSprite->plttSize;
    load->pltt->pRawData = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId), multiCellSprite->plttSize,
                                            FALSE, "mcss.c", 1904);
    BlendColors(multiCellSprite->pltt, load->pltt->pRawData, multiCellSprite->plttSize / 2, evy, color);
    MI_CpuCopy16(load->pltt->pRawData, multiCellSprite->blendedPltt, multiCellSprite->plttSize);
    if (multiCellSprite->blendTcb != NULL) {
        MultiCellSprite_RemovePaletteTask(multiCellSprite->blendTcb);
        multiCellSprite->blendTcb = NULL;
    }
    if (multiCellSprite->fading == FALSE) {
        if (system->tcbManager != NULL) {
            multiCellSprite->blendTcb = GFL_TCBManagerAddTask(system->tcbManager, MultiCellSprite_PaletteTask, load, 0);
        } else {
            multiCellSprite->blendTcb = GFL_VBlankTCBAdd(MultiCellSprite_PaletteTask, load, 0);
        }
    } else {
        GFL_HeapFree(load->pltt->pRawData);
        GFL_HeapFree(load->pltt);
        GFL_HeapFree(load);
    }
    multiCellSprite->blended = TRUE;
}

// Puts the sprite's own colors back
void MultiCellSprite_ResetPalette(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite) {
    MultiCellSpriteLoad *load = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId),
                                                 sizeof(MultiCellSpriteLoad), TRUE, "mcss.c", 1944);

    load->system = system;
    load->inTcbManager = system->tcbManager != NULL;
    load->multiCellSprite = multiCellSprite;
    load->plttProxy = &multiCellSprite->plttProxy;
    load->plttAddr = system->plttBase + multiCellSprite->index * MULTI_CELL_SPRITE_PLTT_SIZE;
    load->pltt = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId), sizeof(NNSG2dPaletteData), FALSE,
                                  "mcss.c", 1952);
    load->pltt->fmt = multiCellSprite->plttProxy.fmt;
    load->pltt->bExtendedPlt = FALSE;
    load->pltt->szByte = multiCellSprite->plttSize;
    load->pltt->pRawData = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId), multiCellSprite->plttSize,
                                            FALSE, "mcss.c", 1957);
    MI_CpuCopy16(multiCellSprite->pltt, load->pltt->pRawData, multiCellSprite->plttSize);
    if (multiCellSprite->blendTcb != NULL) {
        MultiCellSprite_RemovePaletteTask(multiCellSprite->blendTcb);
        multiCellSprite->blendTcb = NULL;
    }
    if (system->tcbManager != NULL) {
        multiCellSprite->blendTcb = GFL_TCBManagerAddTask(system->tcbManager, MultiCellSprite_PaletteTask, load, 0);
    } else {
        multiCellSprite->blendTcb = GFL_VBlankTCBAdd(MultiCellSprite_PaletteTask, load, 0);
    }
    multiCellSprite->blended = FALSE;
}

void MultiCellSprite_RestartAnimation(MULTI_CELL_SPRITE *multiCellSprite) {
    NNS_G2dRestartMCAnimation(&multiCellSprite->mcAnim);
}

void MultiCellSprite_RequestRestart(MULTI_CELL_SPRITE *multiCellSprite) {
    multiCellSprite->restart = TRUE;
}

void MultiCellSprite_SetReverse(MULTI_CELL_SPRITE *multiCellSprite, BOOL flag) {
    multiCellSprite->reverse = flag;
}

void MultiCellSpriteSystem_SetCellDepth(MultiCellSpriteSystem *system, u32 value) {
    system->cellDepth = value;
}

void MultiCellSpriteSystem_SetOrthoNear(MultiCellSpriteSystem *system, BOOL flag) {
    system->orthoNear = flag;
}

// Reads a sprite's files and starts the load of its characters and palette
static void LoadMultiCellSpriteGraphicsData(MultiCellSpriteSystem *system, int index,
                                            const MultiCellSpriteLoadInfo *info) {
    MULTI_CELL_SPRITE *multiCellSprite = system->multiCellSprite[index];
    MultiCellSpriteLoad *load;
    HeapID heapId = info->unk20 == 1 ? HEAPID_TAIL((HeapID)multiCellSprite->heapId) : multiCellSprite->heapId;

    if (system->arc != NULL && system->arcId == info->arcId) {
        LoadMultiCellSpriteGraphicsDataArc(system, index, info);
        return;
    }

    multiCellSprite->loaded = FALSE;
    NNS_G2dInitImageProxy(&multiCellSprite->imageProxy);
    NNS_G2dInitImagePaletteProxy(&multiCellSprite->plttProxy);
    multiCellSprite->cellFile = GFL_G2DIOReadNCER(info->arcId, info->cells, FALSE, &multiCellSprite->cellBank, heapId);
    multiCellSprite->animFile =
        GFL_G2DIOReadNANR(info->arcId, info->cellAnim, TRUE, &multiCellSprite->animBank, heapId);
    multiCellSprite->mcFile = GFL_G2DIOReadNMCR(info->arcId, info->multiCells, FALSE, &multiCellSprite->mcBank, heapId);
    multiCellSprite->mcAnimFile =
        GFL_G2DIOReadNMAR(info->arcId, info->multiCellAnim, FALSE, &multiCellSprite->mcAnimBank, heapId);
    MultiCellSprite_SetAnimation(multiCellSprite, 0);
    multiCellSprite->bin = GFL_ArcSystemReadHeapNew(info->arcId, info->bin, heapId);
    multiCellSprite->binTail = (MultiCellSpriteBinTail *)((u8 *)multiCellSprite->bin +
                                                          ((sizeof(MultiCellSpriteBin) +
                                                            multiCellSprite->bin->count * sizeof(MultiCellSpriteCell)) &
                                                           ~3));

    load = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId), sizeof(MultiCellSpriteLoad), TRUE, "mcss.c",
                            2114);
    load->system = system;
    load->inTcbManager = system->tcbManager != NULL;
    load->imageProxy = &multiCellSprite->imageProxy;
    load->plttProxy = &multiCellSprite->plttProxy;
    load->charAddr = system->texBase + index * MULTI_CELL_SPRITE_TEX_SIZE;
    load->plttAddr = system->plttBase + index * MULTI_CELL_SPRITE_PLTT_SIZE;
    load->multiCellSprite = multiCellSprite;
    load->charFile = GFL_G2DIOReadBGNCGR(info->arcId, info->character, TRUE, &load->chars,
                                         HEAPID_TAIL((HeapID)multiCellSprite->heapId));
    load->plttFile =
        GFL_G2DIOReadNCLR(info->arcId, info->palette, &load->pltt, HEAPID_TAIL((HeapID)multiCellSprite->heapId));
    multiCellSprite->pltt = GFL_HeapAllocate(heapId, load->pltt->szByte, FALSE, "mcss.c", 2138);
    multiCellSprite->blendedPltt = GFL_HeapAllocate(heapId, load->pltt->szByte, FALSE, "mcss.c", 2139);
    multiCellSprite->plttSize = load->pltt->szByte;
    MI_CpuCopy16(load->pltt->pRawData, multiCellSprite->pltt, load->pltt->szByte);
    if (system->loadCallback != NULL) {
        if (system->loadCallback(info, load, system->loadCallbackWork) == TRUE) {
            system->loadCallback = NULL;
            system->loadCallbackWork = 0;
        }
    }
    if (multiCellSprite->mosaic != 0) {
        MultiCellSprite_MakeMosaic(multiCellSprite, load);
    }
    if (system->tcbManager != NULL) {
        multiCellSprite->loadTcb = GFL_TCBManagerAddTask(system->tcbManager, MultiCellSprite_LoadTask, load, 0);
    } else {
        multiCellSprite->loadTcb = GFL_VBlankTCBAdd(MultiCellSprite_LoadTask, load, 0);
    }
}

// LoadMultiCellSpriteGraphicsData from the archive that the system has open
static void LoadMultiCellSpriteGraphicsDataArc(MultiCellSpriteSystem *system, int index,
                                               const MultiCellSpriteLoadInfo *info) {
    MULTI_CELL_SPRITE *multiCellSprite = system->multiCellSprite[index];
    ArcTool *arc = system->arc;
    MultiCellSpriteLoad *load;

    multiCellSprite->loaded = FALSE;
    NNS_G2dInitImageProxy(&multiCellSprite->imageProxy);
    NNS_G2dInitImagePaletteProxy(&multiCellSprite->plttProxy);
    multiCellSprite->cellFile =
        GFL_G2DIOReadNCERArc(arc, info->cells, FALSE, &multiCellSprite->cellBank, multiCellSprite->heapId);
    multiCellSprite->animFile =
        GFL_G2DIOReadNANRArc(arc, info->cellAnim, TRUE, &multiCellSprite->animBank, multiCellSprite->heapId);
    multiCellSprite->mcFile =
        GFL_G2DIOReadNMCRArc(arc, info->multiCells, FALSE, &multiCellSprite->mcBank, multiCellSprite->heapId);
    multiCellSprite->mcAnimFile =
        GFL_G2DIOReadNMARArc(arc, info->multiCellAnim, FALSE, &multiCellSprite->mcAnimBank, multiCellSprite->heapId);
    MultiCellSprite_SetAnimation(multiCellSprite, 0);
    multiCellSprite->bin = GFL_ArcToolReadHeapNew(arc, info->bin, multiCellSprite->heapId);
    multiCellSprite->binTail = (MultiCellSpriteBinTail *)((u8 *)multiCellSprite->bin +
                                                          ((sizeof(MultiCellSpriteBin) +
                                                            multiCellSprite->bin->count * sizeof(MultiCellSpriteCell)) &
                                                           ~3));

    load = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId), sizeof(MultiCellSpriteLoad), TRUE, "mcss.c",
                            2221);
    load->system = system;
    load->inTcbManager = system->tcbManager != NULL;
    load->imageProxy = &multiCellSprite->imageProxy;
    load->plttProxy = &multiCellSprite->plttProxy;
    load->charAddr = system->texBase + index * MULTI_CELL_SPRITE_TEX_SIZE;
    load->plttAddr = system->plttBase + index * MULTI_CELL_SPRITE_PLTT_SIZE;
    load->multiCellSprite = multiCellSprite;
    load->charFile =
        GFL_G2DIOReadBGNCGRArc(arc, info->character, TRUE, &load->chars, HEAPID_TAIL((HeapID)multiCellSprite->heapId));
    load->plttFile =
        GFL_G2DIOReadNCLRArc(arc, info->palette, &load->pltt, HEAPID_TAIL((HeapID)multiCellSprite->heapId));
    multiCellSprite->pltt = GFL_HeapAllocate(multiCellSprite->heapId, load->pltt->szByte, FALSE, "mcss.c", 2245);
    multiCellSprite->blendedPltt = GFL_HeapAllocate(multiCellSprite->heapId, load->pltt->szByte, FALSE, "mcss.c", 2246);
    multiCellSprite->plttSize = load->pltt->szByte;
    MI_CpuCopy16(load->pltt->pRawData, multiCellSprite->pltt, load->pltt->szByte);
    if (system->loadCallback != NULL) {
        if (system->loadCallback(info, load, system->loadCallbackWork) == TRUE) {
            system->loadCallback = NULL;
            system->loadCallbackWork = 0;
        }
    }
    if (multiCellSprite->mosaic != 0) {
        MultiCellSprite_MakeMosaic(multiCellSprite, load);
    }
    if (system->tcbManager != NULL) {
        multiCellSprite->loadTcb = GFL_TCBManagerAddTask(system->tcbManager, MultiCellSprite_LoadTask, load, 0);
    } else {
        multiCellSprite->loadTcb = GFL_VBlankTCBAdd(MultiCellSprite_LoadTask, load, 0);
    }
}

// Loads a sprite's characters and palette to VRAM. With a mosaic the characters go a frame before the palette
static void MultiCellSprite_LoadTask(TCB *tcb, void *data) {
    MultiCellSpriteLoad *load = data;

    if (load->inTcbManager == FALSE) {
        u32 line = GX_GetVCount();

        if (line < MULTI_CELL_SPRITE_LOAD_LINE_MIN || line > MULTI_CELL_SPRITE_LOAD_LINE_MAX) {
            return;
        }
    }
    if (load->charFile != NULL) {
        NNS_G2dLoadImage2DMapping(load->chars, load->charAddr, NNS_G2D_VRAM_TYPE_3DMAIN, load->imageProxy);
        GFL_HeapFree(load->charFile);
        if (load->multiCellSprite->mosaic == 0) {
            load->charFile = NULL;
            return;
        }
    }
    if (load->multiCellSprite != NULL) {
        load->multiCellSprite->loaded = TRUE;
    }
    if (load->plttFile != NULL) {
        NNS_G2dLoadPalette(load->pltt, load->plttAddr, NNS_G2D_VRAM_TYPE_3DMAIN, load->plttProxy);
        GFL_HeapFree(load->plttFile);
    }
    if (load->multiCellSprite != NULL) {
        load->multiCellSprite->loadTcb = NULL;
    }
    if (load->system != NULL && load->system->shadowTcb != NULL) {
        load->system->shadowTcb = NULL;
    }
    GFL_HeapFree(load);
    GFL_TCBRemove(tcb);
}

// Loads a palette that the system made to VRAM
static void MultiCellSprite_PaletteTask(TCB *tcb, void *data) {
    MultiCellSpriteLoad *load = data;

    if (load->inTcbManager == FALSE) {
        u32 line = GX_GetVCount();

        if (line < MULTI_CELL_SPRITE_LOAD_LINE_MIN || line > MULTI_CELL_SPRITE_LOAD_LINE_MAX) {
            return;
        }
    }
    NNS_G2dInitImagePaletteProxy(load->plttProxy);
    NNS_G2dLoadPalette(load->pltt, load->plttAddr, NNS_G2D_VRAM_TYPE_3DMAIN, load->plttProxy);
    if (load->multiCellSprite != NULL) {
        if (load->multiCellSprite->fadeTcb == tcb) {
            load->multiCellSprite->fadeTcb = NULL;
        }
        if (load->multiCellSprite->blendTcb == tcb) {
            load->multiCellSprite->blendTcb = NULL;
        }
    }
    GFL_HeapFree(load->pltt->pRawData);
    GFL_HeapFree(load->pltt);
    GFL_HeapFree(load);
    GFL_TCBRemove(tcb);
}

static void MultiCellSprite_InitMCAnim(MULTI_CELL_SPRITE *multiCellSprite, u32 mcType) {
    u32 size = NNS_G2dGetMCWorkAreaSize(multiCellSprite->mcBank, mcType);

    multiCellSprite->mcWork = GFL_HeapAllocate(multiCellSprite->heapId, size, FALSE, "mcss.c", 2418);
    NNS_G2dInitMCAnimationInstance(&multiCellSprite->mcAnim, multiCellSprite->mcWork, multiCellSprite->animBank,
                                   multiCellSprite->cellBank, multiCellSprite->mcBank, mcType);
}

static void MultiCellSprite_SetMaterial(void) {
    G3_MaterialColorDiffAmb(GX_RGB(31, 31, 31), GX_RGB(16, 16, 16), TRUE);
    G3_MaterialColorSpecEmi(GX_RGB(16, 16, 16), GX_RGB(0, 0, 0), FALSE);
}

// A step of a sprite's palette fade
static void MultiCellSprite_UpdatePaletteFade(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *multiCellSprite) {
    if (multiCellSprite->fadeWaitCount == 0) {
        MultiCellSpriteLoad *load = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId),
                                                     sizeof(MultiCellSpriteLoad), TRUE, "mcss.c", 2467);

        load->system = system;
        load->inTcbManager = system->tcbManager != NULL;
        load->multiCellSprite = multiCellSprite;
        load->plttProxy = &multiCellSprite->plttProxy;
        load->plttAddr = system->plttBase + multiCellSprite->index * MULTI_CELL_SPRITE_PLTT_SIZE;
        load->pltt = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId), sizeof(NNSG2dPaletteData), FALSE,
                                      "mcss.c", 2475);
        load->pltt->fmt = multiCellSprite->plttProxy.fmt;
        load->pltt->bExtendedPlt = FALSE;
        load->pltt->szByte = multiCellSprite->plttSize;
        load->pltt->pRawData = GFL_HeapAllocate(HEAPID_TAIL((HeapID)multiCellSprite->heapId), multiCellSprite->plttSize,
                                                FALSE, "mcss.c", 2480);
        if (multiCellSprite->blended) {
            BlendColors(multiCellSprite->blendedPltt, load->pltt->pRawData, multiCellSprite->plttSize / 2,
                        multiCellSprite->fadeLevel, multiCellSprite->fadeColor);
        } else {
            BlendColors(multiCellSprite->pltt, load->pltt->pRawData, multiCellSprite->plttSize / 2,
                        multiCellSprite->fadeLevel, multiCellSprite->fadeColor);
        }
        if (multiCellSprite->fadeTcb != NULL) {
            MultiCellSprite_RemovePaletteTask(multiCellSprite->fadeTcb);
            multiCellSprite->fadeTcb = NULL;
        }
        if (system->tcbManager != NULL) {
            multiCellSprite->fadeTcb = GFL_TCBManagerAddTask(system->tcbManager, MultiCellSprite_PaletteTask, load, 0);
        } else {
            multiCellSprite->fadeTcb = GFL_VBlankTCBAdd(MultiCellSprite_PaletteTask, load, 0);
        }
        if (multiCellSprite->fadeLevel == multiCellSprite->fadeEnd) {
            multiCellSprite->fading = FALSE;
        } else {
            multiCellSprite->fadeLevel += multiCellSprite->fadeStep;
            if ((multiCellSprite->fadeStep >= 0 && multiCellSprite->fadeLevel >= multiCellSprite->fadeEnd) ||
                (multiCellSprite->fadeStep < 0 && multiCellSprite->fadeLevel <= multiCellSprite->fadeEnd)) {
                multiCellSprite->fadeLevel = multiCellSprite->fadeEnd;
            }
        }
        multiCellSprite->fadeWaitCount = multiCellSprite->fadeWait;
    } else {
        multiCellSprite->fadeWaitCount--;
    }
}

// Frees a sprite's files and stops its load
static void MultiCellSprite_FreeFiles(MULTI_CELL_SPRITE *multiCellSprite) {
    GFL_HeapFree(multiCellSprite->cellFile);
    GFL_HeapFree(multiCellSprite->animFile);
    GFL_HeapFree(multiCellSprite->mcFile);
    GFL_HeapFree(multiCellSprite->mcAnimFile);
    GFL_HeapFree(multiCellSprite->mcWork);
    GFL_HeapFree(multiCellSprite->bin);
    GFL_HeapFree(multiCellSprite->pltt);
    GFL_HeapFree(multiCellSprite->blendedPltt);
    multiCellSprite->cellFile = NULL;
    multiCellSprite->animFile = NULL;
    multiCellSprite->mcFile = NULL;
    multiCellSprite->mcAnimFile = NULL;
    multiCellSprite->mcWork = NULL;
    multiCellSprite->bin = NULL;
    multiCellSprite->pltt = NULL;
    multiCellSprite->blendedPltt = NULL;
    if (multiCellSprite->loadTcb != NULL) {
        MultiCellSprite_RemoveLoadTask(multiCellSprite->loadTcb);
        multiCellSprite->loadTcb = NULL;
    }
}

// Removes a task of MultiCellSprite_LoadTask
static void MultiCellSprite_RemoveLoadTask(TCB *tcb) {
    MultiCellSpriteLoad *load = GFL_TCBGetData(tcb);

    if (load->charFile != NULL) {
        GFL_HeapFree(load->charFile);
    }
    if (load->plttFile != NULL) {
        GFL_HeapFree(load->plttFile);
    }
    GFL_HeapFree(load);
    GFL_TCBRemove(tcb);
}

// Removes a task of MultiCellSprite_PaletteTask
static void MultiCellSprite_RemovePaletteTask(TCB *tcb) {
    MultiCellSpriteLoad *load = GFL_TCBGetData(tcb);

    GFL_HeapFree(load->pltt->pRawData);
    GFL_HeapFree(load->pltt);
    GFL_HeapFree(load);
    GFL_TCBRemove(tcb);
}

// Makes a mosaic of a sprite's characters: fills each block of the mosaic's size in each quad with the first color
// found in it
static void MultiCellSprite_MakeMosaic(MULTI_CELL_SPRITE *multiCellSprite, MultiCellSpriteLoad *load) {
    int texWidth;
    u8 *chars;
    u32 i;
    int s;
    int t;
    int width;
    int height;
    int size;
    int color;
    int found;
    int x;
    int y;
    int blockY;
    int blockX;
    int s2;
    int t2;
    int width2;
    int height2;
    int blockY2;
    int blockX2;
    int blockWidth;
    int blockHeight;
    int k;
    int j;
    int pixel;
    int column;
    int nibble;
    int blockTop;
    int blockTop2;
    int searchRow;
    int blockLeft;
    int fillRow;
    int fillRow2;
    int searchRow2;
    int blockLeft2;

    if (multiCellSprite->imageProxy.attr.fmt != GX_TEXFMT_PLTT16) {
        return;
    }
    texWidth = pow(2, multiCellSprite->imageProxy.attr.sizeS + 2);
    chars = load->chars->pRawData;
    for (i = 0; i < multiCellSprite->bin->count; i++) {
        s = multiCellSprite->bin->cells[i].quad.s >> FX32_SHIFT;
        t = multiCellSprite->bin->cells[i].quad.t >> FX32_SHIFT;
        width = multiCellSprite->bin->cells[i].quad.width >> FX32_SHIFT;
        height = multiCellSprite->bin->cells[i].quad.height >> FX32_SHIFT;
        size = multiCellSprite->mosaic + 1;
        for (blockY = 0, y = 0; y < height; blockY++, y += size) {
            for (blockX = 0, x = 0; x < width; blockX++, x += size) {
                int colorHi;

                blockWidth = x + size > width ? width - size * blockX : size;
                blockHeight = y + size > height ? height - size * blockY : size;
                found = 0;
                for (k = 0; k < blockHeight; k++) {
                    for (j = 0; j < blockWidth; j++) {
                        column = s + x + j;
                        searchRow = t + y + k;
                        pixel = column / 2 + searchRow * texWidth;
                        // BUG: The pixel's half of the byte is taken from the block's column, not the image's, which
                        // differ where a quad starts at an odd pixel
#ifdef BUGFIX
                        if (column & 1) {
#else
                        if (j & 1) {
#endif
                            nibble = (chars[pixel] & 0xf0) >> 4;
                        } else {
                            nibble = chars[pixel] & 0x0f;
                        }
                        if (nibble != 0) {
                            found = nibble;
                            break;
                        }
                    }
                    if (found != 0) {
                        break;
                    }
                }
                color = (u8)found;
                colorHi = color << 4;
                for (k = 0; k < blockHeight; k++) {
                    for (j = 0; j < blockWidth; j++) {
                        blockLeft = s + x;
                        column = blockLeft + j;
                        blockTop = t + y;
                        fillRow = blockTop + k;
                        pixel = column / 2 + fillRow * texWidth;
                        if (pixel < MULTI_CELL_SPRITE_TEX_SIZE) {
                            if (column & 1) {
                                chars[pixel] = (chars[pixel] & 0x0f) | colorHi;
                            } else {
                                chars[pixel] = (chars[pixel] & 0xf0) | color;
                            }
                        }
                    }
                }
            }
        }
        width2 = multiCellSprite->bin->cells[i].quad2.width;
        if (width2 != 0) {
            s2 = multiCellSprite->bin->cells[i].quad2.s >> FX32_SHIFT;
            t2 = multiCellSprite->bin->cells[i].quad2.t >> FX32_SHIFT;
            width2 >>= FX32_SHIFT;
            height2 = (multiCellSprite->bin->cells[i].quad2.height >> FX32_SHIFT) * 2;
            for (blockY2 = 0, y = 0; y < height2; blockY2++, y += size) {
                for (blockX2 = 0, x = 0; x < width2; blockX2++, x += size) {
                    int colorHi;

                    blockWidth = x + size > width2 ? width2 - size * blockX2 : size;
                    blockHeight = y + size > height2 ? height2 - size * blockY2 : size;
                    found = 0;
                    for (k = 0; k < blockHeight; k++) {
                        for (j = 0; j < blockWidth; j++) {
                            column = s2 + x + j;
                            searchRow2 = t2 + y + k;
                            pixel = column / 2 + searchRow2 * texWidth;
                            // BUG: The pixel's half of the byte is taken from the block's column, not the image's,
                            // which differ where a quad starts at an odd pixel
#ifdef BUGFIX
                            if (column & 1) {
#else
                            if (j & 1) {
#endif
                                nibble = (chars[pixel] & 0xf0) >> 4;
                            } else {
                                nibble = chars[pixel] & 0x0f;
                            }
                            if (nibble != 0) {
                                found = nibble;
                                break;
                            }
                        }
                        if (found != 0) {
                            break;
                        }
                    }
                    color = (u8)found;
                    colorHi = color << 4;
                    for (k = 0; k < blockHeight; k++) {
                        for (j = 0; j < blockWidth; j++) {
                            blockLeft2 = s2 + x;
                            column = blockLeft2 + j;
                            blockTop2 = t2 + y;
                            fillRow2 = blockTop2 + k;
                            pixel = column / 2 + fillRow2 * texWidth;
                            if (pixel < MULTI_CELL_SPRITE_TEX_SIZE) {
                                if (column & 1) {
                                    chars[pixel] = (chars[pixel] & 0x0f) | colorHi;
                                } else {
                                    chars[pixel] = (chars[pixel] & 0xf0) | color;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

// A vector times a 4x4 matrix, with the w that the result is to be divided by
static void MultiCellSprite_MulVecMtx44(const VecFx32 *vec, const MtxFx44 *mtx, VecFx32 *dest, fx32 *w) {
    fx64 y = vec->y;
    fx64 x = vec->x;
    fx64 z = vec->z;

    dest->x = (fx32)((x * mtx->m[0][0] + y * mtx->m[1][0] + z * mtx->m[2][0]) >> FX32_SHIFT);
    dest->x += mtx->m[3][0];
    dest->y = (fx32)((x * mtx->m[0][1] + y * mtx->m[1][1] + z * mtx->m[2][1]) >> FX32_SHIFT);
    dest->y += mtx->m[3][1];
    dest->z = (fx32)((x * mtx->m[0][2] + y * mtx->m[1][2] + z * mtx->m[2][2]) >> FX32_SHIFT);
    dest->z += mtx->m[3][2];
    *w = (fx32)((x * mtx->m[0][3] + y * mtx->m[1][3] + z * mtx->m[2][3]) >> FX32_SHIFT);
    *w += mtx->m[3][3];
}
