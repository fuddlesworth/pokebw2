#ifndef POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_MAKE_MATCH_H
#define POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_MAKE_MATCH_H

#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "struct_decls.h"

// wbt_makematch.c, overlay 135, which the ROM names: the Pokémon World Tournament's entrance (zone 192), which
// script plugin 6 drives: the entry and the party the player enters with

void WorldTournamentMakeMatch_Make(WbtSystem *sys, GameData *gameData);
// The Battle Points for winning the tournament
u8 WorldTournamentMakeMatch_GetBattlePoints(WbtSystem *sys);
u32 WorldTournamentMakeMatch_CountDownloads(WbtSystem *sys, GameData *gameData);
void WorldTournamentMakeMatch_LoadDownload(WbtSystem *sys, GameData *gameData);
// Takes the picks from overlay 22's party screen
void WorldTournamentMakeMatch_ReadPick(WbtSystem *sys, PokemonListParam *param);
// The party the player enters the tournament with
PokeParty *WorldTournamentMakeMatch_GetParty(WbtSystem *sys, GameData *gameData);
// Copies the Battle Box's party, if it has one, to the system
void WorldTournamentMakeMatch_LoadBattleBoxParty(WbtSystem *sys, GameData *gameData);
// Fill in overlay 22's party screen and summary screen for picking the Pokémon to enter
void WorldTournamentMakeMatch_SetupPokemonList(WbtSystem *sys, GameData *gameData, PokemonListParam *param);
void WorldTournamentMakeMatch_SetupPokemonStatus(WbtSystem *sys, GameData *gameData, PokemonStatusParam *param);

#endif // POKEBW2_TOURNAMENT_WORLD_TOURNAMENT_WORLD_TOURNAMENT_MAKE_MATCH_H
