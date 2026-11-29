#include "battle/select/select_position_pokemon.h"
#include "types.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"

static void BattlePositionPokemon_SetupPosition(BattlePositionPokemon *positionPokemon, BattleMainModule *mainModule,
                                                BattlePokemonCon *pokemonCon, u8 pos);
static void BattlePositionPokemon_RecordOpponents(BattlePositionPokemon *positionPokemon, u8 pos,
                                                  BattlePokemonCon *pokemonCon);
static void BattlePositionPokemon_UpdatePositionOfMon(BattlePositionPokemon *positionPokemon, u8 pos);

void BattlePositionPokemon_Init(BattlePositionPokemon *positionPokemon, BattleMainModule *mainModule,
                                BattlePokemonCon *pokemonCon, u32 battleStyle) {
    u32 i;
    u32 numberPosition;
    u32 pos;

    for (i = 0; i < BATTLE_POSITION_POKEMON_NUMBER_POSITION; i++) {
        positionPokemon->entries[i].exists = FALSE;
        positionPokemon->entries[i].monId = BATTLE_POSITION_POKEMON_NO_MON;
    }
    for (i = 0; i < BATTLE_POSITION_POKEMON_NUMBER_POSITION; i++) {
        positionPokemon->positionOfMon[i] = BATTLE_POSITION_NONE;
    }
    numberPosition = GetValidPositionMax(mainModule);
    for (pos = 0; pos <= numberPosition; pos++) {
        BattlePositionPokemon_SetupPosition(positionPokemon, mainModule, pokemonCon, pos);
    }
}

static void BattlePositionPokemon_SetupPosition(BattlePositionPokemon *positionPokemon, BattleMainModule *mainModule,
                                                BattlePokemonCon *pokemonCon, u8 pos) {
    u8 clientId;
    u8 index;
    BattleMon *mon;

    GetPositionClientAndIndex(mainModule, pos, &clientId, &index);
    mon = GetClientMonData(pokemonCon, clientId, index);
    if (mon != NULL && !IsFainted(mon)) {
        u8 monId = GetMonID(mon);

        positionPokemon->entries[pos].monId = monId;
        positionPokemon->positionOfMon[monId] = pos;
    } else {
        positionPokemon->entries[pos].monId = BATTLE_POSITION_POKEMON_NO_MON;
    }
    positionPokemon->entries[pos].clientId = clientId;
    positionPokemon->entries[pos].exists = TRUE;
}

void BattlePositionPokemon_RemoveMon(BattlePositionPokemon *positionPokemon, u8 monId) {
    u32 i;

    for (i = 0; i < BATTLE_POSITION_POKEMON_NUMBER_POSITION; i++) {
        if (positionPokemon->entries[i].exists && positionPokemon->entries[i].monId == monId) {
            positionPokemon->entries[i].monId = BATTLE_POSITION_POKEMON_NO_MON;
            return;
        }
    }
}

void BattlePositionPokemon_SetMon(BattlePositionPokemon *positionPokemon, u8 pos, u8 monId,
                                  BattlePokemonCon *pokemonCon) {
    positionPokemon->entries[pos].monId = monId;
    positionPokemon->positionOfMon[monId] = pos;
    BattlePositionPokemon_RecordOpponents(positionPokemon, pos, pokemonCon);
}

void BattlePositionPokemon_Rotate(BattlePositionPokemon *positionPokemon, u8 slot, u8 clientId, BattleMon *mon,
                                  BattlePokemonCon *pokemonCon) {
    u8 positions[5];
    u32 i;
    u32 count;
    u32 from;
    u32 to;
    BattlePositionPokemonEntry first;

    if (slot > 1) {
        count = 0;
        for (i = 0; i < BATTLE_POSITION_POKEMON_NUMBER_POSITION; i++) {
            if (positionPokemon->entries[i].clientId == clientId) {
                positions[count++] = i;
            }
        }
        from = GetRotationInSlot(slot);
        to = GetRotationOutSlot(slot);
        first = positionPokemon->entries[positions[0]];
        positionPokemon->entries[positions[from]] = positionPokemon->entries[positions[to]];
        positionPokemon->entries[positions[to]] = first;
        if (!IsFainted(mon)) {
            BattlePositionPokemon_SetMon(positionPokemon, positions[0], GetMonID(mon), pokemonCon);
        } else {
            // BUG: i is BATTLE_POSITION_POKEMON_NUMBER_POSITION here, so this writes past the entries, over
            // positionOfMon
#ifdef BUGFIX
            positionPokemon->entries[positions[0]].monId = BATTLE_POSITION_POKEMON_NO_MON;
#else
            positionPokemon->entries[i].monId = BATTLE_POSITION_POKEMON_NO_MON;
#endif
        }
        for (i = 0; i < count; i++) {
            BattlePositionPokemon_UpdatePositionOfMon(positionPokemon, positions[i]);
        }
    }
}

