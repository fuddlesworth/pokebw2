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
} MusPokeDrawEquipPos;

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
    MUSICAL_POKEMON_DRAW_EQUIP_MAX = 9,
} MusicalPokemonDrawEquipNumber;

// A Pokémon being drawn
typedef struct {
    BOOL active;
    // Whether it shows its front rather than its back
    BOOL isFront;
    MusicalMcss *mcss;
    MusicalMcss *front;
    // NULL when it has no back
    MusicalMcss *back;
    MusPokeDrawEquipPos equips[MUSICAL_POKEMON_DRAW_EQUIP_MAX];
    // The offsets of its marker cells of kinds 4 and 5, and whether they were drawn
    VecFx32 markPosition4;
    VecFx32 markPosition5;
    BOOL markValid4;
    BOOL markValid5;
} MusPokeDraw;

struct MusPokeDrawSys {
    HeapID heapId;
    MusicalMcssSys *mcssSys;
    MusPokeDraw pokes[8];
};

MusPokeDrawSys *MusPokeDraw_InitSystem(HeapID heapId);
void MusPokeDraw_TermSystem(MusPokeDrawSys *sys);
void MusPokeDraw_UpdateSystem(MusPokeDrawSys *sys);
void MusPokeDraw_DrawSystem(MusPokeDrawSys *sys);
// Adds a Pokémon, and its back as well when withBack is set
MusPokeDraw *MusPokeDraw_AddPoke(MusPokeDrawSys *sys, MusicalPoke *musicalPokemon, BOOL withBack);
void MusPokeDraw_DelPoke(MusPokeDrawSys *sys, MusPokeDraw *poke);
void MusPokeDraw_SetPosition(MusPokeDraw *poke, VecFx32 *pos);
void MusicalPokemonDraw_SetScale(MusPokeDraw *poke, VecFx32 *scale);
void MusicalPokemonDraw_SetRotation(MusPokeDraw *poke, u16 rotation);
void MusicalPokemonDraw_SetVisible(MusPokeDraw *poke, BOOL visible);
BOOL MusicalPokemonDraw_IsVisible(MusPokeDraw *poke);
void MusicalPokemonDraw_StartAnim(MusPokeDraw *poke);
void MusicalPokemonDraw_StopAnim(MusPokeDraw *poke);
void MusicalPokemonDraw_ChangeAnim(MusPokeDraw *poke, u16 anime);
// Turns the Pokémon around, to its back or its front
void MusicalPokemonDraw_TurnAround(MusPokeDraw *poke);
void MusicalPokemonDraw_SetFront(MusPokeDraw *poke, BOOL front);
void MusicalPokemonDraw_SetFlip(MusPokeDraw *poke, BOOL flip);
void MusPokeDraw_SetTexBase(MusPokeDrawSys *sys, u32 base);
void MusPokeDraw_SetPlttBase(MusPokeDrawSys *sys, u32 base);
MusPokeDrawEquipPos *MusPokeDraw_GetEquipPos(MusPokeDraw *poke, int pos);
VecFx32 *MusPokeDraw_GetMarkPos4(MusPokeDraw *poke);
VecFx32 *MusicalPokemonDraw_GetMarkPosition5(MusPokeDraw *poke);

#endif // POKEBW2_MUSICAL_MUSICAL_POKEMON_DRAW_H
