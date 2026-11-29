#ifndef POKEBW2_PML_PML_MULTI_CELL_SPRITE_H
#define POKEBW2_PML_PML_MULTI_CELL_SPRITE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nnsys/g2d.h"
#include "struct_decls.h"

// MULTI_CELL_SPRITE, the system that draws Pokémon and trainer sprites from multi-cell animations. It is mcss.c in the
// main module

typedef struct MultiCellSpriteSystem MultiCellSpriteSystem;
typedef struct MULTI_CELL_SPRITE MULTI_CELL_SPRITE;

// The archive and files of a sprite's graphics, as SetupPokemonLoaderFSTool fills it in
typedef struct {
    u32 arcId;
    u32 character;
    u32 palette;
    u32 cells;
    u32 cellAnime;
    u32 multiCells;
    u32 multiCellAnime;
    u32 bin;
    // The default MULTI_CELL_SPRITE file-loading path uses 1 to select the tail heap. The separate musical renderer
    // instead uses this word as the Spinda personality; there is no uniform meaning across both loaders.
    u32 unk20;
} MCSSLoadInfo;

// Called with the callback's parameter and the animation's frame
typedef void (*MCSSAnimationCallback)(u32 param, fx32 frame);

// A sprite's characters and palette on their way to VRAM, which a task loads in the V-blank. A palette that the
// system blends has no files: its palette data and colors are allocated
typedef struct {
    NNSG2dCharacterData *chars;
    NNSG2dPaletteData *pltt;
    NNSG2dImageProxy *imageProxy;
    NNSG2dImagePaletteProxy *plttProxy;
    void *charFile;
    void *plttFile;
    u32 charAddr;
    u32 plttAddr;
    MultiCellSpriteSystem *system;
    MULTI_CELL_SPRITE *mcss;
    // Whether the task runs in the system's task manager, and not in the V-blank's
    BOOL inTcbManager;
} MultiCellSpriteLoad;

// Called with a sprite's files read and not yet loaded, to change its characters. Returning TRUE removes the callback
typedef BOOL (*MultiCellSpriteLoadCallback)(const MCSSLoadInfo *info, MultiCellSpriteLoad *load, u32 work);

MultiCellSpriteSystem *MCSSSys_Create(u32 capacity, HeapID heapId);
void MCSSSys_Free(MultiCellSpriteSystem *system);
// Steps the animation of every sprite that is not paused
void MCSSSys_Update(MultiCellSpriteSystem *system);
void MCSSSys_Draw(MultiCellSpriteSystem *system);
MULTI_CELL_SPRITE *MCSSSys_Add(MultiCellSpriteSystem *system, fx32 x, fx32 y, fx32 z, const MCSSLoadInfo *info);
void MCSSSys_Remove(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *mcss);
void MCSSSys_EnableOrtho(MultiCellSpriteSystem *system);
void MCSSSys_DisableOrtho(MultiCellSpriteSystem *system);
// The archive of the sprites' files, which MCSSSys_OpenArc opens and MCSSSys_CloseArc closes, and the task manager that
// runs the sprites' fades, which an app clears while it adds sprites
void MCSSSys_OpenArc(MultiCellSpriteSystem *system, u32 arcId);
void MCSSSys_CloseArc(MultiCellSpriteSystem *system);
void MCSSSys_SetTCBManager(MultiCellSpriteSystem *system, TCBManager *tcbMgr);
void MultiCellSpriteSystem_SetLoadCallback(MultiCellSpriteSystem *system, MultiCellSpriteLoadCallback callback,
                                           u32 work);
void MCSS_Reload(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *mcss, const MCSSLoadInfo *info);
// Where the sprites' character and palette data go: each sprite's is at these offsets plus 0x4000 and 0x20 bytes per
// slot
void MCSSSys_SetTexBase(MultiCellSpriteSystem *system, u32 characterOffset);
void MCSSSys_SetPlttBase(MultiCellSpriteSystem *system, u32 paletteOffset);
void MCSSSys_SetOffsetScale(MultiCellSpriteSystem *system, u32 offset);

