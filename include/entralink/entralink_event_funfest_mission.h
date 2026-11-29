#ifndef POKEBW2_ENTRALINK_ENTRALINK_EVENT_FUNFEST_MISSION_H
#define POKEBW2_ENTRALINK_ENTRALINK_EVENT_FUNFEST_MISSION_H

#include "system/system_game_event.h"

GameEvent *EventFunfestMission_Create(GameSystem *gsys);
GameEventReturnCode EventFunfestMission_Callback(GameEvent *event, u32 *state, void *data);

#endif // POKEBW2_ENTRALINK_ENTRALINK_EVENT_FUNFEST_MISSION_H
