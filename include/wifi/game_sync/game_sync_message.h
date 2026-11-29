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

GameSyncMessage *GameSyncMessage_Create(HeapID heapId, u32 messageFile);
void GameSyncMessage_Main(GameSyncMessage *msg);
void GameSyncMessage_Free(GameSyncMessage *msg);
// Prints the loaded string, at once or a character at a time
void GameSyncMessage_PrintLoaded(GameSyncMessage *msg, BOOL now);
// Prints a message: GameSyncMessage_PrintStream a character at a time, GameSyncMessage_Print at once
void GameSyncMessage_PrintStream(GameSyncMessage *msg, u32 messageId);
void GameSyncMessage_Print(GameSyncMessage *msg, u32 messageId);
// Loads a message with a Pokémon's nickname as word 0 and a number as word 1, to print
void GameSyncMessage_FormatPokemonNumber(GameSyncMessage *msg, u32 messageId, s32 number, PartyPkm *pkm);
BOOL GameSyncMessage_IsPrintFinished(GameSyncMessage *msg);
void GameSyncMessage_ClearMessage(GameSyncMessage *msg);
AppTaskMenu *GameSyncMessage_CreateYesNumber(GameSyncMessage *msg, int pos);
void GameSyncMessage_LoadString(GameSyncMessage *msg, u32 messageId);
// The info window, with the loaded string, at a row and height of its own or the default ones
void GameSyncMessage_PrintInfoAt(GameSyncMessage *msg, int y, int height);
void GameSyncMessage_PrintInfo(GameSyncMessage *msg);
void GameSyncMessage_ClearInfo(GameSyncMessage *msg);
void GameSyncMessage_StartWaitIcon(GameSyncMessage *msg);
// Writes a Game Sync ID as its 10 characters
void GameSyncMessage_FormatGameSyncId(GameSyncMessage *msg, u32 id);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_MESSAGE_H