static void BattlePositionPokemon_RecordOpponents(BattlePositionPokemon *positionPokemon, u8 pos,
                                                  BattlePokemonCon *pokemonCon) {
    u32 i;
    u8 monId = positionPokemon->entries[pos].monId;

    if (monId != BATTLE_POSITION_POKEMON_NO_MON) {
        for (i = 0; i < BATTLE_POSITION_POKEMON_NUMBER_POSITION; i++) {
            BattlePositionPokemonEntry *other = &positionPokemon->entries[i];

            if (other->monId != BATTLE_POSITION_POKEMON_NO_MON && monId != other->monId &&
                !IsAllyMonID(other->monId, monId)) {
                BattleMon_AddConfrontedMon(GetPokemonParam(pokemonCon, other->monId), monId);
                BattleMon_AddConfrontedMon(GetPokemonParam(pokemonCon, monId), other->monId);
            }
        }
    }
}

void BattlePositionPokemon_Swap(BattlePositionPokemon *positionPokemon, u8 firstPosition, u8 secondPosition) {
    BattlePositionPokemonEntry tmp = positionPokemon->entries[firstPosition];

    positionPokemon->entries[firstPosition] = positionPokemon->entries[secondPosition];
    positionPokemon->entries[secondPosition] = tmp;
    BattlePositionPokemon_UpdatePositionOfMon(positionPokemon, firstPosition);
    BattlePositionPokemon_UpdatePositionOfMon(positionPokemon, secondPosition);
}

static void BattlePositionPokemon_UpdatePositionOfMon(BattlePositionPokemon *positionPokemon, u8 pos) {
    u8 monId = positionPokemon->entries[pos].monId;

    if (monId != BATTLE_POSITION_POKEMON_NO_MON) {
        positionPokemon->positionOfMon[monId] = pos;
    }
}

u8 BattlePositionPokemon_GetEmptyPositions(BattlePositionPokemon *positionPokemon, u8 clientId, u8 *positions) {
    u32 count = 0;
    u32 i;

    for (i = 0; i < BATTLE_POSITION_POKEMON_NUMBER_POSITION; i++) {
        if (positionPokemon->entries[i].exists && positionPokemon->entries[i].clientId == clientId &&
            positionPokemon->entries[i].monId == BATTLE_POSITION_POKEMON_NO_MON) {
            positions[count++] = i;
        }
    }
    return count;
}

BOOL DoesBattleMonExist(BattlePositionPokemon *positionPokemon, u8 monId) {
    if (GetBattlePosition(positionPokemon, monId) != BATTLE_POSITION_NONE) {
        return TRUE;
    }
    return FALSE;
}

BOOL BattlePositionPokemon_IsMonAtActivePosition(BattlePositionPokemon *positionPokemon, BattleMainModule *mainModule,
                                                 u8 monId) {
    u8 pos = GetBattlePosition(positionPokemon, monId);

    if (pos != BATTLE_POSITION_NONE) {
        return IsActivePosition(mainModule, pos);
    }
    return FALSE;
}

u8 GetBattlePosition(BattlePositionPokemon *positionPokemon, u8 monId) {
    u32 i;

    for (i = 0; i < BATTLE_POSITION_POKEMON_NUMBER_POSITION; i++) {
        if (positionPokemon->entries[i].exists && positionPokemon->entries[i].monId == monId) {
            return i;
        }
    }
    return BATTLE_POSITION_NONE;
}

u8 BattlePositionPokemon_GetPositionOfMon(BattlePositionPokemon *positionPokemon, u8 monId) {
    return positionPokemon->positionOfMon[monId];
}

u8 GetExistPokemonID(BattlePositionPokemon *positionPokemon, u8 pos) {
    return positionPokemon->entries[pos].monId;
}
