#ifndef POKEBW2_GFL_GRAPHICS_GRAPHICS_CELL_ACTOR_H
#define POKEBW2_GFL_GRAPHICS_GRAPHICS_CELL_ACTOR_H

#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nnsys/g2d.h"

// Cell actors, the OAM sprites of the 2D engines

// Holds cell actors, 0xe4 bytes each
typedef struct CellActorUnit CellActorUnit;
typedef struct CellActor CellActor;
typedef struct CellActorAnim CellActorAnim;
typedef struct CellActorSystem CellActorSystem;

typedef struct {
    s16 x;
    s16 y;
    u16 sequence;
    u8 priority;
    u8 bgPriority;
} CellActorSetup;

typedef struct {
    // Where the main and sub screens are, for actors positioned on them
    s16 mainX;
    s16 mainY;
    s16 subX;
    s16 subY;
    // The OAMs of each engine the system uses
    u8 oamStartMain;
    u8 oamCountMain;
    u8 oamStartSub;
    u8 oamCountSub;
    // How many VRAM transfer cell animations can play at once
    u32 transferCount;
    // How many resources of each kind can be loaded
    u16 charCount;
    u16 plttCount;
    u16 cellAnimCount;
    // A fourth, spare count the system keeps but does not use
    u16 spareCount;
    // Where the resources start in OBJ VRAM, in 32-byte units
    u16 charOffsetMain;
    u16 charOffsetSub;
} CellActorSystemSetup;

// The setup that most apps create the system with, the same as the intro's copy: the sub screen's surface at y 512,
// apart from the main screen's
extern const CellActorSystemSetup gCellActorSystemSetupSplitScreens;
// Game Sync's screens' setup: the sub screen's surface at y 192, right below the main screen's
extern const CellActorSystemSetup gCellActorSystemSetupJoinedScreens;

// Where a resource is loaded: CELL_ACTOR_VRAM_MAIN, _SUB or _BOTH
enum {
    CELL_ACTOR_VRAM_MAIN,
    CELL_ACTOR_VRAM_SUB,
    CELL_ACTOR_VRAM_BOTH,
};

// The surfaces of the default renderer, which the actors' positions are relative to. An enum, which MWCC does not
// propagate as a constant, as the Pokédex's info page shows
typedef enum {
    CELL_ACTOR_SURFACE_MAIN,
    CELL_ACTOR_SURFACE_SUB,
} CellActorSurface;

typedef struct CellActorRenderer CellActorRenderer;

// A surface of a renderer: its view, its screen and how it culls cells
typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    u32 screen;
    u32 culling;
} CellActorSurfaceSetup;

typedef struct {
    s16 x;
    s16 y;
} CellActorPosition;

typedef struct {
    fx32 x;
    fx32 y;
} CellActorScale;

typedef struct {
    CellActorSetup base;
    CellActorPosition affineCenter;
    fx32 scaleX;
    fx32 scaleY;
    u16 rotation;
    u16 affineMode;
} CellActorSetupEx;

// When an animation callback is called
enum {
    CELL_ACTOR_CALLBACK_LAST_FRAME,
    CELL_ACTOR_CALLBACK_FRAME,
    CELL_ACTOR_CALLBACK_EVERY_FRAME,
};

typedef struct {
    u16 type;
    // For CELL_ACTOR_CALLBACK_FRAME
    u16 frame;
    u32 param;
    NNSG2dAnmCallBackPtr func;
} CellActorCallback;

// The system's resources and transfers, laid out in clact.c
typedef struct CellActorCharResource CellActorCharResource;
typedef struct CellActorPlttResource CellActorPlttResource;
typedef struct CellActorCellAnimResource CellActorCellAnimResource;
typedef struct CellActorTransferTask CellActorTransferTask;

typedef struct {
    VRAMManager *vramManagerMain;
    VRAMManager *vramManagerSub;
    CellActorCharResource *chars;
    CellActorPlttResource *pltts;
    CellActorCellAnimResource *cellAnims;
    u16 charCount;
    u16 plttCount;
    u16 cellAnimCount;
    // A fourth, spare count the system keeps but does not use
    u16 spareCount;
    u16 offsetMain;
    u16 offsetSub;
} CellActorResourceManager;

