#include "types.h"
#include "field/script/script.h"
#include "field/script/script_command_message.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/ui/ui_word_set.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_battle.h"
#include "tournament/world_tournament/world_tournament_event_world_tournament.h"
#include "tournament/world_tournament/world_tournament_script_command_world_tournament.h"
#include "tournament/world_tournament/world_tournament_stadium_gimmick.h"

// The commands of the Pokémon World Tournament's stadium (plugin 7) that overlay 55 doesn't have

// Puts the rival's name in a word of the WordSet
static void WorldTournamentStadium_LoadRivalName(FieldScriptEnv *env, WordSet *wordSet, u32 index) {
    GFL_WordSetLoadString(
        wordSet, index,
        getPtrToRivalName(getHollow_RivalData(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)))));
}

// Puts the species of a Pokémon of the party in a word of the script's WordSet
static void WorldTournamentStadium_LoadPartySpeciesName(FieldScriptEnv *env, PokemonParty *party, u8 slot, u32 index) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));

    setPartyPokemonSpeciesNameToStringBuffer(wordSet, index, PokemonParty_GetPkm(party, slot));
}

BOOL ScriptCommand_WorldTournamentStadium_GetOpponentObjCode(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 *var = ScriptReadVar(vm, env);

    *var = WorldTournamentBattle_GetOpponentObjCode(sys);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_ShowOpponentLine(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 message = ScriptReadAny(vm, env);
    u16 value = ScriptReadAny(vm, env);
    StringBuf *stringBuffer = ScriptWork_GetMainStringBuf(work);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    StringBuf *text = ScriptWork_GetAltStringBuf(work);

    WorldTournamentBattle_LoadOpponentLine(sys, message, text);
    WorldTournamentStadium_LoadRivalName(env, wordSet, 1);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, text);
    return CallFieldActorMessageDisplayStringBuf(vm, env, stringBuffer, value, 0, 0);
}

BOOL ScriptCommand_WorldTournamentStadium_CallBattle(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 *var = ScriptReadVar(vm, env);

    GameData_SetLastBattleResult(gameData, 1);
    WorldTournamentSystem_SetResultVar(sys, var);
    ScriptWork_CallEvent(work,
                         GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(22), EventWorldTournamentBattle_Create, sys));
    return TRUE;
}

