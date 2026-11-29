#ifndef POKEBW2_POKESTAR_POKESTAR_EVENT_POKESTAR_H
#define POKEBW2_POKESTAR_POKESTAR_EVENT_POKESTAR_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_proc_system.h"
#include "pokestar/pokestar_book.h"
#include "pokestar/pokestar_briefing.h"
#include "pokestar/pokestar_record_monitor.h"
#include "pokestar/pokestar_select_screen.h"
#include "struct_decls.h"

// Overlay 23's event_pokewood.c, which runs Pokéstar Studios' movies for its script plugin (overlay 62)

#define OVERLAY_EVENT_POKESTAR OVERLAY_ID(23)

// The two sides in a movie cast file, separate from the source of the player's cast
enum {
    POKESTAR_CAST_SIDE_PLAYER = 0,
    POKESTAR_CAST_SIDE_OPPONENT = 1,
};

// The cast of one side of a movie as a party
void EventPokestar_CreateCastParty(PlayerInfo *playerInfo, PokemonParty *dest, HeapID heapId, u32 movie, u32 side);
void EventPokestar_CreateCastPartyFromSave(PlayerInfo *playerInfo, PokemonParty *dest, HeapID heapId, u32 movie,
                                           u32 side);
// Unlocks the movies whose conditions the player now meets, after the movie was filmed with the result and score
void EventPokestar_UnlockMovies(PokestarSave *save, GameData *gameData, u32 movie, u32 result, s32 score);
// How the movie unlocks
enum {
    POKESTAR_UNLOCK_NONE = 0,
    POKESTAR_UNLOCK_PREVIOUS_HIT = 1,
    POKESTAR_UNLOCK_EVENT_FLAG = 2,
    POKESTAR_UNLOCK_MIN_GRADE = 3,
    POKESTAR_UNLOCK_HIGH_SCORE = 4,
    POKESTAR_UNLOCK_ALL_PREVIOUS_HITS = 5,
    POKESTAR_UNLOCK_FIRST_MOVIE_WATCHED = 6,
    POKESTAR_UNLOCK_HIT_AND_EVENT_FLAG = 7,
};

u8 EventPokestar_GetUnlockKind(u32 movie);

// Events for GameEvent_CreateOverlayDelegate
GameEvent *EventPokestar_CreateFilmEvent(GameSystem *gsys, void *args);
GameEvent *EventPokestar_CreateWatchSlotEvent(GameSystem *gsys, void *args);
GameEvent *EventPokestar_CreateWatchBlockEvent(GameSystem *gsys, void *args);
GameEvent *EventPokestar_CreateMoviePickerEvent(GameSystem *gsys, void *args);
GameEvent *EventPokestar_CreateMenuEvent(GameSystem *gsys, void *args);
GameEvent *EventPokestar_CreateCastSelectEvent(GameSystem *gsys, void *args);
GameEvent *EventPokestar_CreateScreenEvent(GameSystem *gsys, void *args);

#endif // POKEBW2_POKESTAR_POKESTAR_EVENT_POKESTAR_H