typedef struct {
    NNSG2dOamManagerInstance man;
    BOOL active;
} CellActorOamManager;

struct CellActorRenderer {
    NNSG2dRendererInstance renderer;
    NNSG2dRenderSurface *surfaces;
    u16 surfaceCount;
    // The hint that the renderers begin rendering with, NNS_G2D_RDR_OPZHINT_LOCK_PARAMS with a single surface
    u16 opzHint;
};

typedef struct {
    NNSG2dCellTransferState *states;
    CellActorTransferTask *tasks;
    u32 count;
    BOOL active;
} CellActorTransfer;

struct CellActorSystem {
    CellActorOamManager oamMans[2];
    CellActorRenderer renderer;
    CellActorTransfer transfer;
    // What the OAMs' palettes are offset or set to, which the renderers set for each actor they draw
    u16 palettes[2];
    u32 paletteMode;
    BOOL updating;
    BOOL oamReady;
    CellActorUnit *units;
    CellActorResourceManager res;
};

struct CellActorUnit {
    CellActor *actors;
    // The actors in use, as a list sorted by priority
    CellActor *actorList;
    CellActorRenderer *renderer;
    u16 count;
    u8 rendererType : 4;
    u8 active : 1;
    // These two pick the unit's renderer (clact_itcm.c): whether only the visible actors' animations advance, and
    // whether the renderer is set up once, with the first actor's images, attributes and palette, for every actor
    u8 visibleAnimOnly : 1;
    u8 sharedParams : 1;
    u8 priority;
    CellActorUnit *next;
    CellActorUnit *prev;
};

// How an actor animates: a cell animation, one whose characters are transferred to VRAM as it plays, or a multi-cell
// animation
enum {
    CELL_ACTOR_ANIM_CELL,
    CELL_ACTOR_ANIM_VRAM_TRANSFER,
    CELL_ACTOR_ANIM_MULTICELL,
};

struct CellActorAnim {
    u32 type;
    NNSG2dCellDataBank *cells;
    NNSG2dAnimBankData *anims;
    union {
        struct {
            NNSG2dCellAnimation cellAnim;
            u32 transferHandle;
        };
        struct {
            NNSG2dMultiCellAnimation mcAnim;
            NNSG2dMultiCellDataBank *mcBank;
            NNSG2dAnimBankData *mcAnims;
            void *mcWork;
        };
    };
};

struct CellActor {
    CellActor *next;
    CellActor *prev;
    CellActorUnit *unit;
    CellActorPosition pos;
    CellActorPosition affineCenter;
    CellActorScale scale;
    NNSG2dImageProxy imgProxy;
    NNSG2dImagePaletteProxy pltProxy;
    // How far the renderers advance the animation each frame, with autoAnim
    fx32 autoAnimSpeed;
    u16 rotation;
    u16 sequence;
    u16 charIdx;
    u16 plttIdx;
    u32 priority : 8;
    // The OAM attributes the renderer overwrites, NNS_G2D_RND_OVERWRITE_*
    u32 overwrite : 4;
    u32 palette : 4;
    u32 bgPriority : 2;
    u32 affineMode : 2;
    u32 flip : 2;
    u32 objMode : 2;
    u32 mosaic : 1;
    u32 autoAnim : 1;
    u32 visible : 1;
    u32 playMode : 4;
    // Whether palette is the OAMs' palette rather than an offset to it
    u32 paletteMode : 1;
    // Whether the renderers draw only the current cell, without the animation's own transforms
    u32 cellOnly : 1;
    CellActorAnim anim;
};

