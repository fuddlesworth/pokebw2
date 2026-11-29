#include "types.h"
#include "constants/pokemon.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"

// Restoring a Pokémon's PP, and healing a Pokémon and a party. The file's name is a guess, from what it does: the
// ROM has no string for it. The functions' names are swan's (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

// The amount of PokemonParty_AddPP that restores all of a move's PP
#define PP_RESTORE_ALL 127

u8 PokemonParty_CheckPPNeedsReplenish(PartyPkm *pkm, u32 slot) {
    u16 move;
    u8 pp;
    u8 ppUp;
    BOOL result = FALSE;

    move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + slot, NULL);
    if (move == 0) {
        return FALSE;
    }
    pp = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP + slot, NULL);
    ppUp = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP_UP + slot, NULL);
    if (pp < PML_MoveGetMaxPP(move, ppUp)) {
        result = TRUE;
    }
    return result;
}

BOOL PokemonParty_AddPP(PartyPkm *pkm, u32 slot, u32 amount) {
    u16 move = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + slot, NULL);
    u8 pp;
    u8 maxPP;

    if (move == 0) {
        return FALSE;
    }
    pp = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP + slot, NULL);
    maxPP = PML_MoveGetMaxPP(move, PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1_PP_UP + slot, NULL));
    if (pp < maxPP) {
        if (amount == PP_RESTORE_ALL) {
            pp = maxPP;
        } else {
            pp += (u8)amount;
            if (pp > maxPP) {
                pp = maxPP;
            }
        }
        PokemonParty_SetParam(pkm, PKM_PARAM_MOVE1_PP + slot, pp);
        return TRUE;
    }
    return FALSE;
}

void PokemonParty_Recover(PartyPkm *pkm) {
    int i;

    PokemonParty_SetParam(pkm, PKM_PARAM_HP, PokemonParty_GetParam(pkm, PKM_PARAM_MAX_HP, NULL));
    PokemonParty_SetParam(pkm, PKM_PARAM_STATUS, 0);
    for (i = 0; i < 4; i++) {
        if (PokemonParty_CheckPPNeedsReplenish(pkm, i) == TRUE) {
            PokemonParty_AddPP(pkm, i, PP_RESTORE_ALL);
        }
    }
}

void PokemonParty_RecoverAll(PokemonParty *party) {
    int count = PokemonParty_GetPkmCount(party);
    int i;
    PartyPkm *pkm;

    for (i = 0; i < count; i++) {
        pkm = PokemonParty_GetPkm(party, i);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            PokemonParty_Recover(pkm);
        }
    }
}
