#ifndef POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_HOLLOW_H
#define POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_HOLLOW_H

#include "types.h"
#include "struct_decls.h"

// The Funfest missions of type 3 about the hidden hollows, overlay 26: ten of the twenty hollows are picked by the
// mission's seed, each with a person from the mission's table, and two of them are marked. Overlay 36's Funfest
// gimmick sets them up when such a mission starts, and it and overlay 73 (rival_select.c) check whether the mission
// is one. No string names the file; the name is a guess.

// How many of the festival's entries a hollow mission uses
#define FUNFEST_MISSION_HOLLOW_ENTRY_COUNT 10

// Picks the mission's hollows into the festival's entries (LinkFestival_GetMissionWork)
void FunfestMissionHollow_Setup(FunfestGimmick *gimmick);
// Whether the current mission is a hollow mission (target 5 with a person set)
BOOL FunfestMissionHollow_IsActive(FunfestGimmick *gimmick);

#endif // POKEBW2_ENTRALINK_FUNFEST_MISSION_FUNFEST_MISSION_HOLLOW_H
