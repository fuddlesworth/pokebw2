#ifndef POKEBW2_FIELD_EVENT_EVENT_MAKE_H
#define POKEBW2_FIELD_EVENT_EVENT_MAKE_H

// eventMakeFunction name from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0).

#include "types.h"
#include "battle/battle_proc.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// The event that runs overlay 10's battle proc
struct EventMakeArgs {
    BattleSetup *setup;
    BattlePlayers *players;
    // Set, the battle proc marks a network error shown when it ends
    u32 markNetErrorShown;
};

typedef struct {
    GameSystem *gsys;
    BattleSetup *setup;
    BattlePlayers *players;
    u32 markNetErrorShown;
    BattleParam param;
} EventMakeWork;

GameEvent *EventMake_Create(GameSystem *gsys, BattleSetup *setup, BattlePlayers *players, u32 markNetErrorShown);
GameEventReturnCode EventMake_Callback(GameEvent *event, u32 *state, void *data);
// A GameEventProvider, for GameEvent_CreateOverlayDelegate
GameEvent *eventMakeFunction(GameSystem *gsys, void *data);

#endif // POKEBW2_FIELD_EVENT_EVENT_MAKE_H
