// The ROM names this file scrcmd_fld_battle.c.
// The script commands that check the party and the Battle Box against a battle's regulation, list the Pokémon it
// allows, and let the player pick which team enters. The name is the ROM's own, from GFL_HeapAllocate's file
// argument. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/regulations.h"
#include "field/map/map.h"
#include "field/script/script.h"
#include "field/script/script_command_field_battle.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_word_set.h"

#define REGULATION_SPECIES_COUNT 686
#define REGULATION_LIST_MAX 32

typedef struct {
    GameSystem *gsys;
    Field *field;
    PartySelectList *select;
    PokemonParty *party;
    PokemonParty *battleBoxParty;
    // Set when the team fails the regulation, which PartySelectList refuses
    u8 partyIneligible;
    u8 battleBoxIneligible;
    u16 heapId;
    u16 *result;
} TeamSelectEvent;

static u16 Regulation_SetCaughtSpeciesWords(GameData *gameData, WordSet *wordSet, u16 regulationId, HeapID heapId);
static u16 *Regulation_ListCaughtSpecies(Regulation *regulation, GameData *gameData, u16 *count, HeapID heapId);
static BOOL TeamSelect_CheckTeams(GameSystem *gsys, u32 pickFromParty, Regulation *regulation, u32 *partyResult,
                                  u32 *battleBoxResult, u16 *result, HeapID heapId);
static GameEvent *TeamSelectEvent_Create(GameSystem *gsys, u32 partyResult, u32 battleBoxResult, u16 *result,
                                         HeapID heapId);
static GameEventReturnCode TeamSelectEvent_Callback(GameEvent *event, u32 *state, void *data);

// Set the words to the species of the regulation that the player has caught; their count
BOOL ScriptCommand_FieldBattle_RegisterAllowedSpecies(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    u16 regulationId = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);

    *result = Regulation_SetCaughtSpeciesWords(gameData, wordSet, regulationId, FieldScriptEnv_GetHeapID(env));
    return FALSE;
}

// Let the player pick the team for a battle under the regulation
BOOL ScriptCommand_FieldBattle_CheckPartyRegulation(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    u16 regulationId = ScriptReadAny(vm, env);
    u16 *result = ScriptReadVar(vm, env);
    HeapID heapId = FieldScriptEnv_GetHeapID(env);
    Regulation *regulation = PokemonRegulation_LoadNew(regulationId, heapId);
    GameEvent *event = Regulation_CreatePartyCheckTask(gsys,
                                                       regulationId == REGULATION_BATTLE_SUBWAY_SINGLE ||
                                                           regulationId == REGULATION_BATTLE_SUBWAY_DOUBLE ||
                                                           regulationId == REGULATION_BATTLE_SUBWAY_MULTI,
                                                       regulation, result, heapId);

    GFL_HeapFree(regulation);
    if (event == NULL) {
        return FALSE;
    }
    ScriptWork_CallEvent(work, event);
    return TRUE;
}

static u16 Regulation_SetCaughtSpeciesWords(GameData *gameData, WordSet *wordSet, u16 regulationId, HeapID heapId) {
    u16 i;
    u16 *species;
    u16 count = 0;
    Regulation *regulation = PokemonRegulation_LoadNew(regulationId, heapId);

    species = Regulation_ListCaughtSpecies(regulation, gameData, &count, heapId);
    for (i = 0; i < count; i++) {
        WordSet_LoadSpeciesName(wordSet, i, species[i]);
    }
    GFL_HeapFree(species);
    GFL_HeapFree(regulation);
    return count;
}

// The species the regulation lists that the player has caught, at most 32
static u16 *Regulation_ListCaughtSpecies(Regulation *regulation, GameData *gameData, u16 *count, HeapID heapId) {
    int i = 0;
    PokemonDexSave *pokedex;
    u16 *species;

    *count = 0;
    pokedex = GameData_GetPokedex(gameData);
    species =
        GFL_HeapAllocate(HEAPID_TAIL(heapId), REGULATION_LIST_MAX * sizeof(u16), TRUE, "scrcmd_fld_battle.c", 172);
    for (; i < REGULATION_SPECIES_COUNT; i++) {
        if ((1 << (i % 8)) & regulation->bannedSpecies[i / 8] && PokemonDex_IsCaught(pokedex, i)) {
            if (*count >= REGULATION_LIST_MAX) {
                break;
            }
            species[(*count)++] = i;
        }
    }
    return species;
}

GameEvent *Regulation_CreatePartyCheckTask(GameSystem *gsys, u32 pickFromParty, Regulation *regulation, u16 *result,
                                           HeapID heapId) {
    u32 partyResult;
    u32 battleBoxResult;

    if (TeamSelect_CheckTeams(gsys, pickFromParty, regulation, &partyResult, &battleBoxResult, result, heapId) ==
        TRUE) {
        return TeamSelectEvent_Create(gsys, partyResult, battleBoxResult, result, heapId);
    }
    return NULL;
}

