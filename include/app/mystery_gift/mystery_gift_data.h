#ifndef POKEBW2_APP_MYSTERY_GIFT_MYSTERY_GIFT_DATA_H
#define POKEBW2_APP_MYSTERY_GIFT_MYSTERY_GIFT_DATA_H

// What a received gift gives, read from its card. Overlay 197's mystery.c, mystery_album.c and mystery_check.c and
// overlay 12's mystery_gift_pokemon.c each compile their own copy of the ribbon table and inline the Pokémon maker, so
// these are static in a header they all include. Our names; swan has none for these overlays

#include "types.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_species_names.h"
#include "struct_decls.h"
#include "system/game/game_data.h"
#include "system/game/game_version.h"
#include "system/player/player_my_status.h"
#include "system/player/player_mystery_data.h"

// The ribbons a gift can give, by bit
static const u32 sRibbonParams[15] = {
    0x69, 0x6a, 0x6b, 0x6c, 0x33, 0x34, 0x2c, 0x2f, 0x30, 0x31, 0x32, 0x66, 0x67, 0x68, 0x2e,
};

// The Pokémon of a Pokémon gift, as overlay 12's CreateMysteryGiftPokemon makes it. NULL when the gift's Pokémon is not
// valid
static inline PartyPkm *Mystery_CreateGiftPokemon(const MysteryGift *gift, HeapID heapId, GameData *gameData) {
    const MysteryGiftPokemon *pokemon = (const MysteryGiftPokemon *)gift;
    // The heap ID is copied, so that a computed one such as a tail heap gets a slot of its own
    HeapID heap = heapId;
    u16 level = pokemon->level;
    u32 trainerId = pokemon->trainerId;
    u32 species = pokemon->species;
    u64 pid;
    u8 gender = pokemon->gender;
    u32 abilityType = pokemon->abilityType;
    u32 ability;
    u32 ivs;
    u8 stats[6];
    u16 moves[4];
    PartyPkm *pkm;
    StringBuf *name;
    int i;
    u32 bit;
    u16 move;
    u8 value;
    u16 location;
    u32 year;
    u32 month;
    u32 day;

    stats[0] = pokemon->ivs[0];
    stats[1] = pokemon->ivs[1];
    stats[2] = pokemon->ivs[2];
    stats[3] = pokemon->ivs[4];
    stats[4] = pokemon->ivs[5];
    stats[5] = pokemon->ivs[3];
    moves[0] = pokemon->moves[0];
    moves[1] = pokemon->moves[1];
    moves[2] = pokemon->moves[2];
    moves[3] = pokemon->moves[3];
    if (gift->kind != 1) {
        return NULL;
    }
    if (species > 649) {
        return NULL;
    }
    if (species == 0) {
        return NULL;
    }
    if (level > 100) {
        return NULL;
    }
    if (pokemon->heldItem > 638) {
        return NULL;
    }
    if (level == 0) {
        level = GFL_RandomLC(100) + 1;
    }
    if (pokemon->trainerId == 0) {
        trainerId = getIDAsUInt(GetGameDataPlayerInfo(gameData));
    }
    if (gender == 0xff) {
        gender = 2;
    }
    for (i = 0; i < 6; i++) {
        if (stats[i] == 0xff) {
            stats[i] = GFL_RandomLC(32);
        }
    }
    pkm = PokemonParty_NewTempPkm(species, level, trainerId, heap);
    ivs = (stats[0] & 0x1f) | ((stats[1] & 0x1f) << 5) | ((stats[2] & 0x1f) << 10) | ((stats[3] & 0x1f) << 15) |
          ((stats[4] & 0x1f) << 20) | ((stats[5] & 0x1f) << 25);
    if (abilityType == 4) {
        abilityType = (u8)GFL_RandomLC(3);
    }
    switch (abilityType) {
    case 0:
        ability = 0;
        break;
    case 1:
        ability = 1;
        break;
    case 2:
        ability = 0;
        break;
    case 3:
        ability = 2;
        break;
    default:
        return NULL;
    }
    if (pokemon->personality != 0) {
        pid = pokemon->personality;
    } else if (pokemon->shininess == 0) {
        pid = PML_GenPID(trainerId, species, pokemon->form, gender, ability, 0);
    } else if (pokemon->shininess == 1) {
        pid = PML_GenPID(trainerId, species, pokemon->form, gender, ability, 2);
    } else if (pokemon->shininess == 2) {
        pid = PML_GenPID(trainerId, species, pokemon->form, gender, ability, 1);
    }
    PokemonParty_CreatePkm(pkm, pokemon->species, level, trainerId, ivs, pid);
    PokemonParty_SetParam(pkm, PKM_PARAM_ITEM, pokemon->heldItem);
    PokemonParty_SetDefaultMoves(pkm);
    for (i = 0; i < 4; i++) {
        move = moves[i];
        if (move != 0 && move < 560) {
            if (PokemonParty_LearnMove(pkm, move) == LEARN_MOVE_FULL) {
                PokemonParty_SetLastMove(pkm, move);
            }
        }
    }
    if (pokemon->personality == 0 && abilityType == 2) {
        PokemonParty_SetHiddenAbil(pkm, species, pokemon->form);
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_FORM, pokemon->form);
    if (pokemon->ball != 0 && pokemon->ball <= 25) {
        PokemonParty_SetParam(pkm, PKM_PARAM_POKEBALL, pokemon->ball);
    } else {
        PokemonParty_SetParam(pkm, PKM_PARAM_POKEBALL, 4);
    }
    if (pokemon->metLevel != 0) {
        PokemonParty_SetParam(pkm, PKM_PARAM_MET_LEVEL, pokemon->metLevel);
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_COOL, pokemon->contest[0]);
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_BEAUTY, pokemon->contest[1]);
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_CUTE, pokemon->contest[2]);
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_SMART, pokemon->contest[3]);
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_TOUGH, pokemon->contest[4]);
#ifdef BUGFIX
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_SHEEN, pokemon->contest[5]);
#else
    // BUG: The sheen is set to the toughness, and the gift's sheen is never used
    PokemonParty_SetParam(pkm, PKM_PARAM_CONTEST_SHEEN, pokemon->contest[4]);
