#ifndef POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_MESSAGE_H
#define POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_MESSAGE_H

// Overlay 172's pdc_msg.c, the Entree Forest capture's message window on the bottom screen: a message with
// the Pokémon's or the player's name, printed at once or a character at a time, that fades in and out

#include "types.h"
#include "battle/entree_forest_capture/entree_forest_capture_capture.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/game/game_config.h"

typedef struct EntreeForestCaptureMessage EntreeForestCaptureMessage;

// Overlay 172
EntreeForestCaptureMessage *EntreeForestCaptureMessage_Create(Font *font, const Config *config,
                                                              TCBExManager *tcbManager, HeapID heapId);
void EntreeForestCaptureMessage_Free(EntreeForestCaptureMessage *msg);
// The messages: "The Pokémon your Pokémon saw in the dream appeared!", "What will the player do?", "Come here,
// Pokémon!", "Yes! Pokémon has joined your party!" and "The player left...". Each starts the window's fade in
void EntreeForestCaptureMessage_StartSawDream(EntreeForestCaptureMessage *msg,
                                              EntreeForestCaptureWork *entreeForestCapture);
void EntreeForestCaptureMessage_StartWhatWill(EntreeForestCaptureMessage *msg,
                                              EntreeForestCaptureWork *entreeForestCapture);
void EntreeForestCaptureMessage_StartComeHere(EntreeForestCaptureMessage *msg,
                                              EntreeForestCaptureWork *entreeForestCapture);
void EntreeForestCaptureMessage_StartJoinedParty(EntreeForestCaptureMessage *msg,
                                                 EntreeForestCaptureWork *entreeForestCapture);
void EntreeForestCaptureMessage_StartLeft(EntreeForestCaptureMessage *msg,
                                          EntreeForestCaptureWork *entreeForestCapture);
// Runs a frame of the message, which returns whether it is done
BOOL EntreeForestCaptureMessage_Step(EntreeForestCaptureMessage *msg);
// Starts fading the window out, and whether that is done
void EntreeForestCaptureMessage_StartHide(EntreeForestCaptureMessage *msg);
BOOL EntreeForestCaptureMessage_IsHideDone(EntreeForestCaptureMessage *msg);
// Whether the message has finished printing, once
BOOL EntreeForestCaptureMessage_ConsumeFinished(EntreeForestCaptureMessage *msg);

#endif // POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_MESSAGE_H
