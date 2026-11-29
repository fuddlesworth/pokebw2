#include "types.h"
#include "battle/battle_pokemon_param.h"

// Function name from swan.
PokemonTypePair PokemonTypePair_Make(u32 type1, u32 type2) {
    return ((type1 & 0xff) << 8) | (type2 & 0xff);
}

PokemonTypePair PokemonTypePair_MakeMonotype(u32 type) {
    return PokemonTypePair_Make(type, type);
}

u8 PokemonTypePair_GetType1(PokemonTypePair pair) {
    return (u8)(pair >> 8);
}

u32 PokemonTypePair_GetType2(PokemonTypePair pair) {
    return (u8)pair;
}

void PokemonTypePair_Split(PokemonTypePair pair, u8 *type1, u8 *type2) {
    *type1 = PokemonTypePair_GetType1(pair);
    *type2 = PokemonTypePair_GetType2(pair);
}

BOOL PokemonTypePair_IsMatch(PokemonTypePair pair, u32 type) {
    if (PokemonTypePair_GetType1(pair) == type) {
        return TRUE;
    }
    if (PokemonTypePair_GetType2(pair) == type) {
        return TRUE;
    }
    return FALSE;
}

BOOL PokemonTypePair_IsMatchEither(PokemonTypePair first, PokemonTypePair second) {
    if (PokemonTypePair_GetType1(first) == PokemonTypePair_GetType1(second)) {
        return TRUE;
    }
    if (PokemonTypePair_GetType1(first) == PokemonTypePair_GetType2(second)) {
        return TRUE;
    }
    if (PokemonTypePair_GetType2(first) == PokemonTypePair_GetType1(second)) {
        return TRUE;
    }
    if (PokemonTypePair_GetType2(first) == PokemonTypePair_GetType2(second)) {
        return TRUE;
    }
    return FALSE;
}

BOOL PokemonTypePair_IsMonotype(PokemonTypePair pair) {
    return PokemonTypePair_GetType1(pair) == PokemonTypePair_GetType2(pair);
}
