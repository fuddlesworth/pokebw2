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
LocalXtransceiverBG *LocalXtransceiverBG_Create(GameData *gameData, HeapID heapId, u32 swapPalette);
void LocalXtransceiverBG_Free(LocalXtransceiverBG *bg);

// A sequence of functions with a step each, until one ends it
typedef void (*LocalXtransceiverSequenceFunction)(LocalXtransceiverSequence *seq, int *step, void *work);

LocalXtransceiverSequence *LocalXtransceiverSequence_Create(void *work, LocalXtransceiverSequenceFunction func,
                                                            HeapID heapId);
void LocalXtransceiverSequence_Free(LocalXtransceiverSequence *seq);
void LocalXtransceiverSequence_Main(LocalXtransceiverSequence *seq);
BOOL LocalXtransceiverSequence_IsEnd(LocalXtransceiverSequence *seq);
void LocalXtransceiverSequence_SetNext(LocalXtransceiverSequence *seq, LocalXtransceiverSequenceFunction func);
void LocalXtransceiverSequence_End(LocalXtransceiverSequence *seq);

// The list of the party on the lower screen, of which the player picks a Pokémon
struct LocalXtransceiverPokemonSelectSetup {
    LocalXtransceiverMessage *message;
    CellActorUnit *unit;
    PokemonParty *party;
};

// The results of the list
enum {
    LOCAL_XTRANSCEIVER_POKEMON_SELECT_NONE,
    LOCAL_XTRANSCEIVER_POKEMON_SELECT_DECIDE,
    LOCAL_XTRANSCEIVER_POKEMON_SELECT_CANCEL,
};

LocalXtransceiverPokemonSelect *LocalXtransceiverPokemonSelect_Create(const LocalXtransceiverPokemonSelectSetup *setup,
                                                                      HeapID heapId);
void LocalXtransceiverPokemonSelect_Free(LocalXtransceiverPokemonSelect *select);
void LocalXtransceiverPokemonSelect_Main(LocalXtransceiverPokemonSelect *select);
void LocalXtransceiverPokemonSelect_SetActive(LocalXtransceiverPokemonSelect *select, BOOL active);
void LocalXtransceiverPokemonSelect_Restart(LocalXtransceiverPokemonSelect *select);
u32 LocalXtransceiverPokemonSelect_GetResult(LocalXtransceiverPokemonSelect *select);
PartyPkm *LocalXtransceiverPokemonSelect_GetPkm(LocalXtransceiverPokemonSelect *select);

// The menu of topics on the lower screen
struct LocalXtransceiverMenuSetup {
    LocalXtransceiverMessage *message;
    CellActorUnit *unit;
    MessageData *messageData;
    u32 items[LOCAL_XTRANSCEIVER_TOPIC_MAX];
    u32 count;
    u32 cursor;
};

LocalXtransceiverMenu *LocalXtransceiverMenu_Create(const LocalXtransceiverMenuSetup *setup, HeapID heapId);
void LocalXtransceiverMenu_Free(LocalXtransceiverMenu *menu);
void LocalXtransceiverMenu_Main(LocalXtransceiverMenu *menu);
BOOL LocalXtransceiverMenu_IsEnd(LocalXtransceiverMenu *menu);
u32 LocalXtransceiverMenu_GetSelected(LocalXtransceiverMenu *menu);

// The touch bar of the lower screen with its return button, which the B button presses as well

LocalXtransceiverReturnBar *LocalXtransceiverReturnBar_Create(CellActorUnit *unit, HeapID heapId);
void LocalXtransceiverReturnBar_Free(LocalXtransceiverReturnBar *bar);
void LocalXtransceiverReturnBar_Main(LocalXtransceiverReturnBar *bar);
BOOL LocalXtransceiverReturnBar_IsPressed(LocalXtransceiverReturnBar *bar);
// Whether the button's animation of being pressed is over
BOOL LocalXtransceiverReturnBar_IsAnimEnd(LocalXtransceiverReturnBar *bar);

// The input of a list by the keys or the touch screen, whichever the player used last. The cursor shows only with
// the keys

// What the callbacks of the input return
enum {
    LOCAL_XTRANSCEIVER_INPUT_NONE,
    // The cursor moved, or the touch only picked an entry
    LOCAL_XTRANSCEIVER_INPUT_MOVE,
    LOCAL_XTRANSCEIVER_INPUT_DECIDE,
};

struct LocalXtransceiverKeyTouchSetup {
    void *work;
    int (*touch)(void *work);
    int (*key)(void *work);
    // Draws the list with or without its cursor
    void (*draw)(void *work, BOOL touchMode);
};

LocalXtransceiverKeyTouch *LocalXtransceiverKeyTouch_Create(const LocalXtransceiverKeyTouchSetup *setup, HeapID heapId);
void LocalXtransceiverKeyTouch_Free(LocalXtransceiverKeyTouch *input);
void LocalXtransceiverKeyTouch_Main(LocalXtransceiverKeyTouch *input);
BOOL LocalXtransceiverKeyTouch_IsDecided(LocalXtransceiverKeyTouch *input);

#endif // POKEBW2_COMMUNICATION_XTRANSCEIVER_LOCAL_LOCAL_UTIL_H
