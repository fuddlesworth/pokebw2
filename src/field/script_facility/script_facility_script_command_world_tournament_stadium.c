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
    GFL_WordSetLoadStr(
        wordSet, index,
        getPtrToRivalName(getHollow_RivalData(GameData_GetSaveControl(FieldScriptEnv_GetGameData(env)))));
}

// Puts the species of a Pokémon of the party in a word of the script's WordSet
static void WorldTournamentStadium_LoadPartySpeciesName(FieldScriptEnv *env, PokeParty *party, u8 slot, u32 index) {
    WordSet *wordSet = ScriptWork_GetWordSet(FieldScriptEnv_GetScriptWork(env));

    setPartyPokemonSpeciesNameToStrbuf(wordSet, index, PokeParty_GetPkm(party, slot));
}

BOOL Scrcmd_WbtStadium_GetOpponentObjCode(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u16 *var = ScriptReadVar(vm, env);

    *var = WbtBattle_GetOpponentObjCode(sys);
    return FALSE;
}

BOOL Scrcmd_WbtStadium_ShowOpponentLine(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u16 message = ScriptReadAny(vm, env);
    u16 value = ScriptReadAny(vm, env);
    StrBuf *stringBuffer = ScriptWork_GetMainStrBuf(work);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    StrBuf *text = ScriptWork_GetAltStrBuf(work);

    WbtBattle_LoadOpponentLine(sys, message, text);
    WorldTournamentStadium_LoadRivalName(env, wordSet, 1);
    GFL_WordSetFormatStrbuf(wordSet, stringBuffer, text);
    return CallFieldActorMessageDisplayStringBuf(vm, env, stringBuffer, value, 0, 0);
}

BOOL Scrcmd_WbtStadium_CallBattle(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    GameData *gameData = FieldScriptEnv_GetGameData(env);
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u16 *var = ScriptReadVar(vm, env);

    GameData_SetLastBtlResult(gameData, 1);
    WbtSystem_SetResultVar(sys, var);
    ScriptWork_CallEvent(work, GameEvent_CreateOverlayDelegate(gsys, OVERLAY_ID(22), EventWbtBattle_Create, sys));
    return TRUE;
}

BOOL Scrcmd_WbtStadium_ShowOpponentLine7(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    StrBuf *stringBuffer = ScriptWork_GetMainStrBuf(work);
    u16 value = ScriptReadAny(vm, env);
    WbtSystem *sys = WbtCmd_GetSystem(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    StrBuf *text = ScriptWork_GetAltStrBuf(work);

    WbtBattle_LoadOpponentLine(sys, WBT_TRAINER_LINE_INTRODUCTION, text);
    WorldTournamentStadium_LoadRivalName(env, wordSet, 1);
    GFL_WordSetFormatStrbuf(wordSet, stringBuffer, text);
    return loadMessageBox(vm, env, stringBuffer, 0, value);
}

// Puts the opponent's name in a word of the script's WordSet
BOOL Scrcmd_WbtStadium_WordSetOpponentName(VM *vm, FieldScriptEnv *env) {
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    WordSet *wordSet = ScriptWork_GetWordSet(work);
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u8 index = VM_Read8(vm);
    u32 gender = WbtBattle_GetOpponentFlag(sys);
    StrBuf *stringBuffer = ScriptWork_GetAltStrBuf(work);

    WbtBattle_GetOpponentName(sys, stringBuffer);
    GFL_WordSetSetStrbuf(wordSet, index, stringBuffer, gender, 1, 2);
    return FALSE;
}

// Makes the opponent's party
BOOL Scrcmd_WbtStadium_MakeOpponentParty(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    WbtSystem *sys = WbtCmd_GetSystem(env);
    WbtEntrant *opponent = WbtBattle_GetOpponent(sys);

    switch (WbtSystem_GetTournament(sys)) {
    case 12:
    case 13:
        WbtParty_MakeOpponentParty(sys);
        break;
    default:
        WbtBattle_MakeOpponentParty(sys, gsys, opponent);
        break;
    }
    return FALSE;
}

BOOL Scrcmd_WbtStadium_GetRoundRemaining(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u16 round = WbtSystem_GetRound(sys);
    u16 *var = ScriptReadVar(vm, env);
    u8 value = WbtBattle_GetRoundRemaining(sys, round);

    if (value == WbtSystem_GetEntryCount(sys)) {
        value = 0xff;
    }
    *var = value;
    return FALSE;
}

BOOL Scrcmd_WbtStadium_ShowPartyList(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);
    WbtPartyList *work = WbtBattle_CreatePartyList(env, sys);

    WbtSystem_SetPartyList(sys, work);
    WbtBattle_ShowPartyList(work);
    return FALSE;
}

