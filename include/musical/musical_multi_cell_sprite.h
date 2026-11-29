#ifndef POKEBW2_MUSICAL_MUSICAL_MULTI_CELL_SPRITE_H
#define POKEBW2_MUSICAL_MUSICAL_MULTI_CELL_SPRITE_H

// Overlay 209's musical_mcss.c: the musical's own copy of MULTI_CELL_SPRITE (pml/pml_multi_cell_sprite.h), which draws
// the Pokémon's multi-cell sprites as 3D quads and reports the cells that mark where props go. Its sprites' files come
// from the older layout of the Pokémon graphics archive, which its copy of pokegra.c's file functions computes

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "pml/pml_multi_cell_sprite.h"
#include "struct_decls.h"

// The marker cells: two of kinds 4 and 5, and one for each prop position from kind 7
enum {
    MUSICAL_POKEMON_DRAW_CELL_MARK4 = 4,
    MUSICAL_POKEMON_DRAW_CELL_MARK5,
    MUSICAL_POKEMON_DRAW_CELL_EQUIP = 7,
};

// Where a marker cell of a sprite was drawn this frame, as a draw callback gets it
typedef struct {
    // The sprite's position, y up
    VecFx32 pos;
    // The cell's offset from it, scaled, and its depth
    VecFx32 offset;
    VecFx32 scale;
    // The sprite's center of rotation
    VecFx32 center;
    u16 rotation;
    // The cell's rotation, its own plus the multi-cell's
    u16 cellRotation;
} MusicalMultiCellSpriteCellInfo;

// Called for each marker cell of a sprite as it is drawn, with the cell's kind and the work given to
// MusicalMultiCellSprite_Add
typedef void (*MusicalMultiCellSpriteCellCallback)(u32 kind, MusicalMultiCellSpriteCellInfo *info, void *work);

MusicalMultiCellSpriteSystem *MusicalMultiCellSprite_InitSystem(u32 count, HeapID heapId);
void MusicalMultiCellSprite_TermSystem(MusicalMultiCellSpriteSystem *sys);
void MusicalMultiCellSprite_UpdateSystem(MusicalMultiCellSpriteSystem *sys);
void MusicalMultiCellSprite_DrawSystem(MusicalMultiCellSpriteSystem *sys, MusicalMultiCellSpriteCellCallback callback);
MusicalMultiCellSprite *MusicalMultiCellSprite_Add(MusicalMultiCellSpriteSystem *sys, fx32 x, fx32 y, fx32 z,
                                                   MultiCellSpriteLoadInfo *info, void *work, BOOL loadAtVBlank);
void MusicalMultiCellSprite_Del(MusicalMultiCellSpriteSystem *sys, MusicalMultiCellSprite *multiCellSprite);
// Draws the sprites with an orthographic projection of their own
void MusicalMultiCellSprite_SetOrthoMode(MusicalMultiCellSpriteSystem *sys);
// Where the sprites' characters and palettes go in texture VRAM
void MusicalMultiCellSprite_SetTexBase(MusicalMultiCellSpriteSystem *sys, u32 base);
void MusicalMultiCellSprite_SetPlttBase(MusicalMultiCellSpriteSystem *sys, u32 base);
void MusicalMultiCellSprite_SetPosition(MusicalMultiCellSprite *multiCellSprite, VecFx32 *pos);
void MusicalMultiCellSprite_SetScale(MusicalMultiCellSprite *multiCellSprite, VecFx32 *scale);
void MusicalMultiCellSprite_SetRotation(MusicalMultiCellSprite *multiCellSprite, u16 rotation);
void MusicalMultiCellSprite_SetFlip(MusicalMultiCellSprite *multiCellSprite);
void MusicalMultiCellSprite_ResetFlip(MusicalMultiCellSprite *multiCellSprite);
void MusicalMultiCellSprite_StopAnim(MusicalMultiCellSprite *multiCellSprite);
void MusicalMultiCellSprite_StartAnim(MusicalMultiCellSprite *multiCellSprite);
void MusicalMultiCellSprite_ChangeAnim(MusicalMultiCellSprite *multiCellSprite, u16 anim);
BOOL MusicalMultiCellSprite_IsHidden(MusicalMultiCellSprite *multiCellSprite);
void MusicalMultiCellSprite_Hide(MusicalMultiCellSprite *multiCellSprite);
void MusicalMultiCellSprite_Show(MusicalMultiCellSprite *multiCellSprite);
// Gives dst src's position, scale, flags and the rest of its placing
void MusicalMultiCellSprite_CopyState(MusicalMultiCellSprite *src, MusicalMultiCellSprite *dst);

// The files of a Pokémon's sprite in the musical's archive, as pokegra.c's GetPokemon*DataNo
u32 MusicalMultiCellSprite_GetCharacterDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir,
                                                  BOOL egg);
u32 MusicalMultiCellSprite_GetPaletteDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir,
                                                BOOL egg);
u32 MusicalMultiCellSprite_GetCellsDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir, BOOL egg);
u32 MusicalMultiCellSprite_GetCellAnimDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir,
                                                 BOOL egg);
u32 MusicalMultiCellSprite_GetMultiCellsDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir,
                                                   BOOL egg);
u32 MusicalMultiCellSprite_GetMultiCellAnimDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir,
                                                      BOOL egg);
u32 MusicalMultiCellSprite_GetBinFileDataNumber(u32 arcId, u32 species, u32 form, u32 sex, BOOL rare, u32 dir,
                                                BOOL egg);

#endif // POKEBW2_MUSICAL_MUSICAL_MULTI_CELL_SPRITE_H
