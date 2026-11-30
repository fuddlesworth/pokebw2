#ifndef POKEBW2_PML_PML_MULTI_CELL_SPRITE_H
#define POKEBW2_PML_PML_MULTI_CELL_SPRITE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nnsys/g2d.h"
#include "struct_decls.h"

// MultiCellSprite, the system that draws Pokémon and trainer sprites from multi-cell animations. It is mcss.c in the
// main module

typedef struct MultiCellSpriteSystem MultiCellSpriteSystem;
typedef struct MultiCellSprite MultiCellSprite;

// The archive and files of a sprite's graphics, as SetupPokemonLoaderFSTool fills it in
typedef struct {
    u32 arcId;
    u32 character;
    u32 palette;
    u32 cells;
    u32 cellAnim;
    u32 multiCells;
    u32 multiCellAnim;
    u32 bin;
    // The default MultiCellSprite file-loading path uses 1 to select the tail heap. The separate musical renderer
    // instead uses this word as the Spinda personality; there is no uniform meaning across both loaders.
    u32 unk20;
} MultiCellSpriteLoadInfo;

// Called with the callback's parameter and the animation's frame
typedef void (*MultiCellSpriteAnimationCallback)(u32 param, fx32 frame);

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
    MultiCellSprite *multiCellSprite;
    // Whether the task runs in the system's task manager, and not in the V-blank's
    BOOL inTcbManager;
} MultiCellSpriteLoad;

// Called with a sprite's files read and not yet loaded, to change its characters. Returning TRUE removes the callback
typedef BOOL (*MultiCellSpriteLoadCallback)(const MultiCellSpriteLoadInfo *info, MultiCellSpriteLoad *load, u32 work);

MultiCellSpriteSystem *MultiCellSpriteSystem_Create(u32 capacity, HeapID heapId);
void MultiCellSpriteSystem_Free(MultiCellSpriteSystem *system);
// Steps the animation of every sprite that is not paused
void MultiCellSpriteSystem_Update(MultiCellSpriteSystem *system);
void MultiCellSpriteSystem_Draw(MultiCellSpriteSystem *system);
MultiCellSprite *MultiCellSpriteSystem_Add(MultiCellSpriteSystem *system, fx32 x, fx32 y, fx32 z,
                                           const MultiCellSpriteLoadInfo *info);
void MultiCellSpriteSystem_Remove(MultiCellSpriteSystem *system, MultiCellSprite *multiCellSprite);
void MultiCellSpriteSystem_EnableOrtho(MultiCellSpriteSystem *system);
void MultiCellSpriteSystem_DisableOrtho(MultiCellSpriteSystem *system);
// The archive of the sprites' files, which MultiCellSpriteSystem_OpenArc opens and MultiCellSpriteSystem_CloseArc
// closes, and the task manager that runs the sprites' fades, which an app clears while it adds sprites
void MultiCellSpriteSystem_OpenArc(MultiCellSpriteSystem *system, u32 arcId);
void MultiCellSpriteSystem_CloseArc(MultiCellSpriteSystem *system);
void MultiCellSpriteSystem_SetTCBManager(MultiCellSpriteSystem *system, TCBManager *tcbManager);
void MultiCellSpriteSystem_SetLoadCallback(MultiCellSpriteSystem *system, MultiCellSpriteLoadCallback callback,
                                           u32 work);
void MultiCellSprite_Reload(MultiCellSpriteSystem *system, MultiCellSprite *multiCellSprite,
                            const MultiCellSpriteLoadInfo *info);
// Where the sprites' character and palette data go: each sprite's is at these offsets plus 0x4000 and 0x20 bytes per
// slot
void MultiCellSpriteSystem_SetTexBase(MultiCellSpriteSystem *system, u32 characterOffset);
void MultiCellSpriteSystem_SetPlttBase(MultiCellSpriteSystem *system, u32 paletteOffset);
void MultiCellSpriteSystem_SetOffsetScale(MultiCellSpriteSystem *system, u32 offset);