BOOL Scrcmd_WbtStadium_ClosePartyList(VM *vm, FieldScriptEnv *env) {
    WbtPartyList *work = WbtSystem_GetPartyList(WbtCmd_GetSystem(env));

    WbtBattle_ClosePartyList(work);
    WbtBattle_FreePartyList(work);
    return FALSE;
}

BOOL Scrcmd_WbtStadium_ResetPicks(VM *vm, FieldScriptEnv *env) {
    WbtBattle_ResetPicks(WbtCmd_GetSystem(env));
    return FALSE;
}

BOOL Scrcmd_WbtStadium_RandomPick(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);

    WbtBattle_RandomPick(sys, ScriptReadAny(vm, env));
    return FALSE;
}

BOOL Scrcmd_WbtStadium_SetPick(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u16 index = ScriptReadAny(vm, env);

    WbtBattle_SetPick(sys, index, ScriptReadAny(vm, env));
    return FALSE;
}

// Puts the species of one of the Pokémon that WbtBattle_GetPick picks in a word of the script's WordSet
BOOL Scrcmd_WbtStadium_WordSetPickSpecies(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);
    u8 index = VM_Read8(vm);
    u16 which = ScriptReadAny(vm, env);
    u8 slot = WbtBattle_GetPick(sys, which);
    PokeParty *party;

    if (which <= 1) {
        party = WbtSystem_GetPlayerParty(sys);
    } else {
        party = WbtSystem_GetOpponentParty(sys);
    }
    WorldTournamentStadium_LoadPartySpeciesName(env, party, slot, index);
    return FALSE;
}

