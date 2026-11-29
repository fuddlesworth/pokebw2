#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DISPLAY_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DISPLAY_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Game Sync's screens (gsync_disp.c): the BGs, the actors, the Pokémon sent's icon, the wave and the progress gauge
// of the top screen, and the items and Pokémon of the Dream World that drift down it. The parameter types are guessed
// from this file's code

// The floating items, and after them the floating Pokémon
#define GAME_SYNC_DISPLAY_FLOAT_ITEM_COUNT 20
#define GAME_SYNC_DISPLAY_FLOAT_POKEMON_COUNT 10

GameSyncDisplay *GameSyncDisplay_Create(HeapID heapId);
void GameSyncDisplay_Main(GameSyncDisplay *disp);
void GameSyncDisplay_Free(GameSyncDisplay *disp);
// The actor on the touch screen
void GameSyncDisplay_CreateSubActor(GameSyncDisplay *disp);
// The actors of the top screen, one for each of their sequences
void GameSyncDisplay_CreateActor(GameSyncDisplay *disp, int index);
void GameSyncDisplay_SetActorSequence(GameSyncDisplay *disp, int index, int sequence);
void GameSyncDisplay_SetActorCallback(GameSyncDisplay *disp, int index, const CellActorCallback *callback);
void GameSyncDisplay_DeleteActor(GameSyncDisplay *disp, int index);
// The icon of the Pokémon sent to the Dream World, and its animations
void GameSyncDisplay_PokemonIconSequence2(GameSyncDisplay *disp);
void GameSyncDisplay_CreatePokemonIcon(GameSyncDisplay *disp, BoxPkm *pkm, u32 surface);
void GameSyncDisplay_StartPokemonIcon(GameSyncDisplay *disp);
void GameSyncDisplay_PokemonIconSequence1(GameSyncDisplay *disp);
// The top screen's wave, and its fade in or out
void GameSyncDisplay_StartWave(GameSyncDisplay *disp);
void GameSyncDisplay_StartFade(GameSyncDisplay *disp, BOOL fadeIn);
// Fills the progress gauge to percent
void GameSyncDisplay_SetProgress(GameSyncDisplay *disp, int percent);
void GameSyncDisplay_UpdateFloats(GameSyncDisplay *disp);
// The Pokémon and items that drift down the screen, whose graphics GameSyncDisplay_LoadFloatGraphics then loads
void GameSyncDisplay_SetFloatPokemon(GameSyncDisplay *disp, int index, int species, int form, int sex);
void GameSyncDisplay_SetFloatItem(GameSyncDisplay *disp, int index, u16 item);
void GameSyncDisplay_LoadFloatGraphics(GameSyncDisplay *disp);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DISPLAY_H