void MultiCellSprite_GetPosition(MultiCellSprite *multiCellSprite, VecFx32 *position);
void MultiCellSprite_SetPosition(MultiCellSprite *multiCellSprite, VecFx32 *position);
void MultiCellSprite_SetScale(MultiCellSprite *multiCellSprite, VecFx32 *scale);
void MultiCellSprite_SetScaleOffset(MultiCellSprite *multiCellSprite, VecFx32 *offset);
void MultiCellSprite_SetShadowScale(MultiCellSprite *multiCellSprite, VecFx32 *scale);
void MultiCellSprite_SetShadowRotX(MultiCellSprite *multiCellSprite, u16 rotation);
void MultiCellSprite_SetShadowOffset(MultiCellSprite *multiCellSprite, VecFx32 *offset);
void MultiCellSprite_EnableFlipV(MultiCellSprite *multiCellSprite);
void MultiCellSprite_DisableFlipV(MultiCellSprite *multiCellSprite);
void MultiCellSprite_PauseAnimation(MultiCellSprite *multiCellSprite);
void MultiCellSprite_ResumeAnimation(MultiCellSprite *multiCellSprite);
void MultiCellSprite_Hide(MultiCellSprite *multiCellSprite);
void MultiCellSprite_Show(MultiCellSprite *multiCellSprite);
// Sets the callback that runs when the sprite's animation reaches its last frame
void MultiCellSprite_SetAnimationEndCallback(MultiCellSprite *multiCellSprite, u32 param,
                                             MultiCellSpriteAnimationCallback callback, u32 unused);
// Alpha from 0 to 31
void MultiCellSprite_SetAlpha(MultiCellSprite *multiCellSprite, u8 alpha);
void MultiCellSprite_SetAnimation(MultiCellSprite *multiCellSprite, u32 animation);
void MultiCellSprite_RestartAnimation(MultiCellSprite *multiCellSprite);
// Alpha from 0 to 31
u8 MultiCellSprite_GetAlpha(MultiCellSprite *multiCellSprite);
// Fades the palette between two levels of a color, and whether the fade is running
void MultiCellSprite_StartFade(MultiCellSprite *multiCellSprite, u8 startLevel, u8 endLevel, s32 wait, u32 color);
BOOL MultiCellSprite_IsFading(MultiCellSprite *multiCellSprite);
void MultiCellSprite_SetNoShadow(MultiCellSprite *multiCellSprite, u32 noShadow);
void MultiCellSprite_SetShadowAlpha(MultiCellSprite *multiCellSprite, u32 alpha);
void MultiCellSprite_SetPositionOffset(MultiCellSprite *multiCellSprite, VecFx32 *offset);
u16 MultiCellSprite_GetHeight(MultiCellSprite *multiCellSprite);
u16 MultiCellSprite_GetWidth(MultiCellSprite *multiCellSprite);
s16 MultiCellSprite_GetOffsetX(MultiCellSprite *multiCellSprite);
s16 MultiCellSprite_GetOffsetY(MultiCellSprite *multiCellSprite);
// The sprite's multi-cell animation, whose animation controller NNS_G2dSetAnimCtrlCallBackFunctor takes
NNSG2dMultiCellAnimation *MultiCellSprite_GetMultiCellAnimation(MultiCellSprite *multiCellSprite);
void MultiCellSprite_SetLoopAnimation(MultiCellSprite *multiCellSprite);
// Called as a sprite's animation ends
void MultiCellSprite_RequestRestart(MultiCellSprite *multiCellSprite);

