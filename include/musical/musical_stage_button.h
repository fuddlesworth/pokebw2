#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_BUTTON_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_BUTTON_H

// Overlay 209's sta_act_button.c: the touch screen's two buttons during a musical, one for each prop the player's
// Pokémon holds in its hands, which use the prop when touched

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "musical/musical_event.h"
#include "struct_decls.h"

// What StageButton.selected holds when no button was touched
#define STAGE_BUTTON_NONE 2

struct StageButton {
    HeapID heapId;
    StageActing *stage;
    MusicalPokemon *pokemon;
    // Whether the buttons can be touched
    BOOL active;
    // Whether a prop was touched and its use not yet started
    BOOL pressed;
    u32 selected;
    CellActorUnit *cellActorUnit;
    // The button's, the prop's and the touch effect's resources
    u32 palettes[3];
    u32 chars[3];
    u32 cellAnims[3];
    // Whether each hand's prop was used
    BOOL used[2];
    u16 itemIds[2];
    CellActor *buttons[2];
    CellActor *items[2];
    CellActor *effect;
};

StageButton *StageButton_InitSystem(HeapID heapId, StageActing *stage, MusicalPokemon *pokemon);
void StageButton_TermSystem(StageButton *sys);
void StageButton_UpdateSystem(StageButton *sys);
void StageButton_SetShowFlag(StageButton *sys, BOOL show);

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_BUTTON_H
