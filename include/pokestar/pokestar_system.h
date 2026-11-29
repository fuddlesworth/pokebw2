#ifndef POKEBW2_POKESTAR_POKESTAR_SYSTEM_H
#define POKEBW2_POKESTAR_POKESTAR_SYSTEM_H

#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "constants/arc.h"
#include "gfl/heap/heap.h"
#include "pml/pml_pokemon_regulation.h"
#include "pokestar/pokestar_book.h"
#include "pokestar/pokestar_record_monitor.h"
#include "pokestar/pokestar_select_screen.h"
#include "struct_decls.h"
#include "system/save_data/save_data_pokestar.h"

// Pokéstar Studios' state while the player makes a movie, in overlay 62 with its script plugin (plugin 10). Overlay
// 23's event_pokewood.c runs the movie

typedef struct {
    u32 unk0;
    u16 scoreMultiplier;
    // How many Pokémon take part in the movie's battle
    s16 castCount;
    u16 director;
    u8 unkA[0xe];
    u16 maleFilmTrainerClass;
    u16 maleWatchTrainerClass;
    u16 femaleFilmTrainerClass;
} PokestarMovie;

struct PokestarSystem {
    HeapID heapId;
    u8 unk2[6];
    // The party slots, from 1, of the Pokémon picked for the movie
    u8 castSlots[6];
    u16 listIndex;
    u16 listResult;
    // The movie's rules, whose unk3 is how many Pokémon take part
    Regulation regulation;
    u8 extraRuleType;
    u8 extraRuleBanMoves;
    u16 extraRuleMove;
    u16 movie;
    u16 *resultVar;
    u16 usePlayerCast;
    u16 saveSlot;
    PokestarBlock *pokestarBlk;
    PokestarRecord record;
    u32 studioEnding;
    // The series of each slot's movie, from event_pokewood.c's slotInfo, for PokestarSave_PushLastSeries
    u8 slotSeries[8];
};

// pokewood_system.c
PokestarSystem *PokestarSystem_Create(HeapID heapId);
void PokestarSystem_Free(PokestarSystem *sys);
void PokestarSystem_SetCastFromPokemonList(PokestarSystem *sys, const PokemonListParam *param);
void PokestarSystem_SetupPokemonList(PokestarSystem *sys, GameData *gameData, PokemonListParam *param);
void PokestarSystem_SetupPokemonStatus(PokestarSystem *sys, GameData *gameData, PokemonStatusParam *param);
void PokestarSystem_SetResultVar(PokestarSystem *sys, u16 *var);
u16 *PokestarSystem_GetResultVar(PokestarSystem *sys);
void PokestarSystem_SetUsePlayerCast(PokestarSystem *sys, u16 value);
u16 PokestarSystem_GetUsePlayerCast(PokestarSystem *sys);
void PokestarSystem_SetMovie(PokestarSystem *sys, int movie);
u16 PokestarSystem_GetMovie(PokestarSystem *sys);
void PokestarSystem_SetSaveSlot(PokestarSystem *sys, u16 value);
u16 PokestarSystem_GetSaveSlot(PokestarSystem *sys);
PokestarBlock *PokestarSystem_GetPokestarBlk(PokestarSystem *sys);
void PokestarSystem_CopyCast(PokestarSystem *sys, GameData *gameData, PokemonParty *party);
void PokestarSystem_SetResultFlag(PokestarSystem *sys, GameData *gameData, u32 movie, u32 result);
void Pokestar_CheckMedals(GameData *gameData);
void PokestarSystem_SetRecord(PokestarSystem *sys, const BattleSetup *setup, u32 movie);
void PokestarSystem_KeepBestRecord(GameData *gameData, PokestarSystem *sys);
void PokestarSystem_RecordScore(GameData *gameData, PokestarSystem *sys);
void PokestarSystem_AddGradePoints(GameData *gameData, PokestarSystem *sys, u32 result, u32 slot);
void PokestarSystem_UpdateCastFame(GameData *gameData, PokestarSystem *sys);
void PokestarSystem_PushLastSeries(GameData *gameData, PokestarSystem *sys, u32 slot);
void PokestarSystem_SetSlotInfo(PokestarSystem *sys, const u8 *src);

// pokewood_setup.c: the parameters of overlay 23's events, which the caller frees once the event has them
PokestarBookParam *PokestarSetup_CreateBookParam(HeapID heapId, GameSystem *gsys, u16 *var);
void PokestarSetup_FreeBookParam(PokestarBookParam *param);
// mode is a PKWD_SELECTSCREEN_MODE_*
PokestarSelectScreenParam *PokestarSetup_CreateMenuParam(HeapID heapId, GameSystem *gsys, u16 mode, u16 *var);
void PokestarSetup_FreeMenuParam(PokestarSelectScreenParam *param);
PokestarRecordMonitorParam *PokestarSetup_CreateRecordMonitorParam(HeapID heapId, GameSystem *gsys);
void PokestarSetup_FreeRecordMonitorParam(PokestarRecordMonitorParam *param);
GameEvent *EventPokestarSave_Create(GameSystem *gsys, u16 *var);

#endif // POKEBW2_POKESTAR_POKESTAR_SYSTEM_H
