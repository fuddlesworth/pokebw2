#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_EVENT_WORLD_TOURNAMENT_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_EVENT_WORLD_TOURNAMENT_H

#include "types.h"
#include "struct_decls.h"

// The Pokémon World Tournament's events, overlay 22 (event_wbt.c, a descriptive name), which its script plugins start
// through GameEvent_CreateOverlayDelegate

// Picks the Pokémon to enter the tournament with on the party screen, for the WorldTournamentSystem
GameEvent *EventWorldTournamentPokemonSelect_Create(GameSystem *gsys, void *args);
// Shows the tournament's Trainers from a WorldTournamentSetup on overlay 320's screen, then frees it
GameEvent *EventWorldTournamentList_Create(GameSystem *gsys, void *args);
// The battle of the WorldTournamentSystem's current round
GameEvent *EventWorldTournamentBattle_Create(GameSystem *gsys, void *args);
// Runs overlay 326's records screen with a WorldTournamentOv326Param, then frees it
GameEvent *EventWorldTournamentWinRecord_Create(GameSystem *gsys, void *args);
// Runs overlay 326's downloaded tournaments with a WorldTournamentOv326Param2, then frees it
GameEvent *EventWorldTournamentDownloadNet_Create(GameSystem *gsys, void *args);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_EVENT_WORLD_TOURNAMENT_H