#endif
    for (bit = 0; bit < 15; bit++) {
        if (pokemon->ribbons & (1 << bit)) {
            PokemonParty_SetParam(pkm, sRibbonParams[bit], TRUE);
        }
    }
    if (pokemon->version == 0) {
        PokemonParty_SetParam(pkm, PKM_PARAM_ORIGIN_GAME, game_version);
    } else {
        PokemonParty_SetParam(pkm, PKM_PARAM_ORIGIN_GAME, pokemon->version);
    }
    if (pokemon->language == 0) {
        PokemonParty_SetParam(pkm, PKM_PARAM_REGION, region);
    } else {
        PokemonParty_SetParam(pkm, PKM_PARAM_REGION, pokemon->language);
    }
    if (pokemon->nickname[0] == 0) {
        GFL_HeapFree(pkm);
        return NULL;
    }
    if (pokemon->nickname[0] != GFL_StringBufGetTerminator()) {
        PokemonParty_SetParam(pkm, PKM_PARAM_NICKNAME_RAW, (u32)pokemon->nickname);
    }
    value = pokemon->nature;
    if (value == 0xff) {
        value = GFL_RandomLC(25);
    }
    PokemonParty_SetParam(pkm, PKM_PARAM_NATURE, value);
    PokemonParty_SetParam(pkm, PKM_PARAM_EGG_LOCATION, pokemon->eggLocation);
    PokemonParty_SetParam(pkm, PKM_PARAM_MET_LOCATION, pokemon->metLocation);
    if (pokemon->otName[0] == 0) {
        GFL_HeapFree(pkm);
        return NULL;
    }
    if (pokemon->otName[0] == GFL_StringBufGetTerminator()) {
        PokemonParty_SetParam(pkm, PKM_PARAM_OT_NAME_RAW, (u32)GetPlayerName(GetGameDataPlayerInfo(gameData)));
    } else {
        PokemonParty_SetParam(pkm, PKM_PARAM_OT_NAME_RAW, (u32)pokemon->otName);
    }
    if (pokemon->otGender <= 2) {
        PokemonParty_SetParam(pkm, PKM_PARAM_OT_GENDER, pokemon->otGender);
    } else {
        PokemonParty_SetParam(pkm, PKM_PARAM_OT_GENDER, getTrainerGender(GetGameDataPlayerInfo(gameData)));
    }
    if (pokemon->isEgg) {
        PokemonParty_SetParam(pkm, PKM_PARAM_IS_EGG, TRUE);
        name = GFL_MessageDataLoadStringBufferNew(g_PMLSpeciesNamesResident, SPECIES_EGG);
        PokemonParty_SetParam(pkm, PKM_PARAM_NICKNAME, (u32)name);
        GFL_StringBufFree(name);
        PokemonParty_SetParam(pkm, PKM_PARAM_HAPPINESS, 10);
    }
    year = (pokemon->date >> 16) & 0xffff;
    month = (pokemon->date >> 8) & 0xff;
    day = pokemon->date & 0xff;
    if (pokemon->isEgg) {
        location = pokemon->eggLocation;
    } else {
        location = pokemon->metLocation;
    }
    setFatefulEncounterPkmData(PokemonParty_GetBoxPkm(pkm), location, year - 2000, month, day);
    PokemonParty_RecalcStats(pkm);
    if (PokemonParty_GetParam(pkm, PKM_PARAM_BAD_EGG, NULL)) {
        GFL_HeapFree(pkm);
        return NULL;
    }
    return pkm;
}

// The getters below give MYSTERY_GIFT_*_NONE for a gift that doesn't give one

// The item of an item gift
static inline u16 Mystery_GetGiftItem(const MysteryGift *gift) {
    s32 value;

    if (gift->kind != 2) {
        value = MYSTERY_GIFT_ITEM_NONE;
    } else {
        value = gift->value;
        if (value <= 0 || value > 638) {
            value = MYSTERY_GIFT_ITEM_NONE;
        }
    }
    return value;
}

// The Pass Power of a gift of kind 3
static inline u16 Mystery_GetGiftPassPower(const MysteryGift *gift) {
    s32 value;

    if (gift->kind != 3) {
        value = MYSTERY_GIFT_PASS_POWER_NONE;
    } else {
        value = gift->value;
        if (value < 0x21 || value > 0x26) {
            value = MYSTERY_GIFT_PASS_POWER_NONE;
        }
    }
    return value;
}

// The one-shot power of a one-shot gift, as overlay 33's ScriptCommandPokemonField_GetGiftOneShotPower reads it
static inline u32 Mystery_GetGiftOneShotPower(const MysteryGift *gift) {
    s32 value;

    if (gift->kind != 4) {
        value = MYSTERY_GIFT_ONE_SHOT_NONE;
    } else {
        value = gift->value;
        if (value < 0x33 || value > 0x36) {
            value = MYSTERY_GIFT_ONE_SHOT_NONE;
        }
    }
    return value;
}

#endif // POKEBW2_APP_MYSTERY_GIFT_MYSTERY_GIFT_DATA_H
