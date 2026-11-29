#ifndef POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_EVENT_WIFI_BATTLE_MATCH_H
#define POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_EVENT_WIFI_BATTLE_MATCH_H

// Wi-Fi battles, started by the NetConnectWiFiBattle script command

#include "types.h"
#include "struct_decls.h"

typedef struct {
    Field *field;
    u32 startFrom;
    u32 teamSource;
    u32 battleType;
} EventWifiBattleMatchArgs;

GameEvent *EventWifiBattleMatch_Create(GameSystem *gsys, Field *field, u32 startFrom, u32 teamSource, u32 battleType);
GameEvent *EventWifiBattleMatch_CreateFromArgs(GameSystem *gsys, void *args);

#endif // POKEBW2_WIFI_BATTLE_MATCH_BATTLE_MATCH_EVENT_WIFI_BATTLE_MATCH_H