void MCSS_GetPosition(MULTI_CELL_SPRITE *mcss, VecFx32 *position);
void MCSS_SetPosition(MULTI_CELL_SPRITE *mcss, VecFx32 *position);
void MCSS_SetScale(MULTI_CELL_SPRITE *mcss, VecFx32 *scale);
void MCSS_SetScaleOffset(MULTI_CELL_SPRITE *mcss, VecFx32 *offset);
void MCSS_SetShadowScale(MULTI_CELL_SPRITE *mcss, VecFx32 *scale);
void MCSS_SetShadowRotX(MULTI_CELL_SPRITE *mcss, u16 rotation);
void MCSS_SetShadowOffset(MULTI_CELL_SPRITE *mcss, VecFx32 *offset);
void MCSS_EnableFlipV(MULTI_CELL_SPRITE *mcss);
void MCSS_DisableFlipV(MULTI_CELL_SPRITE *mcss);
void MCSS_PauseAnimation(MULTI_CELL_SPRITE *mcss);
void MCSS_ResumeAnimation(MULTI_CELL_SPRITE *mcss);
void MCSS_Hide(MULTI_CELL_SPRITE *mcss);
void MCSS_Show(MULTI_CELL_SPRITE *mcss);
// Sets the callback that runs when the sprite's animation reaches its last frame
void MCSS_SetAnimationEndCallback(MULTI_CELL_SPRITE *mcss, u32 param, MCSSAnimationCallback callback, u32 unused);
// Alpha from 0 to 31
void MCSS_SetAlpha(MULTI_CELL_SPRITE *mcss, u8 alpha);
void MCSS_SetAnimation(MULTI_CELL_SPRITE *mcss, u32 animation);
void MCSS_RestartAnimation(MULTI_CELL_SPRITE *mcss);
// Alpha from 0 to 31
u8 MCSS_GetAlpha(MULTI_CELL_SPRITE *mcss);
// Fades the palette between two levels of a color, and whether the fade is running
void MCSS_StartFade(MULTI_CELL_SPRITE *mcss, u8 startLevel, u8 endLevel, s32 wait, u32 color);
BOOL MCSS_IsFading(MULTI_CELL_SPRITE *mcss);
void MCSS_SetNoShadow(MULTI_CELL_SPRITE *mcss, u32 noShadow);
void MCSS_SetShadowAlpha(MULTI_CELL_SPRITE *mcss, u32 alpha);
void MCSS_SetPositionOffset(MULTI_CELL_SPRITE *mcss, VecFx32 *offset);
u16 MCSS_GetHeight(MULTI_CELL_SPRITE *mcss);
u16 MCSS_GetWidth(MULTI_CELL_SPRITE *mcss);
s16 MCSS_GetOffsetX(MULTI_CELL_SPRITE *mcss);
s16 MCSS_GetOffsetY(MULTI_CELL_SPRITE *mcss);
// The sprite's multi-cell animation, whose animation controller NNS_G2dSetAnimCtrlCallBackFunctor takes
NNSG2dMultiCellAnimation *MCSS_GetMultiCellAnimation(MULTI_CELL_SPRITE *mcss);
void MCSS_SetLoopAnimation(MULTI_CELL_SPRITE *mcss);
// Called as a sprite's animation ends
void MCSS_RequestRestart(MULTI_CELL_SPRITE *mcss);

