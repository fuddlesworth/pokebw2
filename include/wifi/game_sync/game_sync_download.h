#ifndef POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DOWNLOAD_H
#define POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DOWNLOAD_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// Game Sync's download of a file from the Dream World's server (gsync_download.c), through NitroDWC's download
// library. Only one exists at a time. The asynchronous calls return whether they started

GSyncDownload *GameSyncDownload_Create(HeapID heapId, u32 size);
void GameSyncDownload_Free(GSyncDownload *dl);
void *GameSyncDownload_GetBuffer(GSyncDownload *dl);
BOOL GameSyncDownload_Init(GSyncDownload *dl);
// Whether the last call ended without an error, or with one or by timing out
BOOL GameSyncDownload_IsSucceeded(GSyncDownload *dl);
BOOL GameSyncDownload_IsFailed(GSyncDownload *dl);
// Sets the attributes the files are listed by: a string and a number
BOOL GameSyncDownload_SetAttribute(GSyncDownload *dl, const char *attr1, int attr2);
void GameSyncDownload_ResetTimer(GSyncDownload *dl);
BOOL GameSyncDownload_GetFileList(GSyncDownload *dl);
BOOL GameSyncDownload_GetFile(GSyncDownload *dl);
BOOL GameSyncDownload_Cleanup(GSyncDownload *dl);
void GameSyncDownload_Main(GSyncDownload *dl);
u32 GameSyncDownload_GetFileSize(GSyncDownload *dl);

#endif // POKEBW2_WIFI_GAME_SYNC_GAME_SYNC_DOWNLOAD_H
