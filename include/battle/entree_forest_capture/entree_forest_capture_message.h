#ifndef POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_MESSAGE_H
#define POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_MESSAGE_H

// Overlay 172's pdc_msg.c, the Entree Forest capture's message window on the bottom screen: a message with
// the Pokémon's or the player's name, printed at once or a character at a time, that fades in and out

#include "types.h"
#include "battle/entree_forest_capture/entree_forest_capture_capture.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/game/game_config.h"

typedef struct PdcMessage PdcMessage;

// Overlay 172
PdcMessage *PdcMessage_Create(Font *font, const Config *config, TCBExManager *tcbManager, HeapID heapId);
void PdcMessage_Free(PdcMessage *msg);
// The messages: "The Pokémon your Pokémon saw in the dream appeared!", "What will the player do?", "Come here,
// Pokémon!", "Yes! Pokémon has joined your party!" and "The player left...". Each starts the window's fade in
void PdcMessage_StartSawDream(PdcMessage *msg, PdcWork *pdc);
void PdcMessage_StartWhatWill(PdcMessage *msg, PdcWork *pdc);
void PdcMessage_StartComeHere(PdcMessage *msg, PdcWork *pdc);
void PdcMessage_StartJoinedParty(PdcMessage *msg, PdcWork *pdc);
void PdcMessage_StartLeft(PdcMessage *msg, PdcWork *pdc);
// Runs a frame of the message, which returns whether it is done
BOOL PdcMessage_Step(PdcMessage *msg);
// Starts fading the window out, and whether that is done
void PdcMessage_StartHide(PdcMessage *msg);
BOOL PdcMessage_IsHideDone(PdcMessage *msg);
// Whether the message has finished printing, once
BOOL PdcMessage_ConsumeFinished(PdcMessage *msg);

#endif // POKEBW2_BATTLE_ENTREE_FOREST_CAPTURE_ENTREE_FOREST_CAPTURE_MESSAGE_H