// Check the party and the Battle Box against the regulation, only whether a team can be picked from each when
// pickFromParty is set; whether the player has to pick between them
static BOOL TeamSelect_CheckTeams(GameSystem *gsys, u32 pickFromParty, Regulation *regulation, u32 *partyResult,
                                  u32 *battleBoxResult, u16 *result, HeapID heapId) {
    u32 failFlags = 0;
    GameData *gameData = GSYS_GetGameData(gsys);
    PokemonParty *party;
    BattleBoxSave *battleBox;
    PokemonParty *battleBoxParty;

    failFlags = 0;
    party = GameData_GetParty(gameData);
    *result = TEAM_SELECT_NONE;
    if (pickFromParty) {
        *partyResult = PokemonRegulation_CheckPartyCanEnter(regulation, party);
    } else {
        *partyResult = PokemonRegulation_CheckParty(regulation, party, &failFlags);
    }
    battleBox = getBattleBox(GameData_GetSaveControl(gameData));
    if (BattleBoxSave_HasPkm(battleBox) == TRUE) {
        failFlags = 0;
        battleBoxParty = convertBoxedPokemonSetToParty(battleBox, heapId);
        if (pickFromParty) {
            *battleBoxResult = PokemonRegulation_CheckPartyCanEnter(regulation, battleBoxParty);
        } else {
            *battleBoxResult = PokemonRegulation_CheckParty(regulation, battleBoxParty, &failFlags);
        }
        if (battleBoxParty != NULL) {
            GFL_HeapFree(battleBoxParty);
        }
    } else {
        if (*partyResult != REGULATION_RESULT_OK) {
            *result = TEAM_SELECT_NONE;
        } else {
            *result = TEAM_SELECT_PARTY;
        }
        return FALSE;
    }
    if (*partyResult != REGULATION_RESULT_OK && *battleBoxResult != REGULATION_RESULT_OK) {
        *result = TEAM_SELECT_NONE;
        return FALSE;
    }
    return TRUE;
}

u32 Regulation_CheckTeams(GameSystem *gsys, u32 pickFromParty, Regulation *regulation, HeapID heapId) {
    u32 partyResult;
    u32 battleBoxResult;
    u16 result;

    return TeamSelect_CheckTeams(gsys, pickFromParty, regulation, &partyResult, &battleBoxResult, &result, heapId);
}

static GameEvent *TeamSelectEvent_Create(GameSystem *gsys, u32 partyResult, u32 battleBoxResult, u16 *result,
                                         HeapID heapId) {
    GameEvent *event;
    TeamSelectEvent *select;
    PokemonParty *battleBoxParty;
    GameData *gameData = GSYS_GetGameData(gsys);
    PokemonParty *party = GameData_GetParty(gameData);
    BattleBoxSave *battleBox = getBattleBox(GameData_GetSaveControl(gameData));

    if (BattleBoxSave_HasPkm(battleBox) == TRUE) {
        battleBoxParty = convertBoxedPokemonSetToParty(battleBox, heapId);
        event = GameEvent_Create(gsys, NULL, TeamSelectEvent_Callback, sizeof(TeamSelectEvent));
        select = GameEvent_GetData(event);
        select->gsys = gsys;
        select->field = GSYS_GetField(gsys);
        select->result = result;
        select->heapId = heapId;
        select->party = party;
        select->battleBoxParty = battleBoxParty;
        select->partyIneligible = partyResult != REGULATION_RESULT_OK;
        select->battleBoxIneligible = battleBoxResult != REGULATION_RESULT_OK ? TRUE : FALSE;
    } else {
        return NULL;
    }
    return event;
}

// The steps of the team select: open the party select list, then wait for the choice
enum {
    TEAM_SELECT_STEP_OPEN,
    TEAM_SELECT_STEP_WAIT,
};

static GameEventReturnCode TeamSelectEvent_Callback(GameEvent *event, u32 *state, void *data) {
    TeamSelectEvent *select = data;
    u32 ineligible;

    switch (*state) {
    case TEAM_SELECT_STEP_OPEN:
        select->select = PartySelectList_Create(select->field, select->party, select->battleBoxParty,
                                                select->partyIneligible, select->battleBoxIneligible, select->heapId);
        (*state)++;
        break;
    case TEAM_SELECT_STEP_WAIT:
        if (PartySelectList_Main(select->select)) {
            *select->result = PartySelectList_Delete(select->select, &ineligible);
            if (ineligible == TRUE) {
                *select->result = TEAM_SELECT_NONE;
            }
            GFL_HeapFree(select->battleBoxParty);
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}
