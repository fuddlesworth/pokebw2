#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DOWNLOAD_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DOWNLOAD_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Game Sync's download of a file from the Dream World's server (gsync_download.c), through NitroDWC's download
// library. Only one exists at a time. The asynchronous calls return whether they started

GameSyncDownload *GameSyncDownload_Create(HeapID heapId, u32 size);
void GameSyncDownload_Free(GameSyncDownload *dl);
void *GameSyncDownload_GetBuffer(GameSyncDownload *dl);
BOOL GameSyncDownload_Init(GameSyncDownload *dl);
// Whether the last call ended without an error, or with one or by timing out
BOOL GameSyncDownload_IsSucceeded(GameSyncDownload *dl);
BOOL GameSyncDownload_IsFailed(GameSyncDownload *dl);
// Sets the attributes the files are listed by: a string and a number
BOOL GameSyncDownload_SetAttribute(GameSyncDownload *dl, const char *attr1, int attr2);
void GameSyncDownload_ResetTimer(GameSyncDownload *dl);
BOOL GameSyncDownload_GetFileList(GameSyncDownload *dl);
BOOL GameSyncDownload_GetFile(GameSyncDownload *dl);
BOOL GameSyncDownload_Cleanup(GameSyncDownload *dl);
void GameSyncDownload_Main(GameSyncDownload *dl);
u32 GameSyncDownload_GetFileSize(GameSyncDownload *dl);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DOWNLOAD_H
