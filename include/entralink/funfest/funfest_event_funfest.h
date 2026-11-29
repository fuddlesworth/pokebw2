#ifndef POKEBW2_ENTRALINK_FUNFEST_FUNFEST_EVENT_FUNFEST_H
#define POKEBW2_ENTRALINK_FUNFEST_FUNFEST_EVENT_FUNFEST_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "struct_decls.h"
#include "system/system_link_festival.h"

// Overlay 157: the field's events for a Funfest mission starting, ending and being shown. The file's name is a guess;
// the ROM has no string for it.

#define OVERLAY_FUNFEST_MISSION OVERLAY_ID(157)

// What the start, the message and the mission's window are given, built by ov033's event_funfest_mission.c
struct FunfestMissionEventArgs {
    FunfestMissionConfig config;
    // Nonzero when the player joins another's mission, 0 when the player hosts it
    u32 joined;
    // Which message EventFunfestMissionMessage_Create shows, from message 4
    u32 messageType;
};

// GameEventProviders. args is a FunfestMissionEventArgs for the start, the message and the mission's window
GameEvent *EventFunfestMissionStart_Create(GameSystem *gsys, void *args);
GameEvent *EventFunfestMissionMessage_Create(GameSystem *gsys, void *args);
// args is the field
GameEvent *EventFunfestMissionMenu_Create(GameSystem *gsys, void *args);
GameEvent *EventFunfestMissionInfo_Create(GameSystem *gsys, void *args);
GameEvent *EventFunfestMissionRetire_Create(GameSystem *gsys, void *args);
GameEvent *EventFunfestMissionDisconnect_Create(GameSystem *gsys, void *args);

#endif // POKEBW2_ENTRALINK_FUNFEST_FUNFEST_EVENT_FUNFEST_H
