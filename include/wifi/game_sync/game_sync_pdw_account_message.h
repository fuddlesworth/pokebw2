#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_MESSAGE_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_MESSAGE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Dream World account screens' messages (pdwacc_message.c): the message window and an info window on the touch
// screen, the yes/no menu, and the Game Sync ID on the top screen. The parameter types are guessed from this file's
// code

// Where PdwAccMessage_CreateYesNumber puts the menu
#define PDW_ACCOUNT_YESNO_POSITION_UPPER 0
#define PDW_ACCOUNT_YESNO_POSITION_LOWER 1

PdwAccMessage *PdwAccMessage_Create(HeapID heapId, u32 messageFile);
void PdwAccMessage_Main(PdwAccMessage *msg);
void PdwAccMessage_Free(PdwAccMessage *msg);
// Prints a message a character at a time
void PdwAccMessage_PrintStream(PdwAccMessage *msg, u32 messageId);
void PdwAccMessage_StartWaitIcon(PdwAccMessage *msg);
BOOL PdwAccMessage_IsPrintFinished(PdwAccMessage *msg);
void PdwAccMessage_ClearMessage(PdwAccMessage *msg);
AppTaskMenu *PdwAccMessage_CreateYesNumber(PdwAccMessage *msg, int pos);
void PdwAccMessage_PrintInfo(PdwAccMessage *msg, u32 messageId);
void PdwAccMessage_ClearInfo(PdwAccMessage *msg);
// Shows a Game Sync ID as its 10 characters, under its label. Both callers pass the ID again as the third argument,
// which is unused
void PdwAccMessage_ShowGameSyncId(PdwAccMessage *msg, u32 id, u32 unused);
void PdwAccMessage_ClearGameSyncId(PdwAccMessage *msg);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_PDW_ACCOUNT_MESSAGE_H
