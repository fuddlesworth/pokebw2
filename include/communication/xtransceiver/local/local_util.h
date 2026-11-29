#ifndef POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_UTIL_H
#define POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_UTIL_H

#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_person.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// local_tvt_util.c

// The part of the day by the season's hours of light
u32 LocalXtransceiverUtil_GetTime(GameData *gameData);
// The backgrounds of both screens
LocalTvtBG *LocalXtransceiverBG_Create(GameData *gameData, HeapID heapId, u32 swapPalette);
void LocalXtransceiverBG_Free(LocalTvtBG *bg);

// A sequence of functions with a step each, until one ends it
typedef void (*LocalXtransceiverSequenceFunction)(LocalTvtSeq *seq, int *step, void *work);

LocalTvtSeq *LocalXtransceiverSequence_Create(void *work, LocalXtransceiverSequenceFunction func, HeapID heapId);
void LocalXtransceiverSequence_Free(LocalTvtSeq *seq);
void LocalXtransceiverSequence_Main(LocalTvtSeq *seq);
BOOL LocalXtransceiverSequence_IsEnd(LocalTvtSeq *seq);
void LocalXtransceiverSequence_SetNext(LocalTvtSeq *seq, LocalXtransceiverSequenceFunction func);
void LocalXtransceiverSequence_End(LocalTvtSeq *seq);

// The list of the party on the lower screen, of which the player picks a Pokémon
struct LocalTvtPokeSelectSetup {
    LocalTvtMessage *message;
    CellActorUnit *unit;
    PokeParty *party;
};

// The results of the list
enum {
    LOCAL_XTRANSCEIVER_POKEMON_SELECT_NONE,
    LOCAL_XTRANSCEIVER_POKEMON_SELECT_DECIDE,
    LOCAL_XTRANSCEIVER_POKEMON_SELECT_CANCEL,
};

LocalTvtPokeSelect *LocalXtransceiverPokemonSelect_Create(const LocalTvtPokeSelectSetup *setup, HeapID heapId);
void LocalXtransceiverPokemonSelect_Free(LocalTvtPokeSelect *select);
void LocalXtransceiverPokemonSelect_Main(LocalTvtPokeSelect *select);
void LocalXtransceiverPokemonSelect_SetActive(LocalTvtPokeSelect *select, BOOL active);
void LocalXtransceiverPokemonSelect_Restart(LocalTvtPokeSelect *select);
u32 LocalXtransceiverPokemonSelect_GetResult(LocalTvtPokeSelect *select);
PartyPkm *LocalXtransceiverPokemonSelect_GetPkm(LocalTvtPokeSelect *select);

// The menu of topics on the lower screen
struct LocalTvtMenuSetup {
    LocalTvtMessage *message;
    CellActorUnit *unit;
    MsgData *messageData;
    u32 items[LOCAL_XTRANSCEIVER_TOPIC_MAX];
    u32 count;
    u32 cursor;
};

LocalTvtMenu *LocalXtransceiverMenu_Create(const LocalTvtMenuSetup *setup, HeapID heapId);
void LocalXtransceiverMenu_Free(LocalTvtMenu *menu);
void LocalXtransceiverMenu_Main(LocalTvtMenu *menu);
BOOL LocalXtransceiverMenu_IsEnd(LocalTvtMenu *menu);
u32 LocalXtransceiverMenu_GetSelected(LocalTvtMenu *menu);

// The touch bar of the lower screen with its return button, which the B button presses as well

LocalTvtReturnBar *LocalXtransceiverReturnBar_Create(CellActorUnit *unit, HeapID heapId);
void LocalXtransceiverReturnBar_Free(LocalTvtReturnBar *bar);
void LocalXtransceiverReturnBar_Main(LocalTvtReturnBar *bar);
BOOL LocalXtransceiverReturnBar_IsPressed(LocalTvtReturnBar *bar);
// Whether the button's animation of being pressed is over
BOOL LocalXtransceiverReturnBar_IsAnimEnd(LocalTvtReturnBar *bar);

// The input of a list by the keys or the touch screen, whichever the player used last. The cursor shows only with
// the keys

// What the callbacks of the input return
enum {
    LOCAL_XTRANSCEIVER_INPUT_NONE,
    // The cursor moved, or the touch only picked an entry
    LOCAL_XTRANSCEIVER_INPUT_MOVE,
    LOCAL_XTRANSCEIVER_INPUT_DECIDE,
};

struct LocalTvtKeyTouchSetup {
    void *work;
    int (*touch)(void *work);
    int (*key)(void *work);
    // Draws the list with or without its cursor
    void (*draw)(void *work, BOOL touchMode);
};

LocalTvtKeyTouch *LocalXtransceiverKeyTouch_Create(const LocalTvtKeyTouchSetup *setup, HeapID heapId);
void LocalXtransceiverKeyTouch_Free(LocalTvtKeyTouch *input);
void LocalXtransceiverKeyTouch_Main(LocalTvtKeyTouch *input);
BOOL LocalXtransceiverKeyTouch_IsDecided(LocalTvtKeyTouch *input);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_UTIL_H
