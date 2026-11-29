#ifndef POKEBW2_FIELD_EVENT_EVENT_POKEMON_CENTER_H
#define POKEBW2_FIELD_EVENT_EVENT_POKEMON_CENTER_H

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// Partial layout for the healing machine's animation state.
struct EventPokeCenHealData {
    u16 heapId;
    u16 pad02;
    Field *field;
    VecFx32 basePosition;
    u8 ballCount;
    u8 animationCount;
    u16 frameCounter;
    FieldPropSystem *propSystem;
    FieldPropHandle *ballHandles[6];
    FieldChunkPropHolder *centerProp;
};

GameEvent *EventPokemonCenHeal_Create(GameSystem *gsys, GameEvent *parent, u8 ballCount);
GameEventReturnCode EventPokemonCenHeal_Callback(GameEvent *event, u32 *state, void *data);
void EventPokemonCenHeal_Init(EventPokeCenHealData *work, GameSystem *gsys, u8 ballCount);
void EventPokemonCenHeal_End(EventPokeCenHealData *work);
void EventPokemonCenHeal_ChangeState(EventPokeCenHealData *work, u32 *state, u32 newState);
void EventPokemonCenHeal_SpawnMonsBall(EventPokeCenHealData *work);
void EventPokemonCenHeal_StartAnimations(EventPokeCenHealData *work);
void EventPokemonCenHeal_PauseAnimation(EventPokeCenHealData *work);
BOOL EventPokemonCenHeal_IsAnimationDone(EventPokeCenHealData *work);

#endif // POKEBW2_FIELD_EVENT_EVENT_POKEMON_CENTER_H