void CellActorSystem_Create(const CellActorSystemSetup *setup, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
void CellActorSystem_Delete(void);
void CellActorSystem_Draw(void);
void CellActorSystem_VBlank(void);
void CellActorSystem_ResetOamBuffers(void);

// Load characters (NCGR), a palette (NCLR), and cells with their animations (NCER and NANR) from an archive, and
// return their resource indices
u32 CellActorSystem_LoadChars(ArcTool *arc, u32 fileId, BOOL compressed, u32 vramType, HeapID heapId);
u32 CellActorSystem_AllocChars(u32 size, u32 vramType, HeapID heapId);
void CellActorSystem_FreeChars(u32 chars);
// Replace the data of loaded characters
void CellActorSystem_ReplaceCharData(u32 chars, NNSG2dCharacterData *character);
void CellActorSystem_WriteCharData(u32 chars, void *src, u32 size, u32 offset, u32 vramType);
void CellActorSystem_GetCharProxy(u32 chars, NNSG2dImageProxy *proxy);
u32 CellActorSystem_GetCharVramAddr(u32 chars, BOOL sub);
u32 CellActorSystem_LoadPltt(ArcTool *arc, u32 fileId, u32 vramType, u16 offset, HeapID heapId);
// CellActorSystem_LoadPltt loading count palettes from start, all when 0
u32 CellActorSystem_LoadPlttRange(ArcTool *arc, u32 fileId, u32 vramType, u16 offset, u16 start, u16 count,
                                  HeapID heapId);
u32 CellActorSystem_LoadPlttEx(ArcTool *arc, u32 fileId, u32 vramType, u16 offset, HeapID heapId);
void CellActorSystem_FreePltt(u32 palette);
// Replace the data of a loaded palette, count palettes of it or all when 0
void CellActorSystem_ReplacePlttData(u32 palette, NNSG2dPaletteData *data, u32 count);
void CellActorSystem_GetPlttProxy(u32 palette, NNSG2dImagePaletteProxy *proxy);
u32 CellActorSystem_GetPlttVramAddr(u32 palette, BOOL sub);
u32 CellActorSystem_LoadCellAnims(ArcTool *arc, u32 cellFileId, u32 animFileId, HeapID heapId);
void CellActorSystem_FreeCellAnims(u32 cellAnims);

// A renderer of its own for units, with count surfaces
CellActorRenderer *CellActorRenderer_Create(const CellActorSurfaceSetup *setups, u16 count, HeapID heapId);
void CellActorRenderer_Delete(CellActorRenderer *renderer);
void CellActorRenderer_SetSurfacePosition(CellActorRenderer *renderer, u32 surface, const CellActorPosition *pos);
void CellActorRenderer_GetSurfacePosition(CellActorRenderer *renderer, u32 surface, CellActorPosition *pos);
void CellActorRenderer_SetCulling(CellActorRenderer *renderer, BOOL cull);

CellActorUnit *CellActorUnit_Create(u16 count, u8 priority, HeapID heapId);
void CellActorUnit_Delete(CellActorUnit *unit);
void CellActorUnit_SetActive(CellActorUnit *unit, BOOL active);
BOOL CellActorUnit_IsActive(CellActorUnit *unit);
void CellActorUnit_SetVisibleAnimOnly(CellActorUnit *unit, BOOL visibleAnimOnly);
void CellActorUnit_SetSharedParams(CellActorUnit *unit, BOOL sharedParams);
void CellActorUnit_SetRenderer(CellActorUnit *unit, CellActorRenderer *renderer);
void CellActorUnit_UseSystemRenderer(CellActorUnit *unit);

// Positions are relative to a surface of the unit's renderer, or absolute with surface 0xffff
CellActor *CellActor_Create(CellActorUnit *unit, u32 chars, u32 palette, u32 cellAnims, const CellActorSetup *setup,
                            u16 surface, HeapID heapId);
CellActor *CellActor_CreateEx(CellActorUnit *unit, u32 chars, u32 palette, u32 cellAnims, const CellActorSetupEx *setup,
                              u16 surface, HeapID heapId);
void CellActor_Delete(CellActor *actor);
void CellActor_SetVisible(CellActor *actor, BOOL visible);
BOOL CellActor_IsVisible(CellActor *actor);
void CellActor_SetSurfacePosition(CellActor *actor, const CellActorPosition *pos, u16 surface);
void CellActor_GetSurfacePosition(CellActor *actor, CellActorPosition *pos, u16 surface);
void CellActor_SetSurfacePositionAxis(CellActor *actor, s16 value, u16 surface, u32 axis);
s16 CellActor_GetSurfacePositionAxis(CellActor *actor, u16 surface, u32 axis);
void CellActor_SetPosition(CellActor *actor, const CellActorPosition *pos);
void CellActor_GetPosition(const CellActor *actor, CellActorPosition *pos);
void CellActor_SetPositionAxis(CellActor *actor, s16 value, u32 axis);
s16 CellActor_GetPositionAxis(CellActor *actor, u32 axis);
void CellActor_SetAffineMode(CellActor *actor, u32 affineMode);
void CellActor_SetAffineCenter(CellActor *actor, const CellActorPosition *center);
void CellActor_SetAffineCenterAxis(CellActor *actor, s16 value, u32 axis);
void CellActor_SetScale(CellActor *actor, const CellActorScale *scale);
void CellActor_GetScale(CellActor *actor, CellActorScale *scale);
void CellActor_SetScaleAxis(CellActor *actor, fx32 value, u32 axis);
fx32 CellActor_GetScaleAxis(CellActor *actor, u32 axis);
void CellActor_SetRotation(CellActor *actor, u16 rotation);
u16 CellActor_GetRotation(CellActor *actor);
void CellActor_SetFlip(CellActor *actor, u32 axis, BOOL flip);
BOOL CellActor_GetFlip(CellActor *actor, u32 axis);
// The actor's OBJ mode, GX_OAM_MODE_*
void CellActor_SetObjMode(CellActor *actor, u32 mode);
u32 CellActor_GetObjMode(CellActor *actor);
// How CellActor_SetPalette combines the actor palette with each OAM palette index
enum {
    CELL_ACTOR_PALETTE_ADD = 0,
    CELL_ACTOR_PALETTE_REPLACE = 1,
};

void CellActor_SetPalette(CellActor *actor, u32 palette, u32 paletteMode);
u8 CellActor_GetPalette(CellActor *actor);
void CellActor_SetPlttProxy(CellActor *actor, const NNSG2dImagePaletteProxy *proxy);
void CellActor_GetPlttProxy(CellActor *actor, NNSG2dImagePaletteProxy *proxy);
void CellActor_SetImageProxy(CellActor *actor, const NNSG2dImageProxy *proxy);
void CellActor_GetImageProxy(CellActor *actor, NNSG2dImageProxy *proxy);
u16 CellActor_GetCharIdx(CellActor *actor);
u16 CellActor_GetPlttIdx(CellActor *actor);
void CellActor_SetPriority(CellActor *actor, u8 priority);
u8 CellActor_GetPriority(CellActor *actor);
void CellActor_SetBgPriority(CellActor *actor, u32 bgPriority);
u8 CellActor_GetBgPriority(CellActor *actor);
// Sets the actor's animation sequence
void CellActor_SetSequence(CellActor *actor, u16 sequence);
u16 CellActor_GetSequence(CellActor *actor);
u16 CellActor_GetSequenceCount(CellActor *actor);
// Sets it only when it changes
void CellActor_ChangeSequence(CellActor *actor, u16 sequence);
// Act on the actor's animation controller
void CellActor_SetAnimTime(CellActor *actor, fx32 time);
void CellActor_SetAnimSpeed(CellActor *actor, fx32 speed);
fx32 CellActor_GetAnimTime(CellActor *actor);
void CellActor_SetAnimFrame(CellActor *actor, u16 frame);
u16 CellActor_GetAnimFrame(CellActor *actor);
void CellActor_SetAutoAnim(CellActor *actor, BOOL autoAnim);
BOOL CellActor_IsAutoAnim(CellActor *actor);
void CellActor_SetAutoAnimSpeed(CellActor *actor, fx32 speed);
void CellActor_StartAnim(CellActor *actor);
void CellActor_StopAnim(CellActor *actor);
BOOL CellActor_IsAnimActive(CellActor *actor);
void CellActor_RestartAnim(CellActor *actor);
void CellActor_SetPlayMode(CellActor *actor, u32 playMode);
void CellActor_SetAnimCallback(CellActor *actor, const CellActorCallback *callback);
void CellActor_ClearAnimCallback(CellActor *actor);
void CellActor_SetDrawAnim(CellActor *actor, BOOL drawAnim);
// The actor system, which the renderers of clact_itcm.c read
extern CellActorSystem *g_CellActorSystem;

// Called from the renderers of clact_itcm.c: tick the actor's animation, and set its speed
void CellActorAnim_Tick(CellActorAnim *anim, fx32 frames);
void CellActorAnim_SetSpeed(CellActorAnim *anim, fx32 speed);

#endif // POKEBW2_GFL_GRAPHICS_GRAPHICS_CELL_ACTOR_H
