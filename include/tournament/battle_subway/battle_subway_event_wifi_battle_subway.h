#ifndef POKEBW2_TOURNAMENT_BATTLE_SUBWAY_BATTLE_SUBWAY_EVENT_WIFI_BATTLE_SUBWAY_H
#define POKEBW2_TOURNAMENT_BATTLE_SUBWAY_BATTLE_SUBWAY_EVENT_WIFI_BATTLE_SUBWAY_H

// The Wi-Fi Battle Subway, started by a script command in overlay 50

#include "types.h"
#include "struct_decls.h"

typedef struct {
    u32 mode;
    u16 *result;
} EventWifiBSubwayArgs;

GameEvent *EventWifiBSubway_Create(GameSystem *gsys, u32 mode, u16 *result);
GameEvent *EventWifiBSubway_CreateFromArgs(GameSystem *gsys, void *args);

#endif // POKEBW2_TOURNAMENT_BATTLE_SUBWAY_BATTLE_SUBWAY_EVENT_WIFI_BATTLE_SUBWAY_H
