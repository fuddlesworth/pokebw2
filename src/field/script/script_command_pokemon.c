// The ROM names this file scrcmd_pokemon.c.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0). swan gives wifi_location, stats_list and
// iv_set one byte after each table, and calls iv_set's second column iv_val
#include "types.h"
#include "constants/places.h"
#include "constants/pokemon.h"
#include "field/map/map.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "field/script/script_command_pokemon.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_item.h"
#include "pml/pml_met_data.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "pml/pml_species_names.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_version.h"
#include "system/game/game_vm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/zone/zone_data.h"

BOOL CheckGetPartyPokemon(FieldScriptEnv *env, u32 index, PartyPkm **pkm) {
    PokeParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    BOOL found;

    if (index < PokeParty_GetPkmCount(party)) {
        found = TRUE;
    } else {
        found = FALSE;
        index = 0;
    }
    *pkm = PokeParty_GetPkm(party, index);
    return found;
}

u32 GetScriptPokemonStat(FieldScriptEnv *env, u32 index, u32 param) {
    PartyPkm *pkm;

    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        return PokeParty_GetParam(pkm, param, NULL);
    }
    return 0;
}

BOOL CheckPokemonMoveLearned_NonEgg(PartyPkm *pkm, u16 move) {
    if (PokeParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) != 0) {
        return FALSE;
    }
    if (PokeParty_GetParam(pkm, PKM_PARAM_MOVE1, NULL) == move ||
        PokeParty_GetParam(pkm, PKM_PARAM_MOVE1 + 1, NULL) == move ||
        PokeParty_GetParam(pkm, PKM_PARAM_MOVE1 + 2, NULL) == move ||
        PokeParty_GetParam(pkm, PKM_PARAM_MOVE1 + 3, NULL) == move) {
        return TRUE;
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetTypes(VM *vm, FieldScriptEnv *env) {
    u16 *type1 = ScriptReadVar(vm, env);
    u16 *type2 = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;

    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        *type1 = PokeParty_GetParam(pkm, PKM_PARAM_TYPE1, NULL);
        *type2 = PokeParty_GetParam(pkm, PKM_PARAM_TYPE2, NULL);
    } else {
        *type1 = 0;
        *type2 = 0;
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyRecoverAll(VM *vm, FieldScriptEnv *env) {
    PokeParty_RecoverAll(GameData_GetParty(FieldScriptEnv_GetGameData(env)));
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetEVTotal(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;
    u16 total = 0;

    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        total += (u16)PokeParty_GetParam(pkm, PKM_PARAM_EV_HP, NULL);
        total += (u16)PokeParty_GetParam(pkm, PKM_PARAM_EV_HP + 1, NULL);
        total += (u16)PokeParty_GetParam(pkm, PKM_PARAM_EV_HP + 2, NULL);
        total += (u16)PokeParty_GetParam(pkm, PKM_PARAM_EV_HP + 3, NULL);
        total += (u16)PokeParty_GetParam(pkm, PKM_PARAM_EV_HP + 4, NULL);
        total += (u16)PokeParty_GetParam(pkm, PKM_PARAM_EV_HP + 5, NULL);
    }
    *result = total;
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyIsFullHP(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;

    *result = FALSE;
    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        u16 hp = (u16)PokeParty_GetParam(pkm, PKM_PARAM_HP, NULL);
        u16 maxHp = (u16)PokeParty_GetParam(pkm, PKM_PARAM_HP + 1, NULL);
        if (hp == maxHp || PokeParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == TRUE) {
            *result = TRUE;
        }
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyIsFullPP(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;
    u16 pp;
    u16 i;
    u32 full;

    *result = FALSE;
    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        full = TRUE;

        if (PokeParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == TRUE ||
            PokeParty_GetParam(pkm, PKM_PARAM_BAD_EGG, NULL) == TRUE) {
            *result = TRUE;
            return FALSE;
        }

        for (i = 0; i < 4; i++) {
            if ((u16)PokeParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL) == 0) {
                continue;
            }
            pp = (u16)PokeParty_GetParam(pkm, PKM_PARAM_MOVE1_PP + i, NULL);
            u16 maxPp = (u16)PokeParty_GetParam(pkm, PKM_PARAM_MOVE1_MAX_PP + i, NULL);
            if (pp != maxPp) {
                full = FALSE;
                break;
            }
        }
        *result = full;
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyIsEgg(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;

    *result = FALSE;
    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        if (PokeParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
            *result = FALSE;
        } else {
            *result = TRUE;
        }
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetHappiness(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;

    *result = 0;
    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        if (PokeParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
            *result = PokeParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);
        }
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyAdjustHappiness(VM *vm, FieldScriptEnv *env) {
    u16 index = ScriptReadAny(vm, env);
    u16 delta = ScriptReadAny(vm, env);
    u16 mode = VM_Read16(vm);
    PartyPkm *pkm = NULL;
    u8 happiness;

    if (!CheckGetPartyPokemon(env, index, &pkm)) {
        return FALSE;
    }
    if (PokeParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == TRUE) {
        return FALSE;
    }
    happiness = (u8)PokeParty_GetParam(pkm, PKM_PARAM_HAPPINESS, NULL);
    switch (mode) {
    case POKEMON_PARTY_HAPPINESS_SET:
        if (delta > 255) {
            happiness = 255;
        } else {
            happiness = (u8)delta;
        }
        break;
    case POKEMON_PARTY_HAPPINESS_ADD:
        if (happiness + delta > 255) {
            happiness = 255;
        } else {
            happiness += (u8)delta;
        }
        break;
    case POKEMON_PARTY_HAPPINESS_SUBTRACT:
        if (happiness < delta) {
            happiness = 0;
        } else {
            happiness -= (u8)delta;
        }
        break;
    }
    PokeParty_SetParam(pkm, PKM_PARAM_HAPPINESS, happiness);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetSpecies(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);

    if (GetScriptPokemonStat(env, index, PKM_PARAM_IS_EGG) != 0) {
        *result = SPECIES_EGG;
    } else {
        *result = GetScriptPokemonStat(env, index, PKM_PARAM_SPECIES);
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetForme(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    *result = GetScriptPokemonStat(env, index, PKM_PARAM_FORM);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetMemberByType(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 kind = ScriptReadAny(vm, env);
    PokeParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    u16 index;

    switch (kind) {
    case PARTY_MEMBER_BATTLE_READY:
        index = PokeParty_GetFirstBattleReady(party);
        break;
    case PARTY_MEMBER_NON_EGG:
        index = isEggInParty(party);
        break;
    default:
        index = 0;
        break;
    }
    *result = index;
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetCount(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 kind = ScriptReadAny(vm, env);
    PokeParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    int count;

    switch (kind) {
    case POKEMON_PARTY_COUNT_ALL:
        count = PokeParty_GetPkmCount(party);
        break;
    case POKEMON_PARTY_COUNT_NON_EGGS:
        count = howManyPartyPokesAreNotEggs(party);
        break;
    case POKEMON_PARTY_COUNT_BATTLE_READY:
        count = howManyPokesAreAbleToFight(party);
        break;
    case POKEMON_PARTY_COUNT_EGGS:
        count = countAllEggsInParty(party);
        break;
    case POKEMON_PARTY_COUNT_BAD_EGGS:
        count = countSanityEggsInParty(party);
        break;
    case POKEMON_PARTY_COUNT_EMPTY_SLOTS:
        count = PokeParty_GetCapacity(party);
        int partyCount = PokeParty_GetPkmCount(party);
        if (count < partyCount) {
            count = 0;
        } else {
            count -= partyCount;
        }
        break;
    default:
        count = 0;
        break;
    }
    *result = count;
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetCountBySpecies(VM *vm, FieldScriptEnv *env) {
    u16 species = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    PokeParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    u16 partyCount = PokeParty_GetPkmCount(party);
    u16 count = 0;
    int i;

    if (species != 0 && species <= SPECIES_EGG - 1) {
        for (i = 0; i < partyCount; i++) {
            PartyPkm *pkm = PokeParty_GetPkm(party, i);
            if (pkm != NULL && PokeParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
                u16 foundSpecies = (u16)PokeParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
                if (foundSpecies == species) {
                    count++;
                }
            }
        }
        *result = count;
    } else {
        *result = 0;
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_BoxGetCount(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 kind = ScriptReadAny(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    BoxSaveAccessor *boxes = GameData_GetBoxSaveAccessor(gameData);
    GameData_GetParty(gameData);
    int count;

    switch (kind) {
    case BOX_COUNT_ALL:
        count = howManyTotalPokesAreInBoxes(boxes);
        break;
    case BOX_COUNT_NON_EGGS:
    case BOX_COUNT_NON_EGGS_2:
        count = howManyNormalPokesAreInAllBoxes(boxes);
        break;
    case BOX_COUNT_EGGS:
        count = howManyTotalPokesAreInBoxes(boxes) - howManyNormalPokesAreInAllBoxes(boxes);
        break;
    case BOX_COUNT_EMPTY_SLOTS:
        count = howManyTotalPokesAreInBoxes(boxes);
        if (count > 720) {
            count = 0;
        } else {
            count = 720 - count;
        }
        break;
    default:
        count = 0;
        break;
    }
    *result = count;
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyFindBySpecies(VM *vm, FieldScriptEnv *env) {
    u16 species = ScriptReadAny(vm, env);
    u16 *found = ScriptReadVar(vm, env);
    u16 *indexOut = ScriptReadVar(vm, env);
    PokeParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    u16 count = PokeParty_GetPkmCount(party);
    int i;

    if (species != 0 && species <= SPECIES_EGG - 1) {
        for (i = 0; i < count; i++) {
            PartyPkm *pkm = PokeParty_GetPkm(party, i);
            if (pkm != NULL && PokeParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL) == 0) {
                u16 pkmSpecies = (u16)PokeParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
                if (pkmSpecies == species) {
                    break;
                }
            }
        }
        if (i < count) {
            *found = TRUE;
            *indexOut = i;
        } else {
            *found = FALSE;
        }
    } else {
        *found = FALSE;
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyHasMove(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 move = ScriptReadAny(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;

    *result = FALSE;
    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        if (CheckPokemonMoveLearned_NonEgg(pkm, move) == TRUE) {
            *result = TRUE;
        }
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyHasMoveAny(VM *vm, FieldScriptEnv *env) {
    PokeParty *party = GameData_GetParty(FieldScriptEnv_GetGameData(env));
    u16 *result = ScriptReadVar(vm, env);
    u16 move = ScriptReadAny(vm, env);
    int i;
    int count = PokeParty_GetPkmCount(party);

    *result = 6;
    for (i = 0; i < count; i++) {
        PartyPkm *pkm = PokeParty_GetPkm(party, i);
        if (CheckPokemonMoveLearned_NonEgg(pkm, move) == TRUE) {
            *result = i;
            break;
        }
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyAdd(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    HeapID heapId;
    u16 *result;
    u16 species;
    u16 form;
    u16 level;
    BoxPkmCreateParams params;

    FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    GameData_GetParty(gameData);
    GetGameDataPlayerInfo(gameData);
    result = ScriptReadVar(vm, env);
    species = ScriptReadAny(vm, env);
    form = ScriptReadAny(vm, env);
    level = ScriptReadAny(vm, env);
    MI_CpuFill8(&params, 0, sizeof(BoxPkmCreateParams));
    params.heapId = heapId;
    params.species = species;
    params.form = form;
    params.level = level;
    params.item = 0;
    params.ability = 2;
    params.sex = 2;
    params.param1C = 2;
    params.ball = 4;
    *result = addPkmToParty(gameData, &params);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyAddEx(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    HeapID heapId;
    u16 *result;
    u16 species;
    u16 form;
    u16 level;
    u16 ability;
    u16 sex;
    u16 param1C;
    u16 item;
    u16 ball;
    BoxPkmCreateParams params;

    FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    GameData_GetParty(gameData);
    GetGameDataPlayerInfo(gameData);
    result = ScriptReadVar(vm, env);
    species = ScriptReadAny(vm, env);
    form = ScriptReadAny(vm, env);
    level = ScriptReadAny(vm, env);
    ability = ScriptReadAny(vm, env);
    sex = ScriptReadAny(vm, env);
    param1C = ScriptReadAny(vm, env);
    item = ScriptReadAny(vm, env);
    ball = ScriptReadAny(vm, env);
    MI_CpuFill8(&params, 0, sizeof(BoxPkmCreateParams));
    params.heapId = heapId;
    params.species = species;
    params.form = form;
    params.level = level;
    params.item = item;
    params.ability = ability;
    params.hiddenAbility = params.ability == POKEMON_ABILITY_HIDDEN ? TRUE : FALSE;
    if (params.ability >= POKEMON_ABILITY_HIDDEN) {
        params.ability = 2;
    }
    params.sex = sex;
    if (params.sex >= 3) {
        params.sex = 2;
    }
    params.param1C = param1C;
    if (params.param1C >= 3) {
        params.param1C = 2;
    }
    params.ball = ball;
    *result = addPkmToParty(gameData, &params);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyAddNPokemon(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    HeapID heapId;
    PokeParty *party;
    PlayerInfo *playerInfo;
    u16 *result;
    u16 species;
    u16 level;
    u16 nature;
    u16 ability;
    u16 sex;
    PartyPkm *pkm;
    NPokemonSpec spec;

    FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    party = GameData_GetParty(gameData);
    playerInfo = GetGameDataPlayerInfo(gameData);
    result = ScriptReadVar(vm, env);
    species = ScriptReadAny(vm, env);
    level = ScriptReadAny(vm, env);
    nature = ScriptReadAny(vm, env);
    ability = ScriptReadAny(vm, env);
    sex = ScriptReadAny(vm, env);
    pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokeParty_GetPkmRawSize(), TRUE, "scrcmd_pokemon.c", 0x3bd);
    MI_CpuFill8(&spec, 0, sizeof(NPokemonSpec));
    spec.species = species;
    spec.level = level;
    spec.nature = nature;
    spec.sex = sex;
    spec.ability = ability;
    createNPkm(pkm, &spec);
    PokeParty_SetParam(pkm, PKM_PARAM_POKEBALL, PML_ItemGetMonsBallID(4));
    PokeParty_SetupMetData(pkm, 7, playerInfo,
                           ZoneData_GetPlaceNameID(PlayerState_GetZoneID(GameData_GetPlayerState(gameData))), heapId);
    PokeParty_RecalcStats(pkm);
    *result = PokeParty_AddPkm(party, pkm);
    addPkmToDex(GameData_GetPokedex(gameData), pkm);
    GFL_HeapFree(pkm);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetMoveCount(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;
    int i;
    int count = 0;

    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        for (i = 0; i < 4; i++) {
            if (PokeParty_GetParam(pkm, PKM_PARAM_MOVE1 + i, NULL) != 0) {
                count++;
            }
        }
    }
    *result = count;
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetMove(VM *vm, FieldScriptEnv *env) {
    PartyPkm *pkm;
    u16 slot;
    u16 index;
    u16 *result;

    result = ScriptReadVar(vm, env);
    index = ScriptReadAny(vm, env);
    slot = ScriptReadAny(vm, env);

    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        *result = PokeParty_GetParam(pkm, PKM_PARAM_MOVE1 + slot, NULL);
    } else {
        *result = 0;
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyLearnMove(VM *vm, FieldScriptEnv *env) {
    u16 index = ScriptReadAny(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    u16 move = ScriptReadAny(vm, env);
    PartyPkm *pkm;
    BOOL encrypted;
    u8 i;
    u32 moveId;
    u32 pp;
    u32 ppUps;

    if (!CheckGetPartyPokemon(env, index, &pkm)) {
        return FALSE;
    }
    encrypted = PokeParty_DecryptPkm(pkm);
    if (slot > 4) {
        PokeParty_SetLastMove(pkm, move);
    } else if (move == 0) {
        i = slot;
        if (slot < 3) {
            for (; i < 3; i++) {
                moveId = PokeParty_GetParam(pkm, PKM_PARAM_MOVE1 + i + 1, NULL);
                if (moveId == 0) {
                    break;
                }
                ppUps = PokeParty_GetParam(pkm, PKM_PARAM_MOVE1_PP_UP + i + 1, NULL);
                pp = PokeParty_GetParam(pkm, PKM_PARAM_MOVE1_PP + i + 1, NULL);
                PokeParty_SetParam(pkm, PKM_PARAM_MOVE1 + i, moveId);
                PokeParty_SetParam(pkm, PKM_PARAM_MOVE1_PP_UP + i, ppUps);
                PokeParty_SetParam(pkm, PKM_PARAM_MOVE1_PP + i, pp);
            }
        }
        PokeParty_SetParam(pkm, PKM_PARAM_MOVE1 + i, 0);
        PokeParty_SetParam(pkm, PKM_PARAM_MOVE1_PP_UP + i, 0);
        PokeParty_SetParam(pkm, PKM_PARAM_MOVE1_PP + i, 0);
    } else {
        PokeParty_SetMove(pkm, move, (u8)slot);
    }
    PokeParty_EncryptPkm(pkm, encrypted);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyIsOriginGame(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PlayerInfo *playerInfo = GetGameDataPlayerInfo(FieldScriptEnv_GetGameData(env));
    PartyPkm *pkm = NULL;
    HeapID heapId;
    StrBuf *otName;
    StrBuf *playerName;
    u32 origin;

    if (!CheckGetPartyPokemon(env, index, &pkm)) {
        *result = FALSE;
        return FALSE;
    }
    if (PokeParty_GetParam(pkm, PKM_PARAM_ID, NULL) != getIDAsUInt(playerInfo)) {
        *result = FALSE;
        return FALSE;
    }
    heapId = FieldScriptEnv_GetHeapID(env);
    otName = GFL_StrBufCreate(16, heapId);
    playerName = GFL_StrBufCreate(16, heapId);
    if (otName != NULL && playerName != NULL) {
        PokeParty_GetParam(pkm, PKM_PARAM_OT_NAME, otName);
        textCopy(playerInfo->name, playerName);
        if (!GFL_StrBufCmp(otName, playerName)) {
            GFL_StrBufFree(otName);
            GFL_StrBufFree(playerName);
            *result = FALSE;
            return FALSE;
        }
    } else {
        *result = FALSE;
        return FALSE;
    }
    GFL_StrBufFree(otName);
    GFL_StrBufFree(playerName);
    if (PokeParty_GetParam(pkm, PKM_PARAM_OT_GENDER, NULL) != getTrainerGender(playerInfo)) {
        *result = FALSE;
        return FALSE;
    }
    origin = PokeParty_GetParam(pkm, PKM_PARAM_ORIGIN_GAME, NULL);
    if (origin != game_version) {
        *result = FALSE;
        return FALSE;
    }
    *result = TRUE;
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartySetForme(VM *vm, FieldScriptEnv *env) {
    u16 index = ScriptReadAny(vm, env);
    u16 forme = ScriptReadAny(vm, env);
    FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    PartyPkm *pkm = PokeParty_GetPkm(GameData_GetParty(gameData), index);
    PokeParty_ChangeForme(pkm, forme);
    PokeDex_RegistPkm(GameData_GetPokedex(gameData), pkm);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyChangeRotomForme(VM *vm, FieldScriptEnv *env) {
    u16 index = ScriptReadAny(vm, env);
    u16 forme = ScriptReadAny(vm, env);
    u16 slot = ScriptReadAny(vm, env);
    FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = GSYS_GetGameData(FieldScriptEnv_GetGameSystem(env));
    PartyPkm *pkm = PokeParty_GetPkm(GameData_GetParty(gameData), index);
    PML_PkmChangeRotomForme(pkm, slot, forme);
    PokeDex_RegistPkm(GameData_GetPokedex(gameData), pkm);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_MoveReminderCheckPkm(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    PartyPkm *pkm;
    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        u16 *moves = PokeParty_GetRememberableMoves(pkm, heapId);
        *result = doesPkmHaveLevelMoveToLearn(moves);
        GFL_HeapFree(moves);
    }
    return FALSE;
}

// The place ScriptCommand_Pokemon_PokemonPartyIsFromWhiteForest checks the egg location against, by the index the
// script gives
static const u16 wifi_location[1] = { PLACE_WHITE_FOREST };

BOOL ScriptCommand_Pokemon_PokemonPartyIsFromWhiteForest(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    u16 city = ScriptReadAny(vm, env);
    u16 eggLocation = GetScriptPokemonStat(env, index, PKM_PARAM_EGG_LOCATION);
    if (eggLocation == wifi_location[city]) {
        *result = TRUE;
    } else {
        *result = FALSE;
    }
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyGetMetDate(VM *vm, FieldScriptEnv *env) {
    u16 *year = ScriptReadVar(vm, env);
    u16 *month = ScriptReadVar(vm, env);
    u16 *day = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    PartyPkm *pkm;

    if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
        *year = PokeParty_GetParam(pkm, PKM_PARAM_MET_YEAR, NULL);
        *month = PokeParty_GetParam(pkm, PKM_PARAM_MET_MONTH, NULL);
        *day = PokeParty_GetParam(pkm, PKM_PARAM_MET_DAY, NULL);
    } else {
        *year = 0;
        *month = 0;
        *day = 0;
    }
    return FALSE;
}

// The IVs that ScriptCommand_Pokemon_PokemonPartySetIV may set, each with its highest value
typedef struct {
    u16 param;
    u16 max;
} ScriptPokemonIVLimit;

static const ScriptPokemonIVLimit iv_set[6] = {
    { PKM_PARAM_IV_HP, 31 },    { PKM_PARAM_IV_ATTACK, 31 },    { PKM_PARAM_IV_DEFENSE, 31 },
    { PKM_PARAM_IV_SPEED, 31 }, { PKM_PARAM_IV_SP_ATTACK, 31 }, { PKM_PARAM_IV_SP_DEFENSE, 31 },
};

BOOL ScriptCommand_Pokemon_PokemonPartySetIV(VM *vm, FieldScriptEnv *env) {
    u16 index = ScriptReadAny(vm, env);
    u16 param = ScriptReadAny(vm, env);
    u16 value = ScriptReadAny(vm, env);
    u32 i;

    for (i = 0; i < 6; i++) {
        if (param == iv_set[i].param) {
            if (value <= iv_set[i].max) {
                PartyPkm *pkm;
                if (CheckGetPartyPokemon(env, index, &pkm) == TRUE) {
                    PokeParty_SetParam(pkm, param, value);
                    PokeParty_RecalcStats(pkm);
                }
            }
            return FALSE;
        }
    }
    return FALSE;
}

// The parameters ScriptCommand_Pokemon_PokemonPartyGetParam may read
static const u8 stats_list[20] = {
    PKM_PARAM_SPECIES,   PKM_PARAM_ITEM,      PKM_PARAM_ABILITY,    PKM_PARAM_REGION,       PKM_PARAM_FATEFUL_ENCOUNTER,
    PKM_PARAM_SEX,       PKM_PARAM_FORM,      PKM_PARAM_NATURE,     PKM_PARAM_IS_NICKNAMED, PKM_PARAM_ORIGIN_GAME,
    PKM_PARAM_MET_LEVEL, PKM_PARAM_OT_GENDER, PKM_PARAM_LEVEL,      PKM_PARAM_ATTACK,       PKM_PARAM_DEFENSE,
    PKM_PARAM_SPEED,     PKM_PARAM_SP_ATTACK, PKM_PARAM_SP_DEFENSE, PKM_PARAM_N_POKEMON,    PKM_PARAM_HP,
};

BOOL ScriptCommand_Pokemon_PokemonPartyGetParam(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u16 index = ScriptReadAny(vm, env);
    u16 param = ScriptReadAny(vm, env);
    u32 i;

    for (i = 0; i < 20; i++) {
        if (param == stats_list[i]) {
            *result = GetScriptPokemonStat(env, index, param);
            return FALSE;
        }
    }
    *result = 0;
    return FALSE;
}

BOOL ScriptCommand_Pokemon_BoxAdd(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    HeapID heapId;
    u16 *result;
    u16 species;
    u16 form;
    u16 level;
    BoxPkmCreateParams params;

    FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    GameData_GetParty(gameData);
    GetGameDataPlayerInfo(gameData);
    result = ScriptReadVar(vm, env);
    species = ScriptReadAny(vm, env);
    form = ScriptReadAny(vm, env);
    level = ScriptReadAny(vm, env);
    params.heapId = heapId;
    params.species = species;
    params.form = form;
    params.level = level;
    params.item = 0;
    params.ability = 2;
    params.sex = 2;
    params.param1C = 2;
    params.ball = 4;
    *result = GameData_AddBoxPkm(gameData, &params);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_BoxAddEx(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    HeapID heapId;
    u16 *result;
    u16 species;
    u16 form;
    u16 level;
    u16 ability;
    u16 sex;
    u16 param1C;
    u16 item;
    u16 ball;
    BoxPkmCreateParams params;

    FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    GameData_GetParty(gameData);
    GetGameDataPlayerInfo(gameData);
    result = ScriptReadVar(vm, env);
    species = ScriptReadAny(vm, env);
    form = ScriptReadAny(vm, env);
    level = ScriptReadAny(vm, env);
    ability = ScriptReadAny(vm, env);
    sex = ScriptReadAny(vm, env);
    param1C = ScriptReadAny(vm, env);
    item = ScriptReadAny(vm, env);
    ball = ScriptReadAny(vm, env);
    params.heapId = heapId;
    params.species = species;
    params.form = form;
    params.level = level;
    params.item = item;
    params.ability = ability;
    if (params.ability >= POKEMON_ABILITY_HIDDEN)
        params.ability = 2;
    params.sex = sex;
    if (params.sex >= 3)
        params.sex = 2;
    params.param1C = param1C;
    if (params.param1C >= 3)
        params.param1C = 2;
    params.ball = ball;
    *result = GameData_AddBoxPkm(gameData, &params);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_PokemonPartyAddEgg(VM *vm, FieldScriptEnv *env) {
    GameData *gameData;
    HeapID heapId;
    PokeParty *party;
    PlayerInfo *playerInfo;
    u16 *result;
    u16 species;
    u16 form;
    PartyPkm *pkm;
    StrBuf *name;
    PersonalData *personal;
    u32 cycles;

    FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    party = GameData_GetParty(gameData);
    playerInfo = GetGameDataPlayerInfo(gameData);
    result = ScriptReadVar(vm, env);
    species = ScriptReadAny(vm, env);
    form = ScriptReadAny(vm, env);
    if (PokeParty_GetCapacity(party) <= PokeParty_GetPkmCount(party)) {
        *result = FALSE;
        return FALSE;
    }
    pkm = PokeParty_NewTempPkm(species, 1, (u64)-1, heapId);
    PokeParty_SetParam(pkm, PKM_PARAM_FORM, form);
    name = copyTrainerNameToNewStrbuf((const u16 *)GetGameDataPlayerInfo(gameData), heapId);
    PokeParty_SetParam(pkm, PKM_PARAM_OT_NAME, (u32)name);
    GFL_StrBufFree(name);
    personal = PML_PersonalLoad(PokeParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL),
                                PokeParty_GetParam(pkm, PKM_PARAM_FORM, NULL), heapId);
    cycles = PML_PersonalGetParam(personal, PERSONAL_HATCH_CYCLES);
    PML_PersonalFree(personal);
    PokeParty_SetParam(pkm, PKM_PARAM_HAPPINESS, cycles);
    PokeParty_SetParam(pkm, PKM_PARAM_IS_EGG, 1);
    name = GFL_MsgDataLoadStrbufNew(g_PMLSpeciesNamesResident, SPECIES_EGG);
    PokeParty_SetParam(pkm, PKM_PARAM_NICKNAME, (u32)name);
    GFL_StrBufFree(name);
    PokeParty_RecalcStats(pkm);
    PokeParty_SetupMetData(pkm, 5, playerInfo, 0xea63, heapId);
    PokeParty_AddPkm(party, pkm);
    GFL_HeapFree(pkm);
    *result = TRUE;
    return FALSE;
}

PartyPkm *GameData_MakeBoxPkm(GameData *gameData, BoxPkmCreateParams *params) {
    PlayerInfo *playerInfo;
    u32 trainerId;
    u32 pid;
    PartyPkm *pkm;
    u16 zoneId;
    u16 placeName;

    playerInfo = GetGameDataPlayerInfo(gameData);
    trainerId = getIDAsUInt(GetGameDataPlayerInfo(gameData));
    pid = PML_GenPID(trainerId, (u16)params->species, (u16)params->form, params->sex, params->ability, params->param1C);
    pkm = PokeParty_NewPkm((u16)params->species, (u16)params->level, trainerId, PKM_IVS_RANDOM, pid, params->heapId);
    PokeParty_ChangeForme(pkm, params->form);
    PokeParty_SetParam(pkm, PKM_PARAM_ITEM, params->item);
    if (params->hiddenAbility != 0) {
        PokeParty_SetHiddenAbil(pkm, params->species, params->form);
    }
    if (GetItemParam((u16)params->ball, ITEM_PARAM_KIND, params->heapId) == ITEM_KIND_BALL) {
        PokeParty_SetParam(pkm, PKM_PARAM_POKEBALL, PML_ItemGetMonsBallID((u16)params->ball));
    }
    zoneId = PlayerState_GetZoneID(GameData_GetPlayerState(gameData));
    placeName = ZoneData_GetPlaceNameID(zoneId);
    PokeParty_SetupMetData(pkm, 0, playerInfo, placeName, params->heapId);
    PokeParty_RecalcStats(pkm);
    return pkm;
}

BOOL GameData_AddBoxPkm(GameData *gameData, BoxPkmCreateParams *params) {
    BoxSaveAccessor *boxes;
    PartyPkm *pkm;
    BoxPkm *boxPkm;
    PokeDexSave *dex;

    boxes = GameData_GetBoxSaveAccessor(gameData);
    if ((int)howManyTotalPokesAreInBoxes(boxes) >= 720) {
        return FALSE;
    }
    pkm = GameData_MakeBoxPkm(gameData, params);
    boxPkm = PokeParty_ToBoxPkm(pkm);
    BoxSaveAccessor_InsertPkm(boxes, boxPkm);
    dex = GameData_GetPokedex(gameData);
    addPkmToDex(dex, pkm);
    GFL_HeapFree(pkm);
    return TRUE;
}

BOOL addPkmToParty(GameData *gameData, BoxPkmCreateParams *params) {
    PokeParty *party;
    int capacity;
    PartyPkm *pkm;
    PokeDexSave *dex;

    party = GameData_GetParty(gameData);
    capacity = PokeParty_GetCapacity(party);
    if (capacity <= PokeParty_GetPkmCount(party)) {
        return FALSE;
    }
    pkm = GameData_MakeBoxPkm(gameData, params);
    PokeParty_AddPkm(party, pkm);
    dex = GameData_GetPokedex(gameData);
    addPkmToDex(dex, pkm);
    GFL_HeapFree(pkm);
    return TRUE;
}

BOOL ScriptCommand_Pokemon_MoneyAdd(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    GameData_GetPlayerState(gameData);
    u32 amount = ScriptReadAny(vm, env);
    TrainerGameInfoSave *info = getTrainerCardDataBlkAddress(gameData);
    addCashToTotal(info, amount);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_MoneySub(VM *vm, FieldScriptEnv *env) {
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    GameData_GetPlayerState(gameData);
    u32 amount = ScriptReadAny(vm, env);
    TrainerGameInfoSave *info = getTrainerCardDataBlkAddress(gameData);
    subCashFromTotal(info, amount);
    return FALSE;
}

BOOL ScriptCommand_Pokemon_MoneyCheck(VM *vm, FieldScriptEnv *env) {
    u16 *result = ScriptReadVar(vm, env);
    u32 amount = ScriptReadAny(vm, env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    GameData_GetPlayerState(gameData);
    TrainerGameInfoSave *info = getTrainerCardDataBlkAddress(gameData);
    *result = amount <= getCash(info);
    return FALSE;
}