// More of a sprite's state, which the battle view's sprites use
void MultiCellSprite_EnableOrtho(MultiCellSprite *multiCellSprite);
void MultiCellSprite_DisableOrtho(MultiCellSprite *multiCellSprite);
void MultiCellSprite_GetPositionOffset(MultiCellSprite *multiCellSprite, VecFx32 *out);
void MultiCellSprite_GetScale(MultiCellSprite *multiCellSprite, VecFx32 *out);
void MultiCellSprite_GetScaleOffset(MultiCellSprite *multiCellSprite, VecFx32 *out);
void MultiCellSprite_GetRotation(MultiCellSprite *multiCellSprite, VecFx32 *out);
void MultiCellSprite_SetRotation(MultiCellSprite *multiCellSprite, const VecFx32 *in);
void MultiCellSprite_GetShadowScaleOffset(MultiCellSprite *multiCellSprite, VecFx32 *out);
void MultiCellSprite_SetShadowScaleOffset(MultiCellSprite *multiCellSprite, VecFx32 *in);
void MultiCellSprite_SetShadowRotZ(MultiCellSprite *multiCellSprite, u16 value);
void MultiCellSprite_ToggleFlipV(MultiCellSprite *multiCellSprite);
BOOL MultiCellSprite_IsPaused(MultiCellSprite *multiCellSprite);
void MultiCellSprite_FreezeAnimation(MultiCellSprite *multiCellSprite);
void MultiCellSprite_UnfreezeAnimation(MultiCellSprite *multiCellSprite);
BOOL MultiCellSprite_IsHidden(MultiCellSprite *multiCellSprite);
void MultiCellSprite_ToggleHidden(MultiCellSprite *multiCellSprite);
u16 MultiCellSprite_GetAnimationCount(MultiCellSprite *multiCellSprite);
u8 MultiCellSprite_GetIdleNodeCount(MultiCellSprite *multiCellSprite);
u16 MultiCellSprite_GetIdleNode(MultiCellSprite *multiCellSprite, u8 index);
u8 MultiCellSpriteSystem_GetStopCellFlags(MultiCellSprite *multiCellSprite);
void MultiCellSprite_TraverseNodes(MultiCellSprite *multiCellSprite, u32 param,
                                   BOOL (*func)(u32 param, const NNSG2dMultiCellHierarchyData *node,
                                                NNSG2dCellAnimation *cellAnim, u16 nodeIdx));
u8 MultiCellSprite_GetMosaic(MultiCellSprite *multiCellSprite);
void MultiCellSprite_SetMosaic(MultiCellSpriteSystem *system, MultiCellSprite *multiCellSprite, int level);
void MultiCellSprite_SetAnimSpeed(MultiCellSprite *multiCellSprite, fx32 speed);
u16 MultiCellSprite_GetSequenceCount(MultiCellSprite *multiCellSprite);
void MultiCellSprite_BlendPalette(MultiCellSpriteSystem *system, MultiCellSprite *multiCellSprite, u8 evy, u32 color);
void MultiCellSprite_ResetPalette(MultiCellSpriteSystem *system, MultiCellSprite *multiCellSprite);
void MultiCellSprite_SetReverse(MultiCellSprite *multiCellSprite, BOOL flag);
void MultiCellSpriteSystem_SetCellDepth(MultiCellSpriteSystem *system, u32 value);
void MultiCellSpriteSystem_SetOrthoNear(MultiCellSpriteSystem *system, BOOL flag);
// The rest is mcss_tool.c's, which fills in the files of a Pokémon's or a trainer's sprite

// The files of a Pokémon's sprite, with dir and egg as GetPokemonPaletteDataNumber takes them
void SetupPokemonLoaderFSTool(u32 species, u32 form, u32 sex, BOOL rare, BOOL egg, MultiCellSpriteLoadInfo *info,
                              u32 dir);
// The files of a trainer's sprite, from the front or the back
void GetTrainerSpriteResourceIDs(u32 trainerType, MultiCellSpriteLoadInfo *info, BOOL back);
// Draws a Spinda's spots for its personality on the next sprite added
void MultiCellSpriteSystem_SetSpindaLoadCallback(MultiCellSpriteSystem *system, u32 personality);
// Draws a Spinda's spots for its personality on a sprite's characters
void MultiCellSprite_DrawSpindaSpots(void *chars, u32 personality);
// Adds the sprite of a party Pokémon
MultiCellSprite *MultiCellSpriteSystem_AddPartyPkm(MultiCellSpriteSystem *system, PartyPkm *pkm, u32 dir, fx32 x,
                                                   fx32 y, fx32 z);

// SetupPokemonLoaderByBoxData for a party Pokémon
void SetupPokemonLoaderByPartyPkm(PartyPkm *pkm, MultiCellSpriteLoadInfo *info, u32 dir);

#endif // POKEBW2_PML_PML_MULTI_CELL_SPRITE_H