// Adds each Pokémon of the party to the list menu
BOOL Scrcmd_WbtStadium_ListPartyPokemon(VM *vm, FieldScriptEnv *env) {
    WbtSystem *sys = WbtCmd_GetSystem(env);
    ScriptWork *work = FieldScriptEnv_GetScriptWork(env);
    StrBuf *stringBuffer = ScriptWork_GetMainStrBuf(work);
    StrBuf *text = ScriptWork_GetAltStrBuf(work);
    int count = WbtSystem_GetEntryCount(sys);
    PokeParty *party = WbtSystem_GetOpponentParty(sys);
    u8 picked1 = WbtBattle_GetPick(sys, WBT_PICK_OPPONENT_FIRST);
    u8 picked2 = WbtBattle_GetPick(sys, WBT_PICK_OPPONENT_SECOND);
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

BOOL Scrcmd_WbtStadium_Dummy(VM *vm, FieldScriptEnv *env) {
    return FALSE;
}

BOOL Scrcmd_WbtStadium_SwapPickedPokemon(VM *vm, FieldScriptEnv *env) {
    WbtBattle_SwapPickedPokemon(WbtCmd_GetSystem(env));
    return FALSE;
}

BOOL Scrcmd_WbtStadium_SetNamePlates(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameData *gameData;
    HeapID heapId;
    ScriptWork *work;
    Field *field;
    WbtSystem *sys;
    u16 trainerClass;
    StrBuf *name;
    StrBuf *playerName;
    StrBuf *stringBuffer;
    u16 playerClass;
    u8 mode;

    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    heapId = FieldScriptEnv_GetHeapID(env);
    work = FieldScriptEnv_GetScriptWork(env);
    field = GSYS_GetField(gsys);
    sys = WbtCmd_GetSystem(env);
    mode = ScriptReadAny(vm, env);
    trainerClass = WbtEntrant_GetTrainerClass(WbtBattle_GetOpponent(sys));
    playerClass = WbtEntrant_GetTrainerClass(WbtSystem_GetPlayerEntrant(sys));
    switch (mode) {
    case WBT_STADIUM_NAMES_BOTH:
        name = ScriptWork_GetAltStrBuf(work);
        stringBuffer = GFL_StrBufCreate(16, heapId);
        WbtBattle_GetOpponentName(sys, stringBuffer);
        GFL_StrBufClear(name);
        GFL_StrBufUncompress(name, stringBuffer);
        GFL_StrBufFree(stringBuffer);
        playerName = copyTrainerNameToNewStrbuf(GetGameDataPlayerInfo(gameData)->name, heapId);
        break;
    case WBT_STADIUM_NAMES_PLAYER: {
        PlayerInfo *playerInfo = GetGameDataPlayerInfo(gameData);

        name = ScriptWork_GetAltStrBuf(work);
        textCopy(playerInfo->name, name);
        playerName = NULL;
        trainerClass = playerClass;
        playerClass = 0;
        break;
    }
    case WBT_STADIUM_NAMES_OPPONENT:
        name = ScriptWork_GetAltStrBuf(work);
        stringBuffer = GFL_StrBufCreate(16, heapId);
        WbtBattle_GetOpponentName(sys, stringBuffer);
        GFL_StrBufClear(name);
        GFL_StrBufUncompress(name, stringBuffer);
        GFL_StrBufFree(stringBuffer);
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
    WbtStadiumGimmick_SetNames(field, mode, name, playerName, trainerClass, playerClass);
    if (playerName != NULL) {
        GFL_StrBufFree(playerName);
    }
    return FALSE;
}

BOOL Scrcmd_WbtStadium_ShowPortraits(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys = FieldScriptEnv_GetGameSystem(env);
    Field *field;
    u8 mode;

    FieldScriptEnv_GetGameData(env);
    FieldScriptEnv_GetHeapID(env);
    field = GSYS_GetField(gsys);
    WbtCmd_GetSystem(env);
    mode = ScriptReadAny(vm, env);
    WbtStadiumGimmick_ShowPortraits(field, mode);
    return FALSE;
}

BOOL Scrcmd_WbtStadium_LoadPortraitScene(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u8 position = ScriptReadAny(vm, env);
    u8 side = ScriptReadAny(vm, env);

    if (position >= WBT_STADIUM_PORTRAIT_POSITION_COUNT) {
        return FALSE;
    }
    WbtStadiumGimmick_LoadPortraitScene(field, position, side);
    return FALSE;
}

BOOL Scrcmd_WbtStadium_PlayStadiumIntro(VM *vm, FieldScriptEnv *env) {
    WbtStadiumGimmick_PlayIntro(GSYS_GetField(FieldScriptEnv_GetGameSystem(env)));
    return FALSE;
}

BOOL Scrcmd_WbtStadium_SwitchLights(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u8 which = ScriptReadAny(vm, env);
    u8 pair = ScriptReadAny(vm, env);

    WbtStadiumGimmick_SwitchLights(field, which, pair);
    return FALSE;
}

BOOL Scrcmd_WbtStadium_PlayCrowd(VM *vm, FieldScriptEnv *env) {
    Field *field = GSYS_GetField(FieldScriptEnv_GetGameSystem(env));
    u8 value = ScriptReadAny(vm, env);

    WbtStadiumGimmick_PlayCrowd(field, value);
    return FALSE;
}
