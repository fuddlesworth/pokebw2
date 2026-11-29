#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_SUBSCREEN_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_SUBSCREEN_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "struct_decls.h"

// The Pokémon World Tournament's touch screen (FIELD_SUBSCREEN_ID_PWT), overlay 81, named after the ROM's
// "wbt_subscreen.c". Overlay 36's field subscreen table calls these
#define OVERLAY_WORLD_TOURNAMENT_SUBSCREEN OVERLAY_ID(81)

typedef struct WorldTournamentSubscreen WorldTournamentSubscreen;

// The first two arguments are unused
WorldTournamentSubscreen *WorldTournamentSubscreen_Create(CGearSettings *saveData, FieldSubscreen *subscreen,
                                                          GameSystem *gsys);
void WorldTournamentSubscreen_Update(WorldTournamentSubscreen *work);
void WorldTournamentSubscreen_Draw(WorldTournamentSubscreen *work);
void WorldTournamentSubscreen_Free(WorldTournamentSubscreen *work);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_SUBSCREEN_H
