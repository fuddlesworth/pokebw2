#ifndef POKEBW2_APP_POKEMON_SELECT_POKEMON_SELECT_H
#define POKEBW2_APP_POKEMON_SELECT_POKEMON_SELECT_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// The choice of a starter Pokémon, overlay 316 (psel.c)
#define OVERLAY_POKEMON_SELECT OVERLAY_ID(316)

// The screen's heap. Our name, not swan's
#define HEAPID_POKEMON_SELECT 0x87

// What the screen is called with. It writes the chosen Pokémon to *result: 0 for Snivy, 1 for Tepig and 2 for
// Oshawott, and to choice as well
typedef struct {
    u16 *result;
    s32 choice;
} PokemonSelectParam;

extern const GameProcFunctions PokemonSelectProcFunctions;

#endif // POKEBW2_APP_POKEMON_SELECT_POKEMON_SELECT_H
