#ifndef POKEBW2_FIELD_EFFECT_EFFECT_ENCOUNTER_EFFECT_H
#define POKEBW2_FIELD_EFFECT_EFFECT_ENCOUNTER_EFFECT_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// Overlay 150 runs the encounter effects that split the screen into a grid of cells, which overlays 152 to 154 set
// up. Overlay 148 runs the event around such an effect

// A cell of the screen, 0x40 bytes
struct EncounterEffectCell {
    VecFx32 pos;
    u8 padding0c[0xc];
    u32 unk18;
    s32 offset;
    // The turn around the z axis
    u32 angleZ;
    // Added to pos.x each frame
    fx32 speed;
    u8 padding28[0x8];
    s32 frame;
    BOOL visible;
    BOOL done;
    // Called for each visible cell, until it returns TRUE
    BOOL (*update)(EncounterEffectCell *cell);
};

struct EncounterEffectGrid {
    EncounterEffectCell cells[192];
    // For the grid's update function
    s32 work[2];
    u16 columns;
    u16 rows;
    // The effect's own work: encounter_effect_spread.c keeps its EncounterEffectSpread here
    u8 effectWork[0x64];
    void (*update)(EncounterEffectGrid *grid);
    // The fade at the end, and the clear color behind the cells, both white or both black
    u32 fadeMode;
    u32 clearColor;
};

struct EncounterEffectGridParam {
    // The size of a cell, in tiles
    u32 cellWidth;
    u32 cellHeight;
    void (*init)(EncounterEffectGrid *grid);
    void (*update)(EncounterEffectGrid *grid);
    BOOL (*cellUpdate)(EncounterEffectCell *cell);
};

#define ENCOUNTER_EFFECT_COUNT 38

typedef GameEvent *(*EncounterEffectCreateFunction)(GameSystem *gsys, Field *field, u32 param);

// What it takes to run an effect
typedef struct {
    EncounterEffectCreateFunction create;
    void (*render)(EncounterEffect *effect);
    // The overlay with the effect's code, or -1 for none
    s32 overlay;
    u32 param;
    // The smallest part of the heap that is free for the effect to run
    u32 heapSize;
} EncounterEffectInfo;

// Every encounter effect, by its ID, which EncounterEffect_StartEvent runs
extern const EncounterEffectInfo ENCOUNTER_EFFECT_CONTROLLERS[ENCOUNTER_EFFECT_COUNT];

void EncounterEffect_LoadCaptureGridSubOvls(EncounterEffect *effect);
// Loads overlay 148 alone, for the effects that draw the captured screen themselves
void EncounterEffect_LoadCaptureSubOvl(EncounterEffect *effect);
void *EncounterEffect_AllocWorkArea(EncounterEffect *effect, u32 size, HeapID heapId);
void *EncounterEffect_GetWorkArea(EncounterEffect *effect);
void *EncounterEffect_GetEventData(EncounterEffect *effect);
Field3DCutin *Field_Get3DCi(Field *field);
void EncounterEffect_CallRenderFunction(EncounterEffect *effect);
GameEvent *EventFieldEffect_CreatePokemonSprite(GameSystem *gsys, Field3DCutin *ci, u8 partySlot);
GameEvent *EventFieldEffect_CreateAlderFly(GameSystem *gsys, Field3DCutin *ci, u32 actorId);
// The event of an effect: init makes the effect's event, and render draws it
GameEvent *EncounterEffectCapture_CreateFlashEvent(GameSystem *gsys, const VecFx32 *pos,
                                                   GameEvent *(*init)(GameSystem *gsys),
                                                   void (*render)(EncounterEffectGrid *grid));
void EncounterEffectCapture_Draw(EncounterEffectCaptureWork *work);
GameEvent *EncounterEffectGrid_CreateEvent(GameSystem *gsys, const EncounterEffectGridParam *param, u32 mode);
// Clears the screen to the grid's color, then draws the effect with overlay 148
void EncounterEffectGrid_ClearAndDraw(EncounterEffect *effect);
void EncounterEffectGrid_Draw(EncounterEffectGrid *grid);

GameEvent *EncounterEffectCells_Create(GameSystem *gsys, Field *field);
GameEvent *EncounterEffectCells_CreateGridEvent(GameSystem *gsys);
void EncounterEffectCells_Update(EncounterEffectGrid *grid);
BOOL EncounterEffectCells_UpdateCell(EncounterEffectCell *cell);

GameEvent *EncounterEffectColumns_Create(GameSystem *gsys, Field *field);
GameEvent *EncounterEffectColumns_CreateGridEvent(GameSystem *gsys);
void EncounterEffectColumns_Update(EncounterEffectGrid *grid);
BOOL EncounterEffectColumns_UpdateCell(EncounterEffectCell *cell);
EncounterEffect *EncounterEffect_Create(HeapID heapId, Field *field);
void EncounterEffect_Free(EncounterEffect *encounterEffect);

#endif // POKEBW2_FIELD_EFFECT_EFFECT_ENCOUNTER_EFFECT_H