BOOL ScriptCommand_WorldTournamentStadium_ShowOpponentLine7(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    StringBuf *stringBuffer = ScriptWork_GetMainStringBuf(work);
    u16 value = ScriptReadAny(vm, env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    StringBuf *text = ScriptWork_GetAltStringBuf(work);

    WorldTournamentBattle_LoadOpponentLine(sys, WORLD_TOURNAMENT_TRAINER_LINE_INTRODUCTION, text);
    WorldTournamentStadium_LoadRivalName(env, wordSet, 1);
    GFL_WordSetFormatStringBuffer(wordSet, stringBuffer, text);
    return loadMessageBox(vm, env, stringBuffer, 0, value);
}

// Puts the opponent's name in a word of the script's WordSet
BOOL ScriptCommand_WorldTournamentStadium_WordSetOpponentName(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u8 index = VM_Read8(vm);
    u32 gender = WorldTournamentBattle_GetOpponentFlag(sys);
    StringBuf *stringBuffer = ScriptWork_GetAltStringBuf(work);

    WorldTournamentBattle_GetOpponentName(sys, stringBuffer);
    GFL_WordSetSetStringBuffer(wordSet, index, stringBuffer, gender, 1, 2);
    return FALSE;
}

// Makes the opponent's party
BOOL ScriptCommand_WorldTournamentStadium_MakeOpponentParty(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    WorldTournamentEntrant *opponent = WorldTournamentBattle_GetOpponent(sys);

    switch (WorldTournamentSystem_GetTournament(sys)) {
    case 12:
    case 13:
        WorldTournamentParty_MakeOpponentParty(sys);
        break;
    default:
        WorldTournamentBattle_MakeOpponentParty(sys, gsys, opponent);
        break;
    }
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_GetRoundRemaining(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 round = WorldTournamentSystem_GetRound(sys);
    u16 *var = ScriptReadVar(vm, env);
    u8 value = WorldTournamentBattle_GetRoundRemaining(sys, round);

    if (value == WorldTournamentSystem_GetEntryCount(sys)) {
        value = 0xff;
    }
    *var = value;
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_ShowPartyList(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    WorldTournamentPartyList *work = WorldTournamentBattle_CreatePartyList(env, sys);

    WorldTournamentSystem_SetPartyList(sys, work);
    WorldTournamentBattle_ShowPartyList(work);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_ClosePartyList(VM *vm, FieldScriptEnv *env) {
    WorldTournamentPartyList *work = WorldTournamentSystem_GetPartyList(WorldTournamentCommand_GetSystem(env));

    WorldTournamentBattle_ClosePartyList(work);
    WorldTournamentBattle_FreePartyList(work);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_ResetPicks(VM *vm, FieldScriptEnv *env) {
    WorldTournamentBattle_ResetPicks(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_RandomPick(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);

    WorldTournamentBattle_RandomPick(sys, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_SetPick(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u16 index = ScriptReadAny(vm, env);

    WorldTournamentBattle_SetPick(sys, index, ScriptReadAny(vm, env));
    return FALSE;
}

// Puts the species of one of the Pokémon that WorldTournamentBattle_GetPick picks in a word of the script's WordSet
BOOL ScriptCommand_WorldTournamentStadium_WordSetPickSpecies(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    u8 index = VM_Read8(vm);
    u16 which = ScriptReadAny(vm, env);
    u8 slot = WorldTournamentBattle_GetPick(sys, which);
    PokemonParty *party;

    if (which <= 1) {
        party = WorldTournamentSystem_GetPlayerParty(sys);
    } else {
        party = WorldTournamentSystem_GetOpponentParty(sys);
    }
    WorldTournamentStadium_LoadPartySpeciesName(env, party, slot, index);
    return FALSE;
}

// Adds each Pokémon of the party to the list menu
BOOL ScriptCommand_WorldTournamentStadium_ListPartyPokemon(VM *vm, FieldScriptEnv *env) {
    WorldTournamentSystem *sys = WorldTournamentCommand_GetSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    StringBuf *stringBuffer = ScriptWork_GetMainStringBuf(work);
    StringBuf *text = ScriptWork_GetAltStringBuf(work);
    int count = WorldTournamentSystem_GetEntryCount(sys);
    PokemonParty *party = WorldTournamentSystem_GetOpponentParty(sys);
    u8 picked1 = WorldTournamentBattle_GetPick(sys, WORLD_TOURNAMENT_PICK_OPPONENT_FIRST);
    u8 picked2 = WorldTournamentBattle_GetPick(sys, WORLD_TOURNAMENT_PICK_OPPONENT_SECOND);
    int i;
    u32 message;
    u16 value;

    for (i = 0; i < count; i++) {
        value = i;
        message = 54;
        if (i == picked1 || i == picked2) {
            value = count;
            message = 55;
        }
        WorldTournamentStadium_LoadPartySpeciesName(env, party, i, 0);
        AddItemToListMenu(env, message, LIST_MENU_DESCRIPTION_NONE, value, stringBuffer, text);
    }
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_Dummy(VM *vm, FieldScriptEnv *env) {
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_SwapPickedPokemon(VM *vm, FieldScriptEnv *env) {
    WorldTournamentBattle_SwapPickedPokemon(WorldTournamentCommand_GetSystem(env));
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_SetNamePlates(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameData *gameData;
    HeapID heapId;
    ScriptWork *work;
    Field *field;
    WorldTournamentSystem *sys;
    u16 trainerClass;
    StringBuf *name;
    StringBuf *playerName;
    StringBuf *stringBuffer;
    u16 playerClass;
    u8 mode;

    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    work = FieldScriptEnv_GetScriptWork(env);
    field = GSYS_GetField(gsys);
    sys = WorldTournamentCommand_GetSystem(env);
    mode = ScriptReadAny(vm, env);
    trainerClass = WorldTournamentEntrant_GetTrainerClass(WorldTournamentBattle_GetOpponent(sys));
    playerClass = WorldTournamentEntrant_GetTrainerClass(WorldTournamentSystem_GetPlayerEntrant(sys));
    switch (mode) {
    case WORLD_TOURNAMENT_STADIUM_NAMES_BOTH:
        name = ScriptWork_GetAltStringBuf(work);
        stringBuffer = GFL_StringBufCreate(16, heapId);
        WorldTournamentBattle_GetOpponentName(sys, stringBuffer);
        GFL_StringBufClear(name);
        GFL_StringBufUncompress(name, stringBuffer);
        GFL_StringBufFree(stringBuffer);
        playerName = copyTrainerNameToNewStringBuffer(GetGameDataPlayerInfo(gameData)->name, heapId);
        break;
    case WORLD_TOURNAMENT_STADIUM_NAMES_PLAYER: {
        PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);

        name = ScriptWork_GetAltStringBuf(work);
        textCopy(playerInfo->name, name);
        playerName = NULL;
        trainerClass = playerClass;
        playerClass = 0;
        break;
    }
    case WORLD_TOURNAMENT_STADIUM_NAMES_OPPONENT:
        name = ScriptWork_GetAltStringBuf(work);
        stringBuffer = GFL_StringBufCreate(16, heapId);
        WorldTournamentBattle_GetOpponentName(sys, stringBuffer);
        GFL_StringBufClear(name);
        GFL_StringBufUncompress(name, stringBuffer);
        GFL_StringBufFree(stringBuffer);
        playerName = NULL;
        playerClass = 0;
        break;
    default:
        name = NULL;
        playerName = NULL;
        trainerClass = 0;
        playerClass = 0;
        break;
    }
    WorldTournamentStadiumGimmick_SetNames(field, mode, name, playerName, trainerClass, playerClass);
    if (playerName != NULL) {
        GFL_StringBufFree(playerName);
    }
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_ShowPortraits(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field;
    u8 mode;

    FieldScriptEnv_GetGameData(env);
    FieldScriptEnv_GetHeapID(env);
    field = GSYS_GetField(gsys);
    WorldTournamentCommand_GetSystem(env);
    mode = ScriptReadAny(vm, env);
    WorldTournamentStadiumGimmick_ShowPortraits(field, mode);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_LoadPortraitScene(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u8 position = ScriptReadAny(vm, env);
    u8 side = ScriptReadAny(vm, env);

    if (position >= WORLD_TOURNAMENT_STADIUM_PORTRAIT_POSITION_COUNT) {
        return FALSE;
    }
    WorldTournamentStadiumGimmick_LoadPortraitScene(field, position, side);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_PlayStadiumIntro(VM *vm, FieldScriptEnv *env) {
    WorldTournamentStadiumGimmick_PlayIntro(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_SwitchLights(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u8 which = ScriptReadAny(vm, env);
    u8 pair = ScriptReadAny(vm, env);

    WorldTournamentStadiumGimmick_SwitchLights(field, which, pair);
    return FALSE;
}

BOOL ScriptCommand_WorldTournamentStadium_PlayCrowd(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u8 value = ScriptReadAny(vm, env);

    WorldTournamentStadiumGimmick_PlayCrowd(field, value);
    return FALSE;
}
