#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_MESSAGE_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_MESSAGE_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Game Sync's messages (gsync_message.c): the message window and an info window below it on the touch screen,
// and the yes/no menu

// Where GameSyncMessage_CreateYesNumber puts the menu
#define GAME_SYNC_YESNO_POSITION_UPPER 0
#define GAME_SYNC_YESNO_POSITION_LOWER 1

GSyncMessage *GameSyncMessage_Create(HeapID heapId, u32 messageFile);
void GameSyncMessage_Main(GSyncMessage *msg);
void GameSyncMessage_Free(GSyncMessage *msg);
// Prints the loaded string, at once or a character at a time
void GameSyncMessage_PrintLoaded(GSyncMessage *msg, BOOL now);
// Prints a message: GameSyncMessage_PrintStream a character at a time, GameSyncMessage_Print at once
void GameSyncMessage_PrintStream(GSyncMessage *msg, u32 messageId);
void GameSyncMessage_Print(GSyncMessage *msg, u32 messageId);
// Loads a message with a Pokémon's nickname as word 0 and a number as word 1, to print
void GameSyncMessage_FormatPokemonNumber(GSyncMessage *msg, u32 messageId, s32 number, PartyPkm *pkm);
BOOL GameSyncMessage_IsPrintFinished(GSyncMessage *msg);
void GameSyncMessage_ClearMessage(GSyncMessage *msg);
AppTaskMenu *GameSyncMessage_CreateYesNumber(GSyncMessage *msg, int pos);
void GameSyncMessage_LoadString(GSyncMessage *msg, u32 messageId);
// The info window, with the loaded string, at a row and height of its own or the default ones
void GameSyncMessage_PrintInfoAt(GSyncMessage *msg, int y, int height);
void GameSyncMessage_PrintInfo(GSyncMessage *msg);
void GameSyncMessage_ClearInfo(GSyncMessage *msg);
void GameSyncMessage_StartWaitIcon(GSyncMessage *msg);
// Writes a Game Sync ID as its 10 characters
void GameSyncMessage_FormatGameSyncId(GSyncMessage *msg, u32 id);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_MESSAGE_H
