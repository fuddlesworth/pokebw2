#ifndef POKEBW2_MUSICAL_MUSICAL_POKEMON_DRAW_H
#define POKEBW2_MUSICAL_MUSICAL_POKEMON_DRAW_H

// Overlay 209's mus_poke_draw.c: draws the musical's Pokémon with musical_mcss.c, and keeps where each sprite's marker
// cells were drawn, which is where its props go. The dressing room (overlay 208) and the stage share it

#include "types.h"
#include "gfl/heap/heap.h"
#include "musical/musical_event.h"
#include "musical/musical_multi_cell_sprite.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// Where a prop goes on a Pokémon, from the marker cell of its position
typedef struct {
    // Whether the cell was drawn
    BOOL valid;
    MusicalMultiCellSpriteCellInfo info;
} MusicalPokemonDrawEquipPosition;

// A prop position on a Pokémon, one for each marker cell from kind MUSICAL_POKEMON_DRAW_CELL_EQUIP
typedef enum {
    MUSICAL_POKEMON_DRAW_EQUIP_EAR = 0,
    MUSICAL_POKEMON_DRAW_EQUIP_EAR_2 = 1,
    MUSICAL_POKEMON_DRAW_EQUIP_HEAD = 2,
    MUSICAL_POKEMON_DRAW_EQUIP_FACE = 3,
    MUSICAL_POKEMON_DRAW_EQUIP_FACE_2 = 4,
    MUSICAL_POKEMON_DRAW_EQUIP_BODY = 5,
    MUSICAL_POKEMON_DRAW_EQUIP_WAIST = 6,
    // The props held in each hand
    MUSICAL_POKEMON_DRAW_EQUIP_HAND_R = 7,
    MUSICAL_POKEMON_DRAW_EQUIP_HAND_L = 8,
    MUSICAL_POKEMON_DRAW_EQUIP_COUNT = 9,
} MusicalPokemonDrawEquipNumber;

// A Pokémon being drawn
typedef struct {
    BOOL active;
    // Whether it shows its front rather than its back
    BOOL isFront;
    MusicalMultiCellSprite *multiCellSprite;
    MusicalMultiCellSprite *front;
    // NULL when it has no back
    MusicalMultiCellSprite *back;
    MusicalPokemonDrawEquipPosition equips[MUSICAL_POKEMON_DRAW_EQUIP_COUNT];
    // The offsets of its marker cells of kinds 4 and 5, and whether they were drawn
    VecFx32 markPosition4;
    VecFx32 markPosition5;
    BOOL markValid4;
    BOOL markValid5;
} MusicalPokemonDraw;

struct MusicalPokemonDrawSystem {
    HeapID heapId;
    MusicalMultiCellSpriteSystem *multiCellSpriteSystem;
    MusicalPokemonDraw pokes[8];
};

MusicalPokemonDrawSystem *MusicalPokemonDraw_InitSystem(HeapID heapId);
void MusicalPokemonDraw_TermSystem(MusicalPokemonDrawSystem *sys);
void MusicalPokemonDraw_UpdateSystem(MusicalPokemonDrawSystem *sys);
void MusicalPokemonDraw_DrawSystem(MusicalPokemonDrawSystem *sys);
// Adds a Pokémon, and its back as well when withBack is set
MusicalPokemonDraw *MusicalPokemonDraw_AddPokemon(MusicalPokemonDrawSystem *sys, MusicalPokemon *musicalPokemon,
                                                  BOOL withBack);
void MusicalPokemonDraw_DelPokemon(MusicalPokemonDrawSystem *sys, MusicalPokemonDraw *pokemon);
void MusicalPokemonDraw_SetPosition(MusicalPokemonDraw *pokemon, VecFx32 *pos);
void MusicalPokemonDraw_SetScale(MusicalPokemonDraw *pokemon, VecFx32 *scale);
void MusicalPokemonDraw_SetRotation(MusicalPokemonDraw *pokemon, u16 rotation);
void MusicalPokemonDraw_SetVisible(MusicalPokemonDraw *pokemon, BOOL visible);
BOOL MusicalPokemonDraw_IsVisible(MusicalPokemonDraw *pokemon);
void MusicalPokemonDraw_StartAnim(MusicalPokemonDraw *pokemon);
void MusicalPokemonDraw_StopAnim(MusicalPokemonDraw *pokemon);
void MusicalPokemonDraw_ChangeAnim(MusicalPokemonDraw *pokemon, u16 anim);
// Turns the Pokémon around, to its back or its front
void MusicalPokemonDraw_TurnAround(MusicalPokemonDraw *pokemon);
void MusicalPokemonDraw_SetFront(MusicalPokemonDraw *pokemon, BOOL front);
void MusicalPokemonDraw_SetFlip(MusicalPokemonDraw *pokemon, BOOL flip);
void MusicalPokemonDraw_SetTexBase(MusicalPokemonDrawSystem *sys, u32 base);
void MusicalPokemonDraw_SetPlttBase(MusicalPokemonDrawSystem *sys, u32 base);
MusicalPokemonDrawEquipPosition *MusicalPokemonDraw_GetEquipPosition(MusicalPokemonDraw *pokemon, int pos);
VecFx32 *MusicalPokemonDraw_GetMarkPosition4(MusicalPokemonDraw *pokemon);
VecFx32 *MusicalPokemonDraw_GetMarkPosition5(MusicalPokemonDraw *pokemon);

#endif // POKEBW2_MUSICAL_MUSICAL_POKEMON_DRAW_H
