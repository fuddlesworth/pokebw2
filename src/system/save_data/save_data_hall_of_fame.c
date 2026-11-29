#include "types.h"
#include "constants/pokemon.h"
#include "gfl/gfl_gf_standard.h"
#include "pml/pml_pokemon_party.h"
#include "system/save_data/save_data_hall_of_fame.h"

// The Hall of Fame's save data: the last 15 teams that entered it, each with the date, kept in extra save block 8,
// and a single team in block 0x40 of the main save. The ROM has no string for the file, so the name is a guess.

static void HallOfFameTeam_Set(HallOfFameTeam *team, PokemonParty *party, const RTCDate *date, HeapID heapId);

u32 HallOfFameSave_GetSize(void) {
    return sizeof(HallOfFameSave);
}

u32 HallOfFameTeam_GetSize(void) {
    return sizeof(HallOfFameTeam);
}

void HallOfFameSave_Init(HallOfFameSave *save) {
    MI_CpuFill8(save, 0, sizeof(HallOfFameSave));
}

void HallOfFameTeam_Init(HallOfFameTeam *team) {
    MI_CpuFill8(team, 0, sizeof(HallOfFameTeam));
}

// Copies the party's Pokémon into the team, skipping the eggs
static void HallOfFameTeam_Set(HallOfFameTeam *team, PokemonParty *party, const RTCDate *date, HeapID heapId) {
    int count;
    int i;
    int slot;
    BOOL wasEncrypted;
    PartyPkm *pkm;
    HallOfFameSavePokemon *pokemon;
    StringBuf *stringBuffer;

    count = PokemonParty_GetPkmCount(party);
    stringBuffer = GFL_StringBufCreate(HALL_OF_FAME_NICKNAME_LENGTH, heapId);
    MI_CpuFill8(team->pokemon, 0, sizeof(team->pokemon));
    for (i = 0, slot = 0; i < count; i++) {
        pkm = PokemonParty_GetPkm(party, i);
        wasEncrypted = PokemonParty_DecryptPkm(pkm);
        if (!PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL)) {
            pokemon = &team->pokemon[slot];
            pokemon->species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            pokemon->level = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
            pokemon->form = (u8)PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
            pokemon->sex = (u8)PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
            pokemon->personality = PokemonParty_GetParam(pkm, PKM_PARAM_PID, NULL);
            pokemon->trainerId = PokemonParty_GetParam(pkm, PKM_PARAM_ID, NULL);
            pokemon->moves[0] = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1, NULL);
            pokemon->moves[1] = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + 1, NULL);
            pokemon->moves[2] = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + 2, NULL);
            pokemon->moves[3] = PokemonParty_GetParam(pkm, PKM_PARAM_MOVE1 + 3, NULL);
            if (stringBuffer != NULL) {
                PokemonParty_GetParam(pkm, PKM_PARAM_NICKNAME, stringBuffer);
                GFL_StringBufStoreString(stringBuffer, pokemon->nickname, HALL_OF_FAME_NICKNAME_LENGTH);
                PokemonParty_GetParam(pkm, PKM_PARAM_OT_NAME, stringBuffer);
                GFL_StringBufStoreString(stringBuffer, pokemon->trainerName, HALL_OF_FAME_TRAINER_NAME_LENGTH);
            } else {
                pokemon->nickname[0] = GFL_StringBufGetTerminator();
                pokemon->trainerName[0] = GFL_StringBufGetTerminator();
            }
            slot++;
        }
        PokemonParty_EncryptPkm(pkm, wasEncrypted);
    }
    team->year = date->year;
    team->month = date->month;
    team->day = date->day;
    if (stringBuffer != NULL) {
        GFL_StringBufFree(stringBuffer);
    }
}

void HallOfFameSave_AddTeam(HallOfFameSave *save, PokemonParty *party, const RTCDate *date, HeapID heapId) {
    if (save->count < HALL_OF_FAME_MAX_COUNT) {
        HallOfFameTeam_Set(&save->teams[save->next], party, date, heapId);
        save->next++;
        if (save->next >= HALL_OF_FAME_TEAMS) {
            save->next = 0;
        }
        save->count++;
    }
}

s32 HallOfFameTeam_GetPokemonCount(HallOfFameTeam *team) {
    s32 count;

    for (count = 0; count < HALL_OF_FAME_TEAM_SIZE; count++) {
        if (team->pokemon[count].species == 0) {
            break;
        }
    }
    return count;
}

void HallOfFameTeam_GetPokemon(const HallOfFameTeam *team, s32 slot, HallOfFamePokemon *pokemon) {
    s32 i;
    const HallOfFameSavePokemon *saved = &team->pokemon[slot];

    pokemon->species = saved->species;
    pokemon->level = saved->level;
    pokemon->personality = saved->personality;
    pokemon->trainerId = saved->trainerId;
    pokemon->form = saved->form;
    pokemon->sex = saved->sex;
    GFL_StringBufLoadFixedString(pokemon->nickname, saved->nickname, HALL_OF_FAME_NICKNAME_LENGTH);
    GFL_StringBufLoadFixedString(pokemon->trainerName, saved->trainerName, HALL_OF_FAME_TRAINER_NAME_LENGTH);
    for (i = 0; i < 4; i++) {
        pokemon->moves[i] = saved->moves[i];
    }
}

void HallOfFameTeam_GetDate(const HallOfFameTeam *team, RTCDate *date) {
    date->year = team->year;
    date->month = team->month;
    date->day = team->day;
    date->week = RTC_WEEK_SUNDAY;
}

u32 HallOfFameSave_GetTeamCount(HallOfFameSave *save) {
    if (save->count < HALL_OF_FAME_TEAMS) {
        return save->count;
    }
    return HALL_OF_FAME_TEAMS;
}

u32 HallOfFameSave_GetEntryNumber(HallOfFameSave *save, u32 team) {
    return save->count - team;
}

s32 HallOfFameSave_GetPokemonCount(HallOfFameSave *save, s32 team) {
    s32 index = save->next - 1 - team;

    if (index < 0) {
        index += HALL_OF_FAME_TEAMS;
    }
    return HallOfFameTeam_GetPokemonCount(&save->teams[index]);
}

void HallOfFameSave_GetPokemon(HallOfFameSave *save, s32 team, s32 slot, HallOfFamePokemon *pokemon) {
    s32 index = save->next - 1 - team;

    if (index < 0) {
        index += HALL_OF_FAME_TEAMS;
    }
    HallOfFameTeam_GetPokemon(&save->teams[index], slot, pokemon);
}

void HallOfFameSave_GetDate(HallOfFameSave *save, s32 team, RTCDate *date) {
    s32 index = save->next - 1 - team;

    if (index < 0) {
        index += HALL_OF_FAME_TEAMS;
    }
    HallOfFameTeam_GetDate(&save->teams[index], date);
}
