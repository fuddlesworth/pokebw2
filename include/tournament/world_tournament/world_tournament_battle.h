#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_BATTLE_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_BATTLE_H

#include "types.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "tournament/world_tournament/world_tournament.h"

// wbt_battle.c, overlay 134, which the ROM names: the Pokémon World Tournament's rounds, their opponents and battles

// The two possible picks from each side's party.
enum {
    WORLD_TOURNAMENT_PICK_PLAYER_FIRST = 0,
    WORLD_TOURNAMENT_PICK_PLAYER_SECOND = 1,
    WORLD_TOURNAMENT_PICK_OPPONENT_FIRST = 2,
    WORLD_TOURNAMENT_PICK_OPPONENT_SECOND = 3,
};

// The Trainer's lines, including the stadium announcement and both kinds of battle result.
enum {
    WORLD_TOURNAMENT_TRAINER_LINE_FIRST_ROUND = 0,
    WORLD_TOURNAMENT_TRAINER_LINE_SECOND_ROUND = 1,
    WORLD_TOURNAMENT_TRAINER_LINE_FINAL_ROUND = 2,
    WORLD_TOURNAMENT_TRAINER_LINE_DEFEAT = 3,
    WORLD_TOURNAMENT_TRAINER_LINE_VICTORY = 4,
    WORLD_TOURNAMENT_TRAINER_LINE_AFTER_DEFEAT = 5,
    WORLD_TOURNAMENT_TRAINER_LINE_AFTER_VICTORY = 6,
    WORLD_TOURNAMENT_TRAINER_LINE_INTRODUCTION = 7,
    WORLD_TOURNAMENT_TRAINER_LINE_COUNT = 8,
};

void WorldTournamentBattle_SwapPickedPokemon(WorldTournamentSystem *sys);
void WorldTournamentBattle_ResetPicks(WorldTournamentSystem *sys);
void WorldTournamentBattle_SetPick(WorldTournamentSystem *sys, u32 index, u8 value);
void WorldTournamentBattle_RandomPick(WorldTournamentSystem *sys, u32 index);
u8 WorldTournamentBattle_GetPick(WorldTournamentSystem *sys, u32 index);
WorldTournamentPartyList *WorldTournamentBattle_CreatePartyList(FieldScriptEnv *env, WorldTournamentSystem *sys);
void WorldTournamentBattle_ShowPartyList(WorldTournamentPartyList *work);
void WorldTournamentBattle_ClosePartyList(WorldTournamentPartyList *work);
void WorldTournamentBattle_FreePartyList(WorldTournamentPartyList *work);
void WorldTournamentBattle_MakeOpponentParty(WorldTournamentSystem *sys, GameSystem *gsys,
                                             const WorldTournamentEntrant *opponent);
// The battle of the current round, which overlay 22 starts, and its end and freeing
BattleSetup *WorldTournamentBattle_SetupBattle(WorldTournamentSystem *sys, GameSystem *gsys);
void WorldTournamentBattle_FreeBattle(WorldTournamentSystem *sys, BattleSetup *setup);
u8 WorldTournamentBattle_GetRoundRemaining(WorldTournamentSystem *sys, u16 round);
void WorldTournamentBattle_EndBattle(WorldTournamentSystem *sys, GameData *gameData, BattleSetup *setup);
// The player's opponent in the current round
WorldTournamentEntrant *WorldTournamentBattle_GetOpponent(WorldTournamentSystem *sys);
u32 WorldTournamentBattle_GetOpponentFlag(WorldTournamentSystem *sys);
u16 WorldTournamentBattle_GetOpponentObjCode(WorldTournamentSystem *sys);
// The opponent's name
void WorldTournamentBattle_GetOpponentName(WorldTournamentSystem *sys, StringBuf *stringBuffer);
void WorldTournamentBattle_LoadOpponentLine(WorldTournamentSystem *sys, int index, StringBuf *stringBuffer);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_BATTLE_H
