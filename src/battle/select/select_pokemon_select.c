#include "battle/select/select_pokemon_select.h"
#include "types.h"

static void PokemonListCommand_SetSlotState(BattleViewPokemonListCommand *cmd, u8 state, u8 slot);

void PokemonListCommand_Init(BattleViewPokemonListCommand *cmd, BattleParty *party, u8 count, u8 mode) {
    u32 i;

    cmd->mode = mode;
    cmd->count = count;
    cmd->party = party;
    for (i = 0; i < POKEMON_LIST_MAX_SLOTS; i++) {
        cmd->slotState[i] = 0;
    }
}

void PokemonListCommand_SetCoverSlots(BattleViewPokemonListCommand *cmd, u8 numberCoverPosition) {
    u8 i;

    for (i = 0; i < numberCoverPosition; i++) {
        PokemonListCommand_SetSlotState(cmd, 2, i);
    }
}

static void PokemonListCommand_SetSlotState(BattleViewPokemonListCommand *cmd, u8 state, u8 slot) {
    cmd->slotState[slot] = state;
}

void PokemonSelect_Init(BattleViewPokemonSelectParam *select, const BattleViewPokemonListCommand *cmd) {
    select->count = 0;
    select->max = cmd->count;
}

void PokemonSelect_Push(BattleViewPokemonSelectParam *select, u8 index, u8 slot) {
    if (select->count < select->max) {
        select->partyIndex[select->count] = slot;
        select->position[select->count] = index;
        select->count++;
    }
}

void PokemonSelect_Pop(BattleViewPokemonSelectParam *select) {
    if (select->count != 0) {
        select->count--;
    }
}

BOOL PokemonSelect_IsSelecting(BattleViewPokemonSelectParam *select) {
    return select->selecting;
}

u32 PokemonSelect_GetCount(BattleViewPokemonSelectParam *select) {
    return select->count;
}

u8 PokemonSelect_GetLast(BattleViewPokemonSelectParam *select) {
    if (select->count != 0) {
        return select->partyIndex[select->count - 1];
    }
    return POKEMON_LIST_MAX_SLOTS;
}

u8 PokemonSelect_Get(BattleViewPokemonSelectParam *select, u8 index) {
    if (index < select->count) {
        return select->partyIndex[index];
    }
    return POKEMON_LIST_MAX_SLOTS;
}
