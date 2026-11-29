#ifndef POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_EVENT_WORLD_TRADE_H
#define POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_EVENT_WORLD_TRADE_H

// The Global Trade Station, started by the NetConnectGTS script command

#include "types.h"
#include "struct_decls.h"

typedef struct {
    Field *field;
    u32 unused;
} EventWorldTradeArgs;

GameEvent *EventWorldTrade_Create(GameSystem *gsys, Field *field, u32 unused);
GameEvent *EventWorldTrade_CreateFromArgs(GameSystem *gsys, void *args);

#endif // POKEBW2_COMMUNICATION_WORLD_TRADE_WORLD_TRADE_EVENT_WORLD_TRADE_H