// More of a sprite's state, which the battle view's sprites use
void MCSS_EnableOrtho(MULTI_CELL_SPRITE *mcss);
void MCSS_DisableOrtho(MULTI_CELL_SPRITE *mcss);
void MCSS_GetPositionOffset(MULTI_CELL_SPRITE *mcss, VecFx32 *out);
void MCSS_GetScale(MULTI_CELL_SPRITE *mcss, VecFx32 *out);
void MCSS_GetScaleOffset(MULTI_CELL_SPRITE *mcss, VecFx32 *out);
void MCSS_GetRotation(MULTI_CELL_SPRITE *mcss, VecFx32 *out);
void MCSS_SetRotation(MULTI_CELL_SPRITE *mcss, const VecFx32 *in);
void MCSS_GetShadowScaleOffset(MULTI_CELL_SPRITE *mcss, VecFx32 *out);
void MCSS_SetShadowScaleOffset(MULTI_CELL_SPRITE *mcss, VecFx32 *in);
void MCSS_SetShadowRotZ(MULTI_CELL_SPRITE *mcss, u16 value);
void MCSS_ToggleFlipV(MULTI_CELL_SPRITE *mcss);
BOOL MCSS_IsPaused(MULTI_CELL_SPRITE *mcss);
void MCSS_FreezeAnimation(MULTI_CELL_SPRITE *mcss);
void MCSS_UnfreezeAnimation(MULTI_CELL_SPRITE *mcss);
BOOL MCSS_IsHidden(MULTI_CELL_SPRITE *mcss);
void MCSS_ToggleHidden(MULTI_CELL_SPRITE *mcss);
u16 MCSS_GetAnimationCount(MULTI_CELL_SPRITE *mcss);
u8 MCSS_GetIdleNodeCount(MULTI_CELL_SPRITE *mcss);
u16 MCSS_GetIdleNode(MULTI_CELL_SPRITE *mcss, u8 index);
u8 MCSSSys_GetStopCellFlags(MULTI_CELL_SPRITE *mcss);
void MCSS_TraverseNodes(MULTI_CELL_SPRITE *mcss, u32 param,
                        BOOL (*func)(u32 param, const NNSG2dMultiCellHierarchyData *node, NNSG2dCellAnimation *cellAnim,
                                     u16 nodeIdx));
u8 MCSS_GetMosaic(MULTI_CELL_SPRITE *mcss);
void MCSS_SetMosaic(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *mcss, int level);
void MCSS_SetAnimSpeed(MULTI_CELL_SPRITE *mcss, fx32 speed);
u16 MCSS_GetSequenceCount(MULTI_CELL_SPRITE *mcss);
void MCSS_BlendPalette(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *mcss, u8 evy, u32 color);
void MCSS_ResetPalette(MultiCellSpriteSystem *system, MULTI_CELL_SPRITE *mcss);
void MCSS_SetReverse(MULTI_CELL_SPRITE *mcss, BOOL flag);
void MCSSSys_SetCellDepth(MultiCellSpriteSystem *system, u32 value);
void MCSSSys_SetOrthoNear(MultiCellSpriteSystem *system, BOOL flag);
// The rest is mcss_tool.c's, which fills in the files of a Pokémon's or a trainer's sprite

// The files of a Pokémon's sprite, with dir and egg as GetPokemonPaletteDataNo takes them
void SetupPokemonLoaderFSTool(u32 species, u32 form, u32 sex, BOOL rare, BOOL egg, MCSSLoadInfo *info, u32 dir);
// The files of a trainer's sprite, from the front or the back
void GetTrainerSpriteResIDs(u32 trainerType, MCSSLoadInfo *info, BOOL back);
// Draws a Spinda's spots for its personality on the next sprite added
void MCSSSys_SetSpindaLoadCallback(MultiCellSpriteSystem *system, u32 personality);
// Draws a Spinda's spots for its personality on a sprite's characters
void MCSS_DrawSpindaSpots(void *chars, u32 personality);
// Adds the sprite of a party Pokémon
MULTI_CELL_SPRITE *MCSSSys_AddPartyPkm(MultiCellSpriteSystem *system, PartyPkm *pkm, u32 dir, fx32 x, fx32 y, fx32 z);

// SetupPokemonLoaderByBoxData for a party Pokémon
void SetupPokemonLoaderByPartyPkm(PartyPkm *pkm, MCSSLoadInfo *info, u32 dir);

#endif // POKEBW2_PML_PML_MULTI_CELL_SPRITE_H
