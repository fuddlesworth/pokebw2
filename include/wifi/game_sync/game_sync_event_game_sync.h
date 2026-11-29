#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_EVENT_GAME_SYNC_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_EVENT_GAME_SYNC_H

// Game Sync, started by the C-Gear

#include "types.h"
#include "struct_decls.h"

GameEvent *EventGameSync_Create(GameSystem *gsys);
GameEvent *EventGameSync_CreateFromArgs(GameSystem *gsys, void *args);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_EVENT_GAME_SYNC_H
