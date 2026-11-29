#ifndef POKEBW2_FIELD_EVENT_EVENT_POKEMON_CENTER_H
#define POKEBW2_FIELD_EVENT_EVENT_POKEMON_CENTER_H

#include "types.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// Partial layout for the healing machine's animation state.
struct EventPokemonCenterHealData {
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

GameEvent *EventPokemonCenterHeal_Create(GameSystem *gsys, GameEvent *parent, u8 ballCount);
GameEventReturnCode EventPokemonCenterHeal_Callback(GameEvent *event, u32 *state, void *data);
void EventPokemonCenterHeal_Init(EventPokemonCenterHealData *work, GameSystem *gsys, u8 ballCount);
void EventPokemonCenterHeal_End(EventPokemonCenterHealData *work);
void EventPokemonCenterHeal_ChangeState(EventPokemonCenterHealData *work, u32 *state, u32 newState);
void EventPokemonCenterHeal_SpawnMonsBall(EventPokemonCenterHealData *work);
void EventPokemonCenterHeal_StartAnimations(EventPokemonCenterHealData *work);
void EventPokemonCenterHeal_PauseAnimation(EventPokemonCenterHealData *work);
BOOL EventPokemonCenterHeal_IsAnimationDone(EventPokemonCenterHealData *work);

#endif // POKEBW2_FIELD_EVENT_EVENT_POKEMON_CENTER_H
