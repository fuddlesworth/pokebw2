#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_POKEMON_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_POKEMON_H

// Overlay 209's sta_act_poke.c: the Pokémon on the stage, each a sprite of mus_poke_draw.c with its props of
// mus_item_draw.c and a shadow, and the props' effects when they are used

#include "types.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/heap/heap.h"
#include "musical/musical_event.h"
#include "musical/musical_item_draw.h"
#include "musical/musical_pokemon_draw.h"
#include "musical/musical_stage_effect.h"
#include "nitro/fx.h"
#include "struct_decls.h"

typedef void (*StagePokemonItemFunction)(StagePokemonSystem *sys, StagePokemon *pokemon);

// The effect of the prop being used
typedef struct {
    u16 timer;
    // The equip position of the prop
    u32 pos;
    StageEffect *effect;
    fx32 speed;
    u32 padding10;
} StagePokemonItemWork;

struct StagePokemon {
    BOOL active;
    // Whether the sprite needs its position, rotation and scale again
    BOOL update;
    BOOL isFront;
    // Whether its props are shown
    BOOL showItems;
    // The personal data's flags that keep it from bouncing and from turning around
    BOOL noBounce;
    BOOL noFlip;
    VecFx32 pos;
    VecFx32 scale;
    VecFx32 offset;
    // How far rotating moves the sprite
    VecFx32 rotOffset;
    u16 rotation;
    BOOL animating;
    // Frames until the sprite's second frame shows, and while it does
    u16 blinkTimer;
    // Whether it faces the other way
    BOOL flip;
    MusicalPokemonDraw *draw;
    u32 shadowActor;
    G3DResource *itemResource[9];
    MusicalItemDraw *items[9];
    MusicalPokemonEquip *equips[9];
    BOOL showItem[9];
    StagePokemonItemWork itemWork;
    StagePokemonItemFunction itemFunction;
};

struct StagePokemonSystem {
    HeapID heapId;
    // NULL in the photo
    StageActing *stage;
    BillboardActorScene *billboardActor;
    MusicalPokemonDrawSystem *pokemonDraw;
    MusicalItemDrawSystem *itemDraw;
    StagePokemon pokes[4];
    // How far the stage has scrolled, in pixels
    u16 scroll;
    u32 shadowMaterial;
    // How many props' effects are running, which play a sound until the last ends
    u8 effectCount;
};

StagePokemonSystem *StagePokemon_InitSystem(HeapID heapId, StageActing *stage, MusicalPokemonDrawSystem *pokemonDraw,
                                            MusicalItemDrawSystem *itemDraw, BillboardActorScene *billboardActor);
void StagePokemon_TermSystem(StagePokemonSystem *sys);
void StagePokemon_UpdateSystem(StagePokemonSystem *sys);
// Places the props, after the sprites are drawn and their marker cells known, and runs their effects
void StagePokemon_UpdateSystem_Item(StagePokemonSystem *sys);
void StagePokemon_DrawSystem(StagePokemonSystem *sys);
void StagePokemon_SetScrollOffset(StagePokemonSystem *sys, u16 scroll);
StagePokemon *StagePokemon_CreatePokemon(StagePokemonSystem *sys, MusicalPokemon *musicalPokemon);
void StagePokemon_DeletePokemon(StagePokemonSystem *sys, StagePokemon *pokemon);
// Starts the effect of the prop at an equip position
void StagePokemon_StartItemEffect(StagePokemonSystem *sys, StagePokemon *pokemon, u32 pos);
BOOL StagePokemon_IsItemEffect(StagePokemonSystem *sys, StagePokemon *pokemon);
void StagePokemon_GetPosition(StagePokemonSystem *sys, StagePokemon *pokemon, VecFx32 *pos);
void StagePokemon_SetPosition(StagePokemonSystem *sys, StagePokemon *pokemon, VecFx32 *pos);
void StagePokemon_SetRotate(StagePokemonSystem *sys, StagePokemon *pokemon, u16 rotation);
void StagePokemon_SetPositionOffset(StagePokemonSystem *sys, StagePokemon *pokemon, VecFx32 *offset);
void StagePokemon_StartAnim(StagePokemonSystem *sys, StagePokemon *pokemon);
void StagePokemon_StopAnim(StagePokemonSystem *sys, StagePokemon *pokemon);
void StagePokemon_ChangeAnim(StagePokemonSystem *sys, StagePokemon *pokemon, u8 anim);
void StagePokemon_SetShowFlag(StagePokemonSystem *sys, StagePokemon *pokemon, BOOL show);
BOOL StagePokemon_GetShowFlag(StagePokemonSystem *sys, StagePokemon *pokemon);
void StagePokemon_SetFlip(StagePokemonSystem *sys, StagePokemon *pokemon, BOOL flip);
void StagePokemon_SetFront(StagePokemonSystem *sys, StagePokemon *pokemon, BOOL front);
void StagePokemon_SetShowItem(StagePokemonSystem *sys, StagePokemon *pokemon, BOOL show);

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_POKEMON_H
