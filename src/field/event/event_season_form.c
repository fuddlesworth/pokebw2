// Deerling and Sawsbuck take the form of the season. TransformVsPokePartyBySeason is swan's name; the file's name is
// descriptive
#include "types.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/zone/zone_season.h"

void TransformVsPokePartyBySeason(GameData *gameData, PokeParty *party, u8 season) {
    PokeDexSave *pokedex = GameData_GetPokedex(gameData);
    int count;
    u32 deerlingForm;
    u32 sawsbuckForm;
    BOOL deerlingRegistered = FALSE;
    BOOL sawsbuckRegistered = FALSE;
    int i;
    PartyPkm *pkm;
    u32 species;
    u32 form;

    switch (season) {
    case SEASON_SPRING:
        deerlingForm = 0;
        sawsbuckForm = 0;
        break;
    case SEASON_SUMMER:
        deerlingForm = 1;
        sawsbuckForm = 1;
        break;
    case SEASON_AUTUMN:
        deerlingForm = 2;
        sawsbuckForm = 2;
        break;
    case SEASON_WINTER:
        deerlingForm = 3;
        sawsbuckForm = 3;
        break;
    default:
        deerlingForm = 0;
        sawsbuckForm = 0;
        break;
    }
    count = PokeParty_GetPkmCount(party);
    for (i = 0; i < count; i++) {
        pkm = PokeParty_GetPkm(party, i);
        species = PokeParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
        form = PokeParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
        if (species == SPECIES_DEERLING && form != deerlingForm) {
            PokeParty_ChangeForme(pkm, deerlingForm);
            if (!deerlingRegistered) {
                PokeDex_RegistPkm(pokedex, pkm);
                deerlingRegistered = TRUE;
            }
        } else if (species == SPECIES_SAWSBUCK && form != sawsbuckForm) {
            PokeParty_ChangeForme(pkm, sawsbuckForm);
            if (!sawsbuckRegistered) {
                PokeDex_RegistPkm(pokedex, pkm);
                sawsbuckRegistered = TRUE;
            }
        }
    }
}
